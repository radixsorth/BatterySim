#ifndef __PARAMS_H__
#define __PARAMS_H__
#include <math.h>
#include <vector>

#define USE_NEW_INTEGRAL  // use integral2.cpp if set


enum SimParts{ None = 0, E1=1, E2=2, E3=3, S1=4, S3=5};
SimParts SimPart(int i);
double tau(SimParts ei);

// ------------------------ model parameters -------------------------

// global physical constants
const double R   = 8.314;              		// [J/mol/K]  universal gas constant
const double F   = 96487;             		// [C/mol]    Faraday constant
const double tp0= 0.36;         			// [1]        transferrence number of Li ions
const double PI = 3.14159265358;			// Pi

// dimensions
const double xA = 0; 					// [m]
const double xB = 8e-5;					// [m]
const double xC = xB+2.5e-5;				// [m]
const double xD = xC+3.4e-5;				// [m]
const double L = xD-xA;					// [m]        domain length

// Positive electrode (1)
const double sigma1 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const double R1s  = 5e-8;            	  		// [m]        particle radius
const double eps1 = 0.5725; 				// [1]        electrode porosity
const double eps1f= 0.0535;
const double brugg1 = 1.5;				// [1]        Brugg coefficient
const double a1 = 3.0/R1s*(1.0-eps1-eps1f);		//[m^-1]      specific pore area
const double sigma1_eff = sigma1*(1.0-eps1-eps1f);	// effective conductivity
const double delta1 = 5.0e-2 / F;
//const double K1=2.344e-11;
const double csmax1=22806.0;
const double K1 = delta1 / (csmax1 * 15.8 );		// 15.8 ~ sqrt(1000)/2 and 1000 is the approx. value of c_el
const double csurf1_factor=0.4955;
const double diff_solid1 = 5.9e-18;  //[m^2/s]	Diffusivity in solid

// Nagative electrode (3)
const double sigma3 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const double R3s  = 5e-6;            	  		// [m]        particle radius
const double eps3 = 0.3874; 	    			// [1]        electrode porosity
const double eps3f= 0.0326;
const double brugg3 = 1.5;      	       		// [1]        Brugg coefficient
const double a3 = 3.0/R3s*(1.0-eps3-eps3f);		//[m^-1]      specific pore area
const double sigma3_eff = sigma3*(1.0-eps3-eps3f);	// effective conductivity
const double delta3 = 7.5 / F;
const double csmax3=30555.0;
const double K3 = delta3 / (csmax3 * 15.8 );
const double csurf3_factor=0.8551;
const double diff_solid3 = 3e-15;  //[m^2/s]	Diffusivity in solid

// Separator (2)
const double brugg2 = 1.5;      	       		// [1]        Brugg coefficient
const double eps2 = 0.45; 	    			// [1]        separator porosity

//temperature params
const bool simulate_temperature = false; //Whether the temperature should be simulated
const bool use_comsol_for_kappa_and_diff = false;
const double InitT   = 298.15;              		// [K]        battery temperature
const double h_temp = 1.0;				// [W m^-2 K^-1]	effective heat transfer coefficient 1, 10, 19
const double u_ref_temp_pos = 1.0;		// []			open circuit potential under reference temp positive
const double u_ref_temp_neg = 1.0;		// []			open circuit potential under reference temp negative
const double lambda_pos_temp = 1.580;		// [W m^-1 K^-1]	thermal conductivity
const double lambda_neg_temp = 1.040;		// [W m^-1 K^-1]	thermal conductivity
const double lambda_sep_temp = 0.344;		// [W m^-1 K^-1]	thermal conductivity
const double Cp_pos_temp = 1100.0;		// [J kg^-1 K^-1]	specific heat
const double Cp_neg_temp = 1100.0;		// [J kg^-1 K^-1]	specific heat
const double Cp_sep_temp = 1100.0;		// [J kg^-1 K^-1]	specific heat
const double T_env_temp = 293.15;		// [K] environmental temperature
const double rho_pos_temp = 2328.5;		// [kg m^-3]		density
const double rho_neg_temp = 1347.33;		// [kg m^-3]		density
const double rho_sep_temp = 1008.98;		// [kg m^-3]		density

