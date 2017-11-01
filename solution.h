#ifndef __SOLUTION_H__
#define __SOLUTION_H__

#include <vector>
#include <string>
#include "params.h"
#include "vector.h"
#include "trimatrix.h"

template <class T> void Remove(std::vector<T> & vec, T elemToRemove)
{
	for (int i = (int)vec.size() - 1; i >= 0; i--)
		if (vec[i] == elemToRemove)
			vec.erase(vec.begin() + i);
}

#if _WIN32 || _WIN64
#define MK_DIR_CMD "mkdir "
#define SLASH "\\"
#else
#define MK_DIR_CMD "mkdir -p "
#define SLASH "/"
#endif


struct DataVector
{
	VectorX te, ce, J1, J2, J3, Je, Q1, Q3, j1, j3, phis1, phis3, phie1, phie2, phie3, phie, eta1, eta3, csR1, csR3,
		PFilm3, js3, int_js3, Qs3; //Aging values filmThickness, side reaction current, total loss of capacity

	std::vector<VectorX> cs1, cs3;
	double T; // T-average temperature
	double sIapp;

	void dataSaveLoad(const char * dirPath, bool save);
	void clone(DataVector & src)
	{
		te.clone(src.te); ce.clone(src.ce); phie.clone(src.phie); Je.clone(src.Je);
		J1.clone(src.J1); J2.clone(src.J2); J3.clone(src.J3);
		phie1.clone(src.phie1); phie2.clone(src.phie2); phie3.clone(src.phie3);
		phis1.clone(src.phis1); phis3.clone(src.phis3);
		Q1.clone(src.Q1); Q3.clone(src.Q3);
		j1.clone(src.j1); j3.clone(src.j3);
		eta1.clone(src.eta1); eta3.clone(src.eta3);
		csR1.clone(src.csR1); csR3.clone(src.csR3);
		PFilm3.clone(src.PFilm3); js3.clone(src.js3); Qs3.clone(src.Qs3);

		if (cs1.size() != src.cs1.size()) cs1.resize(src.cs1.size());
		if (cs3.size() != src.cs3.size()) cs3.resize(src.cs3.size());
		for (unsigned int i = 0; i < cs1.size(); i++) cs1[i].clone(src.cs1[i]);
		for (unsigned int i = 0; i < cs3.size(); i++) cs3[i].clone(src.cs3[i]);
	}

	double RFilm3(int ii) const { return RSei + PFilm3[ii]/Kp; } //Only valid for negative electrode, ii is local index in it
	double voltage() const { return phis1.get(0); /* - phis3.get(-1);*/ }

	double SOC()
	{
		double c = csR3.vec_sum()/csR3.size();
		return c/csmax3;
	}

	double FullSOC()
	{
		double c = 0;
		for (unsigned int i = 0; i < cs3.size(); i++) c += cs3[i].vec_avg();
		return c/cs3.size()/csmax3;
	}

	double CathodeSOC()
	{
		double c = csR1.vec_sum()/csR1.size();
		return c/csmax1;
	}

	void copyPhie()
	{
		for (int i = 0; i < phie1.N(); i++) phie[i] = phie1[i];
		for (int i = 0; i < phie2.N(); i++) phie[i + iB] = phie2[i];
		for (int i = 0; i < phie3.N(); i++) phie[i + iC] = phie3[i];
	}
	void copyJe()
	{
		for (int i = 0; i < J1.N(); i++) Je[i] = J1[i];
		for (int i = 0; i < J2.N(); i++) Je[i + iB] = J2[i];
		for (int i = 0; i < J3.N(); i++) Je[i + iC] = J3[i];
	}

	void copyCStoCSR()
	{
		for (unsigned int i = 0; i < cs1.size(); i++) csR1[i] = (cs1[i])[cs1[i].N() - 2];
		for (unsigned int i = 0; i < cs3.size(); i++) csR3[i] = (cs3[i])[cs3[i].N() - 2];
		csR1.vec_clamp(5, csmax1 - 5);
		csR3.vec_clamp(5, csmax3 - 5);
	}
};

struct OnSaveEventHandler
{
	virtual void onSave(double time, const char * path) = 0;
	virtual void onLoad(double time, const char * path) = 0;
	virtual ~OnSaveEventHandler(){}
};

struct OnTimeEventHandler
{
	virtual void onStep(double time) {}
	virtual void onSecondChanged(double time) {}
	virtual void onPotentialRecalc(double time) {}
	virtual ~OnTimeEventHandler(){}
};

