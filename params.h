#ifndef __PARAMS_H__
#define __PARAMS_H__
#include <math.h>
#include <vector>

#define USE_NEW_INTEGRAL  // use integral2.cpp if set


enum SimParts{ None = 0, E1=1, E2=2, E3=3, S1=4, S3=5};
SimParts SimPart(int i);
double tau(SimParts ei);

void Log(const char* str, ...);
void OnChargedChange(bool discharged);
double RemoveMult(const double& val, const double& mult);
int FindTInCycle(const double* times, int numTimes, double& t);
double SOC();
double Voltage();

extern double Iapp;				// [A/m^2]
extern int ChargingPhase;		// -2: const volt discharg, -1: const current dischare, 1 const current charge, 2 const voltage charge
const int StartChargingPhase = -1;
//double Iapp = 0.25*1e4;				// 0.25 A/cm^2 from https://books.google.cz/books?id=ZDRxBAAAQBAJ&pg=PA182&lpg=PA182&dq=typical+current+density+applied+to+lithium+ion+battery&source=bl&ots=F9hD8GIby4&sig=fBAGWaOc4gJyeeayGGkMVnvEhnk&hl=en&sa=X&ved=0CGQQ6AEwCGoVChMI47TziqSryAIVCwUsCh2TKAcl#v=onepage&q=typical%20current%20density%20applied%20to%20lithium%20ion%20battery&f=false

inline double OndrasCycle(double t)
{
	const double IappCycVal[] = {-30,-150,0,150};
	const double IappCycTime[] = {40,10,40,10};
	const double IappCycVal2[] = {30,150,0,-150};
	const double IappCycTime2[] = {40,10,40,10};
	const double IappCycleSwitchTime = 1000;

	t = RemoveMult(t, 2*IappCycleSwitchTime);
	if (t >= IappCycleSwitchTime)
	{
		int index = FindTInCycle(IappCycTime2, sizeof(IappCycTime2)/sizeof(double), t);
		return IappCycVal2[index];
	}
	else
	{
		int index = FindTInCycle(IappCycTime, sizeof(IappCycTime)/sizeof(double), t);
		return IappCycVal[index];
	}
	return 0;
}

inline double TimeBasedCycle(double t)
{
	const double IappCycVal[] = {-30,0,30,0};
	const double IappCycTime[] = {4000,100,4000,100};
	int index = FindTInCycle(IappCycTime, sizeof(IappCycTime)/sizeof(double), t);
	return IappCycVal[index];
}

inline double ChargingCycle(double t)
{
	int dir = Iapp <= 0 ? -1 : 1;
	if (dir < 0 && Voltage() < 3.5) {dir*=-1; Log("Completely discharged.");}
	if (dir > 0 && Voltage() > 4.5) {dir*=-1; Log("Completely charged.");}
	return dir*30;
}

inline double ComplexChargingCycle(double t)
{
	const double constantCurrent = 30;
	const double chargingVoltage = 4.5;
	const double dischargingVoltage = 3.5;
	const double changeStep = 0.5;
	const double stopThreshold = 0.5*constantCurrent;
	const double currentVoltage = Voltage();
	double resIapp = 0;
	switch(ChargingPhase)
	{
		case -2:
			resIapp = Iapp + (currentVoltage < dischargingVoltage? +changeStep : -changeStep);
			if (resIapp >= -stopThreshold) {ChargingPhase = 1; OnChargedChange(true);}
			break;
		case -1:
			resIapp = -constantCurrent;
			if (currentVoltage < dischargingVoltage) ChargingPhase = -2;
			break;
		case  1:
			resIapp =  constantCurrent;
			if (currentVoltage > chargingVoltage) ChargingPhase = 2;
			break;
		case  2:
			resIapp = Iapp + (currentVoltage < chargingVoltage? +changeStep : -changeStep);
			if (resIapp <= stopThreshold) {ChargingPhase = -1; OnChargedChange(false);}
			break;
	}
	return resIapp;
}

inline void SetCurrentIapp(double t)
{
	Iapp = ComplexChargingCycle(t);
}

// numerical solver setup
//const double eps=1e-10;					// terminating coefficient for the iteration (difference between successive iterations)
#ifdef USE_NEW_INTEGRAL
const double eps=1e-15;					// terminating coefficient for the iteration (difference between successive iterations)
#else
    #define Vlada_damping_adaptivity	// !!! nepouzivat adaptivitu pro new integral2.cpp
const double eps=1e-7;					// terminating coefficient for the iteration (difference between successive iterations)
#endif
const double eps_temp = 1e-2;				// terminating residual size for temperature diffusion
const int max_it= (int)1e6;					// maximum iterations
const int max_it_temp = 30;				// max iterations for temperature diffusion
//const int N=1e4;						// vector dimensions
const int it_print=1000;				// print at this iteration mod if V >= 2
const int V=0;							// verbosity 0: none 2: some 10: full

#ifdef  Vlada_damping_adaptivity
//const double Vlada_damping = 0.005;		// iteration damping 1 ... full iteration 0... no progress
const double Vlada_damping = 1.0;//0.005;		// iteration damping 1 ... full iteration 0... no progress
#else
const double Vlada_damping = 0.005;		// iteration damping 1 ... full iteration 0... no progress
#endif