// Butler-Volmer general coefficients
const double alpha_a =0.5;
const double alpha_c =0.5;
//const double alpha_a =0.3;
//const double alpha_c =0.5;

//Aging params
const bool simulate_aging = false;
const double fakeAgingMultiplier = 1;  // use this to make aging faster
const double initPFilm = 1e-9; //[m] initial film size of the byproduct
const double rho_p = 2.1e3;  //[kg/m^3] density of the byproduct
const double Mp = 7.3e4;     //[mol/kg]
const double ios = 1.5e-6/F;   //[A/m^2]	// RF modif:: bacha na to, Ramadass ma tok vcetne F!!!
const double RSei = 0.01;	 //[Ohm*m^2] initial resistance of the film
const double Kp = 1;		 //[S/m] conductivity of the byproduct
const double URefS = 0.4;    //[V] reference voltage for the byproduct reaction

// Initial concentration profiles
// [mol/m^3]
inline double c_init(double x){
	return 1200.0;
	//return 200.0 + 200.0 * sin(PI/L*(x - L/2.0));
}

double c_el(int i); //Concentration in electrolyte via global cell index <0,N-1>
double t_el(int i); //Temperature in electrolyte via global cell index <0,N-1>
inline double diff_el(int i) //Diffusivity in electrolyte
{
	if (use_comsol_for_kappa_and_diff)
	{
		double cei = c_el(i);
		double diff_el = 1e-4 * pow(10.0, -4.43 - 54/(t_el(i)-229-5e-3*cei) - 0.22*1e-3*cei); //[m^2/s] Comsol - article Diffusivity in electrolyte
		return diff_el * tau(SimPart(i));
	}
	else
	{
		double diff_el = 7.5e-10;  //[m^2/s]	Dao Diffusivity in electrolyte
		return diff_el * tau(SimPart(i));
	}

}

// open-circuit pontential
// i.... global cell index
double U(int i, bool debug=false);
const bool usePiecewiseLinearU1 = true; //Whether the U1 should be calculate by piecewise linear approx (tru), or by Dao's formula (false)

// tortuosity factor (eps ^ brugg)
// ei .... domain index
inline double tau(SimParts ei)		// [-]        dimensionless tortuosity factor
{
	static const double coefs[] = {0, pow(eps1,brugg1), pow(eps2,brugg2), pow(eps3,brugg3)};
	switch (ei)
	{
		case E1: return coefs[1];
		case E2: return coefs[2];
		case E3: return coefs[3];
		default: return 0;
	}
	return 0;
}

// returns kappa as function of concentration, i - global cell index
inline double kappa(int i)
{
	double cei = c_el(i);
	if (use_comsol_for_kappa_and_diff)
	{
		double T = t_el(i);
		double aux = -10.5 + 0.668*1e-3*cei + 0.494*1e-6*cei*cei + 0.074*T - 1.78*1e-5*cei*T - 8.86*1e-10*cei*cei*T - 6.96*1e-5*T*T + 2.8*1e-8*cei*T*T;
		return 1e-4 * cei * aux*aux; // Comsol - article
	}
	else
	{
		return 4.1253e-2 + 5.007e-4 * cei - 4.7212e-7 *cei*cei + 1.5094e-10*cei*cei*cei - 1.6018e-14*cei*cei*cei*cei; //Dao
	}
}

// i .... global cell index
// ei ... domain index
inline double kappa_eff(int i, SimParts ei)
{
    return tau(ei) * kappa(i);
}

// ----------------------- algorithm parameters -----------------------