struct Solution : DataVector
{
	//Temperature
	Vector ocpv, q_rxn, q_rev, q_ohm, q_tot;
	Vector dphi1, dphi2, dce;

	VectorX te_aux, ce_aux, cs_aux;
	double dx;
	int N;

	double _lin_R, _lin_E; // characteristic linear approximation of the voltage dependency on Iapp: Voltage = _lin_R * Iapp + _lin_E
	double _lin_V; // auxiliary voltage for error estimation
	void setLinearVoltageModel(double iR, double iE) { _lin_R=iR; _lin_E=iE; }
	double &linR() { return _lin_R; }
	double &linE() { return _lin_E; }
	double &linV() { return _lin_V; }

    	double leftTemp, rightTemp;

	double _vlada_damping;
	double AgingMultiplier;

	bool simDiffusion_DnMatrix_allocated;
        TriMatrix MsD1; // simDiffusion DnMatrix
        TriMatrix MsD3; // simDiffusion DnMatrix
        DnMatrix MsDRHSS1;
        DnMatrix MsDRHSS3;

        bool diffusion_DnMatrix_allocated;
        TriMatrix MT;
        DnMatrix MTRHS;

	DataVector backUp[3];
	int actBackUP;

	Solution(int numElems, double initialState, double agingMult)
	{
		_vlada_damping = Vlada_damping_default;
		actBackUP = 0;

		simDiffusion_DnMatrix_allocated = false;
		diffusion_DnMatrix_allocated = false;

		N = numElems;
		AgingMultiplier = agingMult;

		dx = L / (numElems - 1.0); //domain step
		int Np = iB, Ns = iC - iB, Nn = N - iC;

		te.setSizeAndX(N, xA, xD); ce.setSizeAndX(N, xA, xD); phie.setSizeAndX(N, xA, xD);
		te_aux.setSizeAndX(N, xA, xD); ce_aux.setSizeAndX(N, xA, xD); Je.setSizeAndX(N, xA, xD);

		J1.setSizeAndX(Np, xA, xB); Q1.setSizeAndX(Np, xA, xB); phie1.setSizeAndX(Np, xA, xB); j1.setSizeAndX(Np, xA, xB);
		phis1.setSizeAndX(Np, xA, xB); eta1.setSizeAndX(Np, xA, xB); csR1.setSizeAndX(Np, xA, xB);

		J2.setSizeAndX(Ns, xB, xC); phie2.setSizeAndX(Ns, xB, xC);

		J3.setSizeAndX(Nn, xC, xD); Q3.setSizeAndX(Nn, xC, xD); phie3.setSizeAndX(Nn, xC, xD); j3.setSizeAndX(Nn, xC, xD);
		phis3.setSizeAndX(Nn, xC, xD); eta3.setSizeAndX(Nn, xC, xD); csR3.setSizeAndX(Nn, xC, xD);
		PFilm3.setSizeAndX(Nn, xC, xD); js3.setSizeAndX(Nn, xC, xD); int_js3.setSizeAndX(Nn, xC, xD); Qs3.setSizeAndX(Nn, xC, xD);

		double lastSolid1 = R1s*(N_solid - 1) / (N_solid - 2);
		double lastSolid3 = R3s*(N_solid - 1) / (N_solid - 2);
		cs_aux.setSizeAndX(N_solid, 0, lastSolid1);
		cs1.resize(Np); cs3.resize(Nn);
		for (unsigned int i = 0; i < cs1.size(); i++) { cs1[i].setSizeAndX(N_solid, 0, lastSolid1); cs1[i].fill(csurf1_factor*csmax1); }
		for (unsigned int i = 0; i < cs3.size(); i++) { cs3[i].setSizeAndX(N_solid, 0, lastSolid3); cs3[i].fill(csurf3_factor*csmax3); }

		//Temperature
		ocpv.resize(N);
		q_rxn.resize(N);
		q_rev.resize(N);
		q_ohm.resize(N);
		q_tot.resize(N);
		dphi1.resize(N);
		dphi2.resize(N);
		dce.resize(N);

		init(initialState);
	}

	double numLiIons1()
	{
		double sum = 0;
		double dr = R1s/N_solid;
		double sphereVolume = 4.0/3.0*M_PI*pow(R1s, 3);
		for (unsigned int i = 0; i < cs1.size(); i++)
		{
			VectorX& vec = cs1[i];
			for (int j = 0; j < vec.size() - 1; j++) // -1 because last element is fake, used for boundary conditions
			{
				double val = vec[j];
				double actR = j*dr;
				double rDiff = pow(actR+dr, 3) - pow(actR, 3);
				double volume2 = 4.0/3.0*M_PI*rDiff;
				sum += val*volume2;
			}
		}
		double volume = (1.0 - eps1 - eps1f) * (xB - xA) * current_collector_area/ sphereVolume;
		return sum/cs1.size() * volume;
	}

