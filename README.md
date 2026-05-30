# BatterySim — Li-Ion Battery and Battery Pack Dynamics & Aging Simulator

A full-order, physics-based numerical simulator of lithium-ion cell dynamics, aging, and battery pack behaviour, written in C++. The simulator implements the pseudo-two-dimensional (P2D) Doyle–Fuller–Newman (DFN) model with an efficient integral reformulation of the Butler–Volmer electrochemical kinetics, a solid-electrolyte interphase (SEI) aging model, and a dynamic current-splitting algorithm for parallel-connected battery packs.

The mathematical model and numerical algorithms are described in the following peer-reviewed publications:

> **M. Beneš, R. Fučík, V. Havlena, V. Klement, M. Kolář, O. Polívka, J. Solovský, P. Strachota** —
> *An Efficient and Robust Numerical Solution of the Full Order Multiscale Model of Lithium Ion Battery*,
> Mathematical Problems in Engineering, 2018.

> **M. Beneš, R. Fučík, V. Havlena, V. Klement, M. Kolář, O. Polívka, P. Strachota** —
> *Numerical Simulation of the Dynamics and Aging of Lithium-Ion Batteries and Battery Packs*,
> preprint submitted to CAMWA (Computers & Mathematics with Applications).

The model has been calibrated and validated against laboratory aging data for the **A123 Systems ANR26650 M1-B** high-power LiFePO₄ Li-ion cell (2.5 Ah), provided by Honeywell Prague Laboratory.

---

## Table of Contents