const int N=100; 		//Number of elements to divide area in
const int N_solid = 50; //Number of elements for each N element (for simulation of solid diffusion)
const int iB = (int)(xB/L * (N-1.0) + 1.0); //Index of element where separator starts (position xB)
const int iC = (int)(xC/L * (N-1.0) + 1.0); //Index of element where negative electrode starts (position xC);
const double hNorm = L/(N-1.0);
const double hInv =  (N-1.0)/L;
//RF8.3. const int DiffStepsToPotential = (int)1e3; //How many diffusion steps should be done for one potential one
const int ItersToRender = 150; //How many iterations before one render
const int DefaultSaveAfter = 10000; //Do save after this much seconds (if not overriden from command line)

// numerical solver setup
#ifdef USE_NEW_INTEGRAL
const double eps=1e-14;					// terminating coefficient for the iteration (difference between successive iterations)
#else
//    #define Vlada_damping_adaptivity	// !!! nepouzivat adaptivitu pro new integral2.cpp
const double eps=1e-7;					// terminating coefficient for the iteration (difference between successive iterations)
#endif
const double eps_temp = 1e-3;				// terminating residual size for temperature diffusion
const int max_it= (int)1e6;					// maximum iterations
const int max_it_temp = 30;				// max iterations for temperature diffusion
//const int N=1e4;						// vector dimensions
const int it_print=1000;				// print at this iteration mod if V >= 2
const int V=0;							// verbosity 0: none 2: some 10: full

#ifdef  Vlada_damping_adaptivity
const double Vlada_damping_default = 1.0;//0.005;		// iteration damping 1 ... full iteration 0... no progress
#else
const double Vlada_damping_default = 1e-2;			// iteration damping 1 ... full iteration 0... no progress
#endif

const double time_delta = 1e-3; //dt in simulation
const int DiffStepsToPotential_default = 100;//(int)1e3; //How many diffusion steps should be done for one potential one


//#define useOPENMP
const bool useSolidDiffusionContinuousMegaStepSpeedup = true; // perform DiffStepsToPotential steps continously ---> use openMP to speed up the computation
const bool useDiffusionLongStepSpeedup = true;			// use DiffStepsToPotential * time_delta as a single time step for the diffusion in electrolyte ---> speedup
const bool useImplicitSolver = true;	// true = use implicit solver for diffusion ODEs, false = use explicit solver for diffusion ODEs

inline bool IsPositiveEl(int i){return i < iB;}
inline bool IsNegativeEl(int i){return i >= iC;}
inline bool IsSeparator(int i){return i>=iB && i < iC;}
inline SimParts SimPart(int i){
	//if (i < 0 || i >= N) throw "Index out of simulation range";
	if (i < iB) return E1;
	else if (i >= iC) return E3;
	else return E2;
}


// ------------------------- I/O path setup --------------------------

#define ExportDir "export"
#define SaveDir "saves"
#define AuxDir "res"
#define AuxUHistoryFilePath "res/u_hist.txt"

// ----------------------- cycling methodology -----------------------

void Log(const char* str, ...);
void OnChargedChange(bool discharged);
double RemoveMult(const double& val, const double& mult);
int FindTInCycle(const double* times, int numTimes, double& t);
double SOC();
double Voltage();
void SetSolverParams(double dt, double damping, int diff_steps_to_potential);

extern double Iapp;				// [A/m^2]
extern int ChargingPhase;		// -2: const volt discharg, -1: const current dischare, 1 const current charge, 2 const voltage charge
const int StartChargingPhase = -1;
//double Iapp = 0.25*1e4;				// 0.25 A/cm^2 from https://books.google.cz/books?id=ZDRxBAAAQBAJ&pg=PA182&lpg=PA182&dq=typical+current+density+applied+to+lithium+ion+battery&source=bl&ots=F9hD8GIby4&sig=fBAGWaOc4gJyeeayGGkMVnvEhnk&hl=en&sa=X&ved=0CGQQ6AEwCGoVChMI47TziqSryAIVCwUsCh2TKAcl#v=onepage&q=typical%20current%20density%20applied%20to%20lithium%20ion%20battery&f=false