	double numLiIons3()
	{
		double sum = 0;
		double dr = R3s/N_solid;
		double sphereVolume = 4.0/3.0*M_PI*pow(R3s, 3);
		for (unsigned int i = 0; i < cs3.size(); i++)
		{
			VectorX& vec = cs3[i];
			for (int j = 0; j < vec.size() - 1; j++)
			{
				double val = vec[j];
				double actR = j*dr;
				double rDiff = pow(actR+dr, 3) - pow(actR, 3);
				double volume2 = 4.0/3.0*M_PI*rDiff;
				sum += val*volume2;
			}
		}
		double volume = (1.0 - eps3 - eps3f) * (xD - xC) * current_collector_area/ sphereVolume;
		return sum/cs3.size() * volume;
	}

	void getAnodeInnerAndOuterCharges(double& inner, double& outer);

	void saveScalars(const char* path, double t);

	void init(double SOH)
	{
		sIapp = 0;
		_lin_R=0;
		_lin_E=0;

		te.fill(InitT); te_aux.fill(InitT); T = InitT;
		double lithiumDecrease = (1 - SOH)*lithiumDecreaseCoef;
		for (int i = 0; i < ce.N(); i++) ce[i] = c_init(i*L / (N - 1));
		for (unsigned int i = 0; i < cs1.size(); i++) { cs1[i].fill(csurf1_factor*csmax1*(1-lithiumDecrease)); }
		for (unsigned int i = 0; i < cs3.size(); i++) { cs3[i].fill(csurf3_factor*csmax3*(1-lithiumDecrease)); }
		copyCStoCSR(); copyPhie(); copyJe();
		Q1.zero();
		Q3.zero();
		simPotential(true,sIapp);
		PFilm3.fill(initPFilm + (1 - SOH)*PFilMax);

		void ClearFolder(const char* path);
		ClearFolder(AuxDir);
		if (system(MK_DIR_CMD AuxDir) !=0) printf("Some error in 'mkdir res' encountered\n");
	}

	//Temperature and concentration in electrolyte via global cell index <0,N-1>
	double t_el(int i) const {return T;} //Integral solver isn't able to comply with T(x) so pretend that it is constant
	double c_el(int i) const {return std::max(1.0, ce.get(i));}

	//Functions from original paramFunctions.cpp
	double diff_el(int i) const; //Diffusivity in electrolyte
	double kappa(int i) const; // returns kappa as function of concentration, i - global cell index
	double kappa_eff(int i, SimParts ei) const; //i-global cell index, ei - domain index
	double U(int i, bool debug = false) const;

	//Functions for potential
	double alpha(int i) const;
	double betaA(int i, double iIapp) const;
	double betaB_int(SimParts ei, int ii) const;
	double gamma() const;
	double delta(SimParts ei, int ii) const;
	double delta(SimParts ei, int ii, double iapp) const;
	int equation(Vector &J, Vector &j, Vector &eta, SimParts ei, bool init_step, double Vlada_damping, double iIapp) const;
	double aei(int i, SimParts ei) const;
	double bei(int i, SimParts ei) const;
	double cei(int i, SimParts ei, double iIapp) const;
	void compute_phi(Vector &phi, Vector &J, SimParts ei, double iIapp) const;
	void simPotential(DataVector& data, bool init_step, double iIapp) const;
	void simPotential(bool init_step, double iIapp){simPotential(*this, init_step, iIapp);}

	void simDiffusion(double dt);
	void simSolidDiffusion(double dt);
	void simSolidDiffusion(double dt, int repeat);
	void simTemperature(double dt);
	void simTempDiffusion(double dt);

	double parasiticPotential3(int ii) const; //Only valid for negative electrode, ii is local index in it
	double etaS3(int ii) const;
	void calcJs3();
	void simAging(double dt);

	void setIapp(double val)
	{
		sIapp = val;
		simPotential(false, sIapp);
	}

	double computeVoltage(double iIapp)
	{
		static DataVector data;
		data.clone(*this);
		simPotential(data, false, iIapp);
		return data.voltage();
	}