// global physical constants
const double R   = 8.314;              		// [J/mol/K]  universal gas constant
const double F   = 96487;             		// [C/mol]    Faraday constant
const double tp0= 0.363;         			// [1]        transferrence number of Li ions
const double PI = 3.14159265358;			// Pi

// dimensions
const double xA = 0; 					// [m]
const double xB = 8e-5;					// [m]
const double xC = xB+2.5e-5;				// [m]
const double xD = xC+8.8e-5;				// [m]
const double L = xD-xA;					// [m]        domain length

// Positive electrode (1)
const double sigma1 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const double R1s  = 2e-6;            	  		// [m]        particle radius
const double eps1 = 0.385; 				// [1]        electrode porosity
const double eps1f= 0.025;
const double brugg1 = 4.0;				// [1]        Brugg coefficient
const double a1 = 3.0/R1s*(1.0-eps1-eps1f);		//[m^-1]      specific pore area
const double sigma1_eff = sigma1*(1.0-eps1-eps1f);	// effective conductivity
const double K1=2.344e-11;				
const double csmax1=51554.0;
const double csurf1_factor=0.4955;
const double diff_solid1 = 1e-14;  //[m^2/s]	Diffusivity in solid

// Nagative electrode (3)
const double sigma3 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const double R3s  = 2e-6;            	  		// [m]        particle radius
const double eps3 = 0.485; 	    			// [1]        electrode porosity
const double eps3f= 0.0326;
const double brugg3 = 4.0;      	       		// [1]        Brugg coefficient
const double a3 = 3.0/R3s*(1.0-eps3-eps3f);		//[m^-1]      specific pore area
const double sigma3_eff = sigma3*(1.0-eps3-eps3f);	// effective conductivity
const double K3=5.0307e-11;
const double csmax3=30555.0;
const double csurf3_factor=0.8551;
const double diff_solid3 = 3.9e-14;  //[m^2/s]	Diffusivity in solid

// Separator (2)
const double brugg2 = 4.0;      	       		// [1]        Brugg coefficient
const double eps2 = 0.724; 	    			// [1]        separator porosity

//temperature params
const bool simulate_temperature = !true; //Whether the temperature should be simulated
const bool use_comsol_for_kappa_and_diff = false;
const double InitT   = 298.15;              		// [K]        battery temperature
const double h_temp = 1.0;				// [W m^-2 K^-1]	effective heat transfer coefficient 1, 10, 19
const double u_ref_temp_pos = 1.0;		// []			open circuit potential under reference temp positive
const double u_ref_temp_neg = 1.0;		// []			open circuit potential under reference temp negative
const double lambda_pos_temp = 1.580;		// [W m^-1 K^-1]	thermal conductivity
const double lambda_neg_temp = 1.040;		// [W m^-1 K^-1]	thermal conductivity
const double lambda_sep_temp = 0.344;		// [W m^-1 K^-1]	thermal conductivity
const double Cp_pos_temp = 1269.21;		// [J kg^-1 K^-1]	specific heat
const double Cp_neg_temp = 1437.4;		// [J kg^-1 K^-1]	specific heat
const double Cp_sep_temp = 1978.16;		// [J kg^-1 K^-1]	specific heat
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
const bool simulate_aging = true;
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
	return 1000.0;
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
double U(int i);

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


//-------------Other parts
const int N=100; 		//Number of elements to divide area in
const int N_solid = 50; //Number of elements for each N element (for simulation of solid diffusion)
const int iB = (int)(xB/L * (N-1.0) + 1.0); //Index of element where separator starts (position xB)
const int iC = (int)(xC/L * (N-1.0) + 1.0); //Index of element where negative electrode starts (position xC);
const double hNorm = L/(N-1.0);
const double hInv =  (N-1.0)/L;
//RF8.3. const int DiffStepsToPotential = (int)1e3; //How many diffusion steps should be done for one potential one
const int ItersToRender = 150; //How many iterations before one render
const int DefaultSaveAfter = 10000; //Do save after this much seconds (if not overriden from command line)



#define useOPENMP
const bool useSolidDiffusionContinuousMegaStepSpeedup = true; // perform DiffStepsToPotential steps continously ---> use openMP to speed up the computation
const bool useDiffusionLongStepSpeedup = true;			// use DiffStepsToPotential * time_delta as a single time step for the diffusion in electrolyte ---> speedup
const bool useImplicitSolver = true;	// true = use implicit solver for diffusion ODEs, false = use explicit solver for diffusion ODEs

const double time_delta = 1e-2; //dt in simulation
const int DiffStepsToPotential = 100;//(int)1e3; //How many diffusion steps should be done for one potential one


inline bool IsPositiveEl(int i){return i < iB;}
inline bool IsNegativeEl(int i){return i >= iC;}
inline bool IsSeparator(int i){return i>=iB && i < iC;}
inline SimParts SimPart(int i){
	//if (i < 0 || i >= N) throw "Index out of simulation range";
	if (i < iB) return E1;
	else if (i >= iC) return E3;
	else return E2;
}


//-----------------Non simulation
#define ExportDir "export"
#define SaveDir "saves"
#define AuxDir "res"
#define AuxUHistoryFilePath "res/u_hist.txt"

#endif //__PARAMS_H__