// 1C current
const double C = 2.5;
const double current_collector_area = 0.18;

// the functions below return true if the respective experiment phase is over.

inline bool CC_Charge(double I_C, double U_max, double & Iapp)
{
	static bool first_call = true;
	if(first_call) { first_call = false; Log("CC charging: I_C = %lf A, U_max = %lf V.", I_C, U_max); }

	Iapp = I_C / current_collector_area;
	return( first_call = Voltage()>U_max );
}

inline bool CCCV_Charge(double I_C, double U_max, double I_min, double tau_relax, double t, double & Iapp)
{
	static bool first_call = true;
	if(first_call) { first_call = false; Log("CCCV charging: I_C = %lf A, U_max = %lf V, I_min = %lf A, tau_relax = %lf s.", I_C, U_max, I_min, tau_relax); }

	enum CCCV_Phase { CC, CV, RELAX };
	static CCCV_Phase phase = CC;
	static double t_relax_start;

	const double I_step = 0.5;
	const double U = Voltage();

	switch(phase)
	{
		case CC:	Iapp = I_C / current_collector_area;
				if(U > U_max) phase = CV;
				break;
		case CV:	Iapp += (U<U_max) ? I_step : -I_step;
				if(Iapp < I_min) { t_relax_start = t; phase = RELAX; }
				break;
		case RELAX:	Iapp = 0;
				if(t-t_relax_start > tau_relax) { phase = CC; return( first_call = true ); }
	}
	return(false);
}

inline bool CC_Discharge(double I_D, double U_min, double & Iapp)
{
	static bool first_call = true;
	if(first_call) { first_call = false; Log("CC discharging: I_D = %lf A, U_min = %lf V.", I_D, U_min); }

	Iapp = -I_D / current_collector_area;
	return( first_call = Voltage()<U_min );
}

inline bool InitCycle(double t, double & Iapp)
{
	static int cycle_no = 0;
	cycle_no++;
	Log("Cycle %d init.", cycle_no);

	Iapp = 0.0;
	return(true);
}

inline bool Cycle(double I_D, double U_min, double I_C, double U_max, double t, double & Iapp)
{
	enum CyclePhase { INIT, DISCHARGE, CHARGE };
	static CyclePhase phase = INIT;

	switch(phase) {
		case INIT:		if(InitCycle(t, Iapp)) phase = DISCHARGE;
					break;
		case DISCHARGE:		if(CC_Discharge(I_D, U_min, Iapp)) phase = CHARGE;
					break;
		case CHARGE:		if(CC_Charge(I_C, U_max, Iapp)) { phase = INIT; return(true); }
	}
	return(false);
}

inline bool LimitedPattern(double t, double & Iapp)
{
	static bool next_interval = true;
	static double t_interval_start;
	static int i = 0;
	static bool cutoff;

	// pattern specification (for discharging only)
	double I_D[] = { 2.5, 0.0, 10.0, 0.0, 25.0, 0.0, 50.0, 0.0 };
	double tau[] = { 36.*C/2.5*5., 600.0, 36.*C/10.*5., 600.0, 36.*C/25.*5., 600.0, 36.*C/50.*5., 600.0 };
	double U_min = 2.0;
	int pattern_length = sizeof(I_D) / sizeof(double);

	if(next_interval) {
		Log("Limited pattern; interval %d, I_D = %lf A, tau = %lf s, U_min = %lf V.", i+1, I_D[i], tau[i], U_min);
		t_interval_start = t;
		next_interval = false;
		cutoff = false;
	}

	// proceed to the next time interval
	if(t-t_interval_start > tau[i]) {
		next_interval = true;
		if((++i)==pattern_length) { i = 0; return(true); }
	}

	if(Voltage()<U_min) cutoff = true;	// Iapp will be zero for the rest of the current time interval
	Iapp = cutoff ? 0.0 : -I_D[i] / current_collector_area;

	return(false);
}