	void recalcPotential(double dt, int diffStepsToPotential)
	{
		simPotential(false, sIapp);
		if ( useImplicitSolver )
		{
			if ( useSolidDiffusionContinuousMegaStepSpeedup ) simSolidDiffusion(dt, diffStepsToPotential);
			if ( useDiffusionLongStepSpeedup ) simDiffusion(dt*diffStepsToPotential);
		}
	}

	void step(double dt)
	{
		if ( useImplicitSolver )
		{
			if ( !useDiffusionLongStepSpeedup ) simDiffusion(dt);
			if ( !useSolidDiffusionContinuousMegaStepSpeedup ) simSolidDiffusion(dt);
		} else
		{
			simDiffusion(dt);
			simSolidDiffusion(dt);
		}
		if ( simulate_temperature ) simTemperature(dt);
		if ( simulate_aging ) simAging(dt);
	}

    bool tryStep(double dt)
	{
		try
		{
			step(dt);
			backUp[actBackUP].clone(*this);
			actBackUP = actBackUP < 2 ? actBackUP + 1 : 0;
			return true;
		}
		catch (std::exception & ex) { printf("Chyba %s\n", ex.what()); dump(); }
		catch (const char *ex) { printf("Chyba %s\n", ex); dump(); }
		catch (...) { printf("Neznama chyba\n"); dump(); }
		fflush(stdout);
		return false;
	}

	void dataSaveLoad(const char * dirPath, bool save);
	void save(const char* path) {dataSaveLoad(path, true);}
	void load(const char *path);
	void dump();

};

class BatterySystem
{
public:
	std::vector<OnSaveEventHandler *> _onSaveEH;
	void addOnSaveEH(OnSaveEventHandler * eh) { _onSaveEH.push_back(eh); }
	void removeOnSaveEH(OnSaveEventHandler * eh) { Remove(_onSaveEH, eh); }

	std::vector<OnTimeEventHandler *> _onTimeEH;
	void addOnTimeEH(OnTimeEventHandler * eh) { _onTimeEH.push_back(eh); }
	void removeOnTimeEH(OnTimeEventHandler * eh) { Remove(_onTimeEH, eh); }

	double _t, _dt;
	int _diffStepsToPotential, _diffStepsToUpdateIappSplitting;
	double sIapp;
	int lastSave;
	int saveAfter;
	int nextSave() { return lastSave + saveAfter; }

	int lastChargingDir, chargingCycle;
	double lastChargingStart, lastDischargingStart;


	std::vector<Solution*> _batteries;

	BatterySystem()
	{
		_t = 0; _dt = time_delta; sIapp = 0;
		_diffStepsToPotential = DiffStepsToPotential_default;
		_diffStepsToUpdateIappSplitting = DiffStepsToUpdateIappSplitting_default;
		lastSave = 0; saveAfter = DefaultSaveAfter;
		lastChargingDir = 1; chargingCycle = 0; lastChargingStart = 0; lastDischargingStart = 0;
	}
	void parseParams(int argc, char **argv);
	void clearOldData(int numOfBatteries);
	std::string dataPath(int batteryIndex) const;

	void init(unsigned int numOfBatteries, std::vector<double> states, std::vector<double> aging_mults, int nPerBattery, double startIapp)
	{
		clearOldData(numOfBatteries);
		for (unsigned int i = 0; i < numOfBatteries; i++)
		{
			double state = states[i < states.size() ? i : states.size() - 1];
			double aging_mult = aging_mults[i < aging_mults.size() ? i : aging_mults.size() - 1];
			Solution* battery = new Solution(nPerBattery, state, aging_mult);
			_batteries.push_back(battery);
		}
		setIapp(startIapp);
	}

	Solution& mainBattery() { return *(_batteries[0]); }
	double voltage() { return mainBattery().voltage(); }

	bool step()
	{
		for (unsigned int i = 0; i < _batteries.size(); i++)
			if (!_batteries[i]->tryStep(_dt))
				return false;

		static int counter = _diffStepsToPotential;
		static int counterIapp = _diffStepsToUpdateIappSplitting;
		counter++;
		counterIapp++;
		if (counterIapp >= _diffStepsToUpdateIappSplitting)
		{
			// important: recalculate iapp splitting
			setIapp(sIapp);
			counterIapp=0;
		}
		if (counter >= _diffStepsToPotential)
		{
			for (unsigned int i = 0; i < _batteries.size(); i++)
				_batteries[i]->recalcPotential(_dt, _diffStepsToPotential);

			for (unsigned int i = 0; i < _onTimeEH.size(); i++)
				_onTimeEH[i]->onPotentialRecalc(_t);
			counter = 0;
		}

		int timeBef = (int)_t;
		_t += _dt;

		for (unsigned int i = 0; i < _onTimeEH.size(); i++)
			_onTimeEH[i]->onStep(_t);

		if (timeBef != (int)_t)
		{
			saveScalars();

			for (unsigned int i = 0; i < _onTimeEH.size(); i++)
				_onTimeEH[i]->onSecondChanged(_t);
		}

		if (saveAfter > 0 && nextSave() <= (int)_t)
			save();

		return true;
	}