- [Features](#features)
- [Mathematical Model](#mathematical-model)
- [Numerical Method](#numerical-method)
- [Project Structure](#project-structure)
- [Dependencies](#dependencies)
- [Building](#building)
- [Configuration](#configuration)
- [Running the Simulator](#running-the-simulator)
- [Cycling Modes](#cycling-modes)
- [Output Files](#output-files)
- [GUI Controls](#gui-controls)
- [Battery Pack Simulation](#battery-pack-simulation)
- [References](#references)

---

## Features

- **Full-order DFN model** — resolves spatially distributed concentration and potential profiles across both electrodes and the separator, unlike simplified single-particle models.
- **Multiscale treatment** — couples macroscale Li⁺ diffusion in the electrolyte (1D across the cell) with microscale diffusion inside spherical electrode particles (1D radial), at every spatial node.
- **Butler–Volmer kinetics via integral reformulation** — a novel iterative scheme that converts the nonlinear second-order boundary value problem for the electrochemical potentials into a pair of Volterra-type integral equations. This yields unconditional stability across all practical applied-current levels (up to 20C and beyond).
- **SEI aging model** — simulates capacity fade by tracking the growth of the parasitic solid-electrolyte interphase film at the anode through a first-principles parasitic-reaction model. Accounts for lithium loss and increasing electrode resistance.
- **Optional thermal model** — temperature diffusion through the cell with Joule heating and reversible heat sources.
- **Battery pack simulation** — simulates *n* identical cells connected in parallel with individual States of Health (SOH), distributing the pack current dynamically among cells according to their instantaneous internal resistance and OCV.
- **Multiple cycling protocols** — built-in simple cycler (fixed voltage window), file-based profile (arbitrary current vs. time from `cycle.txt`), and a full laboratory aging protocol replicating the Honeywell experiment (4C CC discharge/CCCV charge cycles with periodic health assessments).
- **Two build targets** — a **console** version (no display dependencies) for long-running headless simulations, and a **GUI** version with real-time OpenGL visualisation.
- **Implicit solver with speedup** — uses an implicit Euler finite-difference scheme for both diffusion processes with multi-scale time-stepping: solid diffusion steps are batched between potential recalculations for significant acceleration (≥ 10× real time on a single CPU core for typical settings).

---

## Mathematical Model

### Geometry

The cell is modelled in one spatial dimension *x* ∈ [*x*ₐ, *x*_d], divided into three subdomains:

| Region | Symbol | Extent |
|---|---|---|
| Positive electrode (cathode) | Ω₁ | [*x*ₐ, *x*_b] = [0, 80 µm] |
| Separator | Ω₂ | [*x*_b, *x*_c] = [80, 105 µm] |
| Negative electrode (anode) | Ω₃ | [*x*_c, *x*_d] = [105, 139 µm] |

Each electrode consists of porous material modelled as a bed of small spherical active-material particles of radius *R*_{s,k}, surrounded by electrolyte filling the pore space.

### Governing Equations

**1. Li⁺ diffusion in the electrolyte (macroscale)**

$$\varepsilon_k \frac{\partial c_{e,k}}{\partial t} = \frac{\partial}{\partial x}\!\left(D_e \tau_k \frac{\partial c_{e,k}}{\partial x}\right) + (1-t_+^0)\,a_k\,j_k$$

where *c*_{e,k} [mol m⁻³] is the Li⁺ concentration, *ε*_k is the electrode porosity, *D*_e the diffusion coefficient, *τ*_k = *ε*_k^{brugg} the Bruggeman tortuosity factor, *t*₊⁰ the transference number, *a*_k the specific internal surface area, and *j*_k the intercalation flux from the electrode particles into the electrolyte.

**2. Li diffusion inside electrode particles (microscale)**

$$\frac{\partial c_{s,k}}{\partial t} = \frac{D_s}{r^2}\frac{\partial}{\partial r}\!\left(r^2 \frac{\partial c_{s,k}}{\partial r}\right)$$

solved in spherical coordinates *r* ∈ [0, *R*_{s,k}] for each spatial node *x*_i ∈ Ω_k, *k* ∈ {1, 3}.

**3. Electrical potential in the solid phase** (Ohm's law):

$$\sigma_k^{\text{eff}}\,\phi_{s,k}'' = a_k F j_k$$

**4. Electrical potential in the electrolyte**:

$$\left(\kappa_k^{\text{eff}}\,\phi_{e,k}'\right)' = -a_k F j_k + \frac{2RT}{F}(1-t_+^0)\left(\kappa_k^{\text{eff}}\frac{c_{e,k}'}{c_{e,k}}\right)'$$

**5. Butler–Volmer electrochemical kinetics**:

$$j_k = \delta_k\!\left[\exp\!\left(\frac{\alpha_a F}{RT}\eta_k\right) - \exp\!\left(-\frac{\alpha_c F}{RT}\eta_k\right)\right]$$

where *η*_k = *φ*_{s,k} − *φ*_{e,k} − *U*_k − *j*_k *F R*_{f,k} is the intercalation overpotential (including SEI film resistance during aging).

**6. Open circuit potential (OCV)**

- **Positive electrode (cathode):** piecewise linear function of the lithium saturation *θ*₁ = *c*_{s,surf,1} / *c*_{s,max,1}, calibrated against measurement data for the ANR26650 M1-B cell.
- **Negative electrode (anode):** *U*₃ = 0.15 − 0.10 *θ*₃ + 0.00778 / (*θ*₃ + *θ*_reg), where *θ*_reg is a small regularisation term to prevent singularity at full discharge.

**7. SEI aging (anode only)**

The SEI film grows by the parasitic reduction of ethylene carbonate at the anode surface during charging:

$$\frac{\partial \delta_{f,3}}{\partial t} = -\frac{j_{\text{para},3} M_f}{\rho_f}$$

$$j_{\text{para},3} = -j_{\text{para},3}^0 \exp\!\left(-\frac{\alpha_c F}{RT}\eta_{s,3}\right), \quad I_{\text{app}} > 0$$

The growing film increases the SEI resistance *R*_{f,3} = *R*_{f,3,ini} + *δ*_{f,3} / *κ*_f, directly reducing intercalation capacity and raising the electrode overpotential.

---

## Numerical Method

The key innovation is the **integral reformulation** of the Butler–Volmer boundary value problem (Section 3 of Paper 1 / Section 3.1 of Paper 2). Instead of solving the nonlinear second-order ODE system for *φ*_{s,k} and *φ*_{e,k} directly, an integrated mass-transfer function *J*_k(x) = ∫ *j*_k dξ is introduced. Integrating the potential equations yields a coupled pair of Volterra integral equations for the overpotential *η*_k and for *J*_k. These are solved by a **damped fixed-point iteration** (damping coefficient *ω* = 10⁻²), which converges robustly for all practical operating conditions.

Both diffusion processes are discretised by the **implicit Euler finite-difference method** on uniform grids. The macroscale grid uses *N* = 100 nodes across the full cell; each electrode node carries a separate radial grid of *M* = 200 nodes for the microscale solid diffusion. The potential solver is called every *DiffStepsToPotential* diffusion steps, allowing a large effective time step (Δ*t*_eff = *DiffStepsToPotential* × *dt*) for the macroscale diffusion without loss of accuracy.

---

## Project Structure

```
BatterySim/
├── params.h              — All model and solver parameters (edit this to configure)
├── paramFunctions.h      — Inline implementations of OCV curves, diffusivity, conductivity
├── solution.h / .cpp     — Core Solution and BatterySystem classes; time-stepping logic
├── diff.cpp              — Li⁺ diffusion solvers (electrolyte & solid particle, implicit)
├── integral2.cpp         — Integral reformulation solver for Butler–Volmer / potentials
├── aging.cpp             — SEI film growth (parasitic current & film thickness update)
├── temp.cpp              — Optional thermal model (heat diffusion + source terms)
├── cycles.h              — Cycling protocol implementations (SimpleCycler, FileCycler,
│                           FileCyclerWithCharging, PavelsCycler / aging experiment)
├── main_console.cpp      — Entry point for the headless console build
├── main_gui.cpp          — Entry point for the OpenGL GUI build
├── ui.h / ui.cpp         — OpenGL/GLUT visualisation
├── vector.h              — 1D array class with spatial metadata
├── trimatrix.h           — Tridiagonal matrix solver (Thomas algorithm)
├── dnmatrix.h            — Dense matrix utilities
├── timediff.h            — Timing utilities
├── realtimediff.h        — Real-time timing utilities
├── Makefile              — Build rules
├── CMakeLists.txt        — CMake build rules (alternative)
├── cycle.txt             — Honeywell drive-cycle current profile (used by CycleType 2)
├── cycleNoCharging.txt   — Original Honeywell profile without charging phase
└── res/                  — Output directory (created/cleared on each run)
```

---

## Dependencies

| Dependency | Purpose | Required for |
|---|---|---|
| C++11 compiler (GCC / Clang) | Build | Both targets |
| OpenMP | Parallel solid-diffusion loop | Both targets (optional, graceful fallback) |
| freeglut / freeglut3-dev | OpenGL windowing | GUI target only |
| OpenGL + GLU | Rendering | GUI target only |

On Debian/Ubuntu:
```bash
sudo apt install build-essential freeglut3-dev libgl-dev libglu-dev
```

On Fedora/RHEL:
```bash
sudo dnf install gcc-c++ freeglut-devel mesa-libGL-devel mesa-libGLU-devel
```

---

## Building

```bash
make          # build both targets: battery_sim_gui and battery_sim_console
make gui      # build GUI version only
make console  # build console (headless) version only
make clean    # remove compiled binaries
```

An alternative **CMake** build is also provided:
```bash
cmake -B build && cmake --build build
```

---

## Configuration

All simulation parameters are compile-time constants in [params.h](params.h). The file is heavily commented. A re-compilation is required after any change.

### Key parameters

#### Cell geometry and material properties

| Parameter | Default | Description |
|---|---|---|
| `xA`, `xB`, `xC`, `xD` | 0 / 80e-6 / 105e-6 / 139e-6 m | Electrode and separator boundaries |
| `eps1`, `eps3`, `eps2` | 0.5725 / 0.3874 / 0.45 | Porosity of positive electrode, negative electrode, separator |
| `R1s`, `R3s` | 5e-8 / 5e-6 m | Particle radius in positive / negative electrode |
| `csmax1`, `csmax3` | 22806 / 30555 mol m⁻³ | Maximum Li concentration in solid particles |
| `sigma1`, `sigma3` | 100 / 100 S m⁻¹ | Electronic conductivity of solid electrodes |
| `diff_solid1`, `diff_solid3` | 5.9e-18 / 3e-14 m² s⁻¹ | Li diffusivity in solid particles |
| `tp0` | 0.36 | Transference number *t*₊⁰ |

#### Aging

| Parameter | Default | Description |
|---|---|---|
| `simulate_aging` | `true` | Enable/disable SEI aging model |
| `initPFilm` | 1e-9 m | Initial SEI film thickness |
| `PFilMax` | 4.18e-6 m | SEI film thickness for a fully aged cell |
| `lithiumDecreaseCoef` | 0.724 | Fraction of lithium lost per unit decrease in SOH |
| `ios` | 1.5e-6 / F A m⁻² | Base parasitic current density |
| `RSei` | 0.01 Ω m² | Initial SEI film resistance |
| `Kp` | 1.3788e-5 S m⁻¹ | Ionic conductivity of SEI material |

#### Temperature

| Parameter | Default | Description |
|---|---|---|
| `simulate_temperature` | `false` | Enable/disable thermal model |
| `InitT` | 298.15 K | Initial temperature |
| `T_env_temp` | 293.15 K | Ambient temperature |

#### Solver

| Parameter | Default | Description |
|---|---|---|
| `N` | 100 | Number of nodes across the macroscale domain |
| `N_solid` | 200 | Number of radial nodes per electrode particle |
| `time_delta` | 0.01 s | Base time step Δ*t* |
| `DiffStepsToPotential_default` | 1 | Diffusion steps between potential recalculations |
| `Vlada_damping_default` | 1e-2 | Butler–Volmer iteration damping coefficient *ω* |
| `eps` | 1e-14 | Convergence threshold for the integral iteration |
| `useImplicitSolver` | `true` | Use implicit (vs. explicit) Euler for diffusion |

#### Battery pack

| Parameter | Default | Description |
|---|---|---|
| `NumOfBatteries` | 1 | Number of cells in the pack |
| `BatteryInitialStates[]` | `{1.0, 0.8}` | SOH of each cell (1.0 = new, 0.8 = 80% health) |
| `BatteryAgingMultipliers[]` | `{4.0, 4.0}` | Per-cell aging rate multiplier |

#### Cycling

| Parameter | Default | Description |
|---|---|---|
| `CycleType` | 3 | 0 = constant *I*_app, 1 = simple voltage-window cycler, 2 = file-based profile, 3 = full aging experiment |
| `DefaultIapp` | (derived) | Applied current density [A m⁻²] used when `CycleType = 0` |
| `ChargingCurrent` | 10C [A m⁻²] | CC charging current for CCCV protocol |
| `ChargingVoltage` | 3.6 V | CV target voltage for CCCV protocol |
| `C` | 2.5 A | Nominal 1C current of the cell |
| `current_collector_area` | 0.18 m² | Electrode plate area (converts A ↔ A m⁻²) |
| `FileCycleCurrentMultiplier` | (derived) | Scale factor applied to currents read from `cycle.txt` |
| `DefaultCycleFile` | `"cycle.txt"` | Path to the current-profile file for `CycleType = 2` |

---

## Running the Simulator

### Console version

```bash
./battery_sim_console [save_interval_seconds]
```

The optional argument overrides the default autosave interval (`DefaultSaveAfter = 10000 s`). The simulator runs until manually stopped (Ctrl-C). Results are written to the `res/` directory every simulated second.

### GUI version

```bash
./battery_sim_gui
```

Opens an OpenGL window showing real-time plots of the selected quantity across the cell. See [GUI Controls](#gui-controls) below.

---

## Cycling Modes

Set `CycleType` in [params.h](params.h) before building:

| `CycleType` | Mode | Description |
|---|---|---|
| `0` | Constant current | Applies `DefaultIapp` throughout. Positive = charging, negative = discharging. |
| `1` | Simple cycler | Cycles between 2.5 V (discharge cutoff) and 3.5 V (charge cutoff) at ±30 A m⁻². |
| `2` | File-based profile | Reads `cycle.txt` (or the file set by `DefaultCycleFile`). After the discharge profile ends, a CC/CV charging phase is appended automatically. `cycleNoCharging.txt` contains the original Honeywell drive profile without the charging phase. |
| `3` | Aging experiment | Replicates the Honeywell laboratory aging experiment: alternating **health assessment** sub-cycles (4C CC discharge → CCCV charge → impulse pattern → 1C discharge → CCCV charge) with **200 aging cycles** (4C CC discharge/CCCV charge), repeated for the full battery lifetime. |

The current-profile file (`cycle.txt`) stores the applied current as a function of time. Values are scaled by `FileCycleCurrentMultiplier` to convert from measured cell current to current density over the electrode area.

---

## Output Files

All output is written to the `res/` directory, which is **cleared at the start of every run**. Time is in seconds and all quantities are written once per simulated second.

### Pack-level outputs

| File | Unit | Description |
|---|---|---|
| `res/U_hist.txt` | V | Terminal voltage of the pack (= voltage of cell 0) over time |
| `res/I_hist.txt` | A | Total pack current over time |
| `res/charging.txt` | — | Log of charging phase start times and durations |
| `res/discharging.txt` | — | Log of discharging phase start times and durations |
| `res/chargingCycle.txt` | — | Cycle number and duration per charge cycle |
| `res/cycles.txt` | — | Cycle count log from the file-based cycler |

### Per-cell outputs

Each cell *k* writes to its subdirectory `res/b<k>/` (e.g. `res/b0/`, `res/b1/`, …):

| File | Unit | Description |
|---|---|---|
| `U.txt` | V | Cell terminal voltage (same for all cells in a pack — parallel connection) |
| `I.txt` | A | Current through this cell |
| `iapp.txt` | A m⁻² | Applied current density *I*_app |
| `Temp.txt` | K | Average cell temperature |
| `outerCharge.txt` | Ah | Average surface-layer Li charge on the anode (outer half of particles) |
| `innerCharge.txt` | Ah | Average core Li charge on the anode (inner half of particles) |
| `PFilmAvg.txt` | m | Spatially averaged SEI film thickness on the anode |
| `liIons1.txt` | mol | Total Li in the cathode |
| `liIons3.txt` | mol | Total Li in the anode |
| `liIonsE.txt` | mol | Li ions in the electrolyte |
| `liIonsS.txt` | mol | Li in cathode + anode combined |
| `liIons.txt` | mol | Total Li (all phases) |

---

## GUI Controls

The GUI version renders real-time spatial profiles and time histories.

| Key | Action |
|---|---|
| `p` | Show electric potential profile |
| `c` | Show Li⁺ concentration in the electrolyte |
| `h` | Show electrolyte concentration history |
| `j` | Show intercalation flux *J* and *j* |
| `t` | Show temperature profile |
| `u` | Show terminal voltage history |
| `Space` | Pause / resume simulation |
| `d` | Dump state of last three time levels to `/dump1`, `/dump2`, `/dump3` |
| `i` | Toggle cycling on/off (when a cycler is configured) |
| `↑` / `↓` | Increase / decrease *I*_app (only when cycling is off) |
| `→` / `←` | Show next / previous cell in the pack |
| Mouse wheel press | Toggle auto-scaling for the plot under the cursor |
| Mouse wheel up/down | Zoom in/out on the plot under the cursor |

---

## Battery Pack Simulation

For *n* cells connected in parallel the simulator uses a **dynamic current-splitting** algorithm. At each potential recalculation step, the instantaneous current–voltage relationship of each cell is linearised as

$$V_i \approx R_i I_i + E_i,$$

where *R*_i is the local differential resistance and *E*_i is the OCV-like intercept, both computed from two nearby voltage evaluations. Given the constraint that all cells share the same terminal voltage and their currents sum to *I*_total, the individual currents are

$$I_i = \frac{1}{R_i}\!\left(\frac{\sum_k E_k/R_k + I}{\sum_k 1/R_k} - E_i\right)$$

This correctly captures the redistribution of current toward healthier (lower-impedance) cells as the pack ages non-uniformly, and can reveal potential overload situations in mixed-SOH packs.

To simulate a pack, set `NumOfBatteries` to the desired count and populate `BatteryInitialStates[]` with the SOH of each cell (1.0 = new, 0.8 = 80% residual capacity). Individual aging rates can be scaled via `BatteryAgingMultipliers[]`.

---

## References

1. J. Newman, W. Tiedemann, *Porous-electrode theory with battery applications*, AIChE J. 21 (1975) 25–41.
2. M. Doyle, T.F. Fuller, J. Newman, *Modeling of galvanostatic charge and discharge of the lithium/polymer/insertion cell*, J. Electrochem. Soc. 140 (1993) 1526–1533.
3. T.-S. Dao, C.P. Vyasarayani, J. McPhee, *Simplification and order reduction of lithium-ion battery model based on porous-electrode theory*, J. Power Sources 198 (2012) 329–337.
4. P. Ramadass et al., *Development of first principles capacity fade model for li-ion cells*, J. Electrochem. Soc. 151 (2004) A196–A203.
5. G. Ning, B.N. Popov, *Cycle life modeling of lithium-ion batteries*, J. Electrochem. Soc. 151 (2004) A1584–A1591.
6. V. Subramanian, V.D. Diwakar, D. Tapriyal, *Efficient macro-micro scale coupled modeling of batteries*, J. Electrochem. Soc. 152 (2005) A2002–A2008.
7. E. Prada et al., *Simplified electrochemical and thermal model of LiFePO₄-graphite Li-ion batteries for fast charge applications*, J. Electrochem. Soc. 159 (2012) A1508–A1519.
8. E. Prada et al., *Simplified electrochemical and thermal model of LiFePO₄-graphite Li-ion batteries: Power and capacity fade simulations*, J. Electrochem. Soc. 160 (2013) A616–A628.

---

## Authors

- **Michal Beneš** — Czech Technical University in Prague, Faculty of Nuclear Sciences and Physical Engineering
- **Radek Fučík** — Czech Technical University in Prague
- **Vladimír Havlena** — Czech Technical University in Prague, Faculty of Electrical Engineering
- **Vladimír Klement** — Czech Technical University in Prague
- **Miroslav Kolář** — Czech Technical University in Prague
- **Ondřej Polívka** — Czech Technical University in Prague
- **Jakub Solovský** — Czech Technical University in Prague
- **Pavel Strachota** — Czech Technical University in Prague *(corresponding author)*

This work was supported by the Technology Agency of the Czech Republic, project No. TA04021244: *Dynamic Lithium-ion battery management for hybrid electric vehicles*, and by the Grant Agency of CTU in Prague, grant No. SGS26/161/OHK4/3T/14.