inline bool StabilizeTemp(double t, double & Iapp)
{
	// TODO: add the function to evaluate cell temperature and perform the test here

	Iapp = 0.0;
	// for now, we terminate this phase immediately
	return(true);
}

inline bool InitAssessment(double t, double & Iapp)
{
	static int assessment_no = 0;
	assessment_no++;
	Log("Assessment %d init.", assessment_no);

	Iapp = 0.0;
	return(true);
}

inline bool CellHealthAssessment(double t, double & Iapp)
{
	enum HealthAssessmentPhase { INIT, DISCHARGE1, DISCHARGE2, CHARGE1, CHARGE2, CHARGE3, STABILIZE_TEMP, LIMITED_PATTERN };
	static HealthAssessmentPhase phase = INIT;

	switch(phase) {
		case INIT:		if(InitAssessment(t, Iapp)) phase = DISCHARGE1;
					break;
		case DISCHARGE1:	if(CC_Discharge(4*C, 2.0, Iapp)) phase = CHARGE1;
					break;
		case CHARGE1:		if(CCCV_Charge(4*C, 3.6, 0.1, 300.0, t, Iapp)) phase = STABILIZE_TEMP;
					break;
		case STABILIZE_TEMP:	if(StabilizeTemp(t,Iapp)) phase = LIMITED_PATTERN;
					break;
		case LIMITED_PATTERN:	if(LimitedPattern(t,Iapp)) phase = CHARGE2;
					break;
		case CHARGE2:		if(CCCV_Charge(4*C, 3.6, 0.1, 300.0, t, Iapp)) phase = DISCHARGE2;
					break;
		case DISCHARGE2:	if(CC_Discharge(1*C, 2.0, Iapp)) phase = CHARGE3;
					break;
		case CHARGE3:		if(CCCV_Charge(4*C, 3.6, 0.1, 300.0, t, Iapp)) { phase = INIT; return(true); }
	}
	return false;
}


inline bool InitExperiment(double t, double & Iapp)
{
	Log("Experiment init.");

	Iapp = 0.0;
	return(true);
}

inline void AgingExperiment(double t)
{
	enum ExperimentPhase { INIT, CELL_HEALTH_ASSESSMENT, CYCLE };
	static ExperimentPhase phase = INIT;

	static int cycle_no = 0;

	switch(phase) {
		case INIT:			if(InitExperiment(t, Iapp)) phase = CELL_HEALTH_ASSESSMENT;
						break;
		case CELL_HEALTH_ASSESSMENT:	if(CellHealthAssessment(t, Iapp)) phase = CYCLE;
						break;
		case CYCLE:			if(Cycle(4*C, 2.0, 4*C, 3.6, t, Iapp))
							if((++cycle_no)==200) { cycle_no=0; phase = CELL_HEALTH_ASSESSMENT; }
	}
}

// -------------------------------

inline double SimpleChargingCycle(double t)
{
	int dir = Iapp <= 0 ? -1 : 1;
	if (dir < 0 && Voltage() < 2.5) {dir*=-1; Log("Completely discharged.");}
	if (dir > 0 && Voltage() > 3.5) {dir*=-1; Log("Completely charged.");}
	return dir*30;
}

inline void SetCurrentIapp(double t)
{
	double dt = time_delta;
	double Vlada_damping = Vlada_damping_default;
	int DiffStepsToPotential = DiffStepsToPotential_default;

	AgingExperiment(t);

	if(Iapp<0. && Voltage()<3.3) dt = 1e-4;
	if(fabs(Iapp)>100.0) { dt = 1e-4; DiffStepsToPotential = 10; }
	SetSolverParams(dt, Vlada_damping, DiffStepsToPotential);
}

#endif //__PARAMS_H__