	void saveScalars();

	void onDischargingStart()
	{
		double t = _t;
		lastDischargingStart = t;
		AddLine(AuxDir "/charging.txt", chargingCycle, t - lastChargingStart);
	}
	void onChargingStart()
	{
		double t = _t;
		if (lastChargingStart > 0)
		{
			chargingCycle++;
			AddLine(AuxDir "/chargingCycle.txt", chargingCycle, t - lastChargingStart);
		}

		lastChargingStart = t;
		AddLine(AuxDir "/discharging.txt", chargingCycle, t - lastDischargingStart);
	}

	void checkCharging()
	{
		if (lastChargingDir*sIapp < 0)
		{
			if (sIapp < 0) onDischargingStart();
			else onChargingStart();
			lastChargingDir = sIapp < 0 ? -1 : 1;
		}
	}

	// val = external Iapp = sum of all Iapps from batteries
	void setIapp(double val)
	{
		if (_batteries.size() == 1)
		{
			sIapp = val;
			_batteries[0]->setIapp(val);
			return;
		}

		bool estimateError=true;		// set to false to speed-up the computation
		// WARNING: we assume identical effective area for each battery out of _batteries
		sIapp = val;
		double Iapp_div = val / (double)_batteries.size();
		if (fabs(Iapp_div)<10) Iapp_div = 10;			// Important to prevend div by zero
		// 1. determine _lin_E and _lin_R for each battery based on Voltage(val) (divided by _batteries) and Voltage(0)
		double invRsum=0;
		double EinvRsum=0;
		for (unsigned int i = 0; i < _batteries.size(); i++)
		{
			double V0 = _batteries[i]->computeVoltage(0);
			double V1 = _batteries[i]->computeVoltage(Iapp_div);
			_batteries[i]->setLinearVoltageModel( (V1-V0)/Iapp_div, V0);
//if (i==2) _batteries[i]->linR()*=2.0;
			invRsum += 1.0/ _batteries[i]->linR();
			EinvRsum += _batteries[i]->linE() / _batteries[i]->linR();
		}
		// 2. compute Iapp splitting
		for (unsigned int i = 0; i < _batteries.size(); i++)
		{
			_batteries[i]->setIapp( (( val + EinvRsum)/invRsum  - _batteries[i]->linE() )/_batteries[i]->linR() );
		}
		// 3. estimate error based on average Voltage of the cell and individual voltages
		if (estimateError)
		{
			double Vavg=0;
			for (unsigned int i = 0; i < _batteries.size(); i++)
			{
				_batteries[i]->linV() = _batteries[i]->computeVoltage(_batteries[i]->sIapp);
				Vavg += _batteries[i]->linV() / (double)_batteries.size();
			}
			if (verboseLevel > 2)
			{
				double error=0;
				printf("setIapp: ");
				for (unsigned int i = 0; i < _batteries.size(); i++)
				{
					printf("[%d]: I=%1.2f V=%1.2f ", i, _batteries[i]->sIapp, _batteries[i]->linV());
					error += (Vavg - _batteries[i]->linV())*(Vavg - _batteries[i]->linV());
				}
				printf("Global: I=%1.2f Vavg=%1.2f error=%e\n",val, Vavg, error);
			}
		}


		checkCharging();
	}

	void setSolverParams(double time_delta, double damping, int diff_steps_to_potential)
	{
		_dt = time_delta;
		_diffStepsToPotential = diff_steps_to_potential;
		for (unsigned int i = 0; i < _batteries.size(); i++)
			_batteries[i]->_vlada_damping = damping;
	}

	void save()
	{
		/*std::string path = to_str(SaveDir) + SLASH "time_" + to_str(_t);
		lastSave = (int) _t;
		for (unsigned int i = 0; i < _onSaveEH.size(); i++) _onSaveEH[i]->onSave(_t, path.c_str());*/
	}

	void load()
	{
		_t = 0;
		const char* path = "";
		for (unsigned int i = 0; i < _onSaveEH.size(); i++) _onSaveEH[i]->onLoad(_t, path);
	}
};

extern BatterySystem bSystem;
#endif //__SOLUTION_H__
