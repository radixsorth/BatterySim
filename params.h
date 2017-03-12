#ifndef __PARAMS_H__
#define __PARAMS_H__
#include <math.h>
#include <vector>

typedef double real;
enum SimParts{ None = 0, E1=1, E2=2, E3=3, S1=4, S3=5};

void Log(const char* str);
real RemoveMult(const real& val, const real& mult);
int FindTInCycle(const real* times, int numTimes, real& t);
real SOC();
real Voltage();

extern real Iapp;				// [A/m^2]
//real Iapp = 0.25*1e4;				// 0.25 A/cm^2 from https://books.google.cz/books?id=ZDRxBAAAQBAJ&pg=PA182&lpg=PA182&dq=typical+current+density+applied+to+lithium+ion+battery&source=bl&ots=F9hD8GIby4&sig=fBAGWaOc4gJyeeayGGkMVnvEhnk&hl=en&sa=X&ved=0CGQQ6AEwCGoVChMI47TziqSryAIVCwUsCh2TKAcl#v=onepage&q=typical%20current%20density%20applied%20to%20lithium%20ion%20battery&f=false

inline real OndrasCycle(real t)
{
	const real IappCycVal[] = {-30,-150,0,150};
	const real IappCycTime[] = {40,10,40,10};
	const real IappCycVal2[] = {30,150,0,-150};
	const real IappCycTime2[] = {40,10,40,10};
	const real IappCycleSwitchTime = 1000;

	t = RemoveMult(t, 2*IappCycleSwitchTime);
	if (t >= IappCycleSwitchTime)
	{
		int index = FindTInCycle(IappCycTime2, sizeof(IappCycTime2)/sizeof(real), t);
		return IappCycVal2[index];
	}
	else
	{
		int index = FindTInCycle(IappCycTime, sizeof(IappCycTime)/sizeof(real), t);
		return IappCycVal[index];
	}
	return 0;
}

inline real TimeBasedCycle(real t)
{
	const real IappCycVal[] = {-30,0,30,0};
	const real IappCycTime[] = {4000,100,4000,100};
	int index = FindTInCycle(IappCycTime, sizeof(IappCycTime)/sizeof(real), t);
	return IappCycVal[index];
}

inline real ChargingCycle(real t)
{
	int dir = Iapp < 0 ? -1 : 1;
	if (dir < 0 && Voltage() < 3.7) {dir*=-1; Log("Completely discharged.");}
	if (dir > 0 && SOC() > 0.9) {dir*=-1; Log("Completely charged.");}
	return dir*30;
}

inline real ComplexChargingCycle(real t)
{
	static int phase = -1; //-2: const volt discharg, -1: const current dischare, 1 const current charge, 2 const voltage charge
	const real constantCurrent = 30;
	const real chargingVoltage = 4.2;
	const real dischargingVoltage = 4.0;
	const real currentVoltage = Voltage();
	real resIapp = 0;
	switch(phase)
	{
		case -2:
			resIapp = currentVoltage < dischargingVoltage? Iapp + 0.5: Iapp - 0.5;
			if (resIapp >= -5) {phase = 1; Log("Completely discharged.");}
			break;
		case -1:
			resIapp = -constantCurrent;
			if (currentVoltage < dischargingVoltage) phase = -2;
			break;
		case  1:
			resIapp =  constantCurrent;
			if (currentVoltage > chargingVoltage) phase = 2;
			break;
		case  2:
			resIapp = currentVoltage < chargingVoltage? Iapp + 0.5: Iapp - 0.5;
			if (resIapp <= 5) {phase = -1;  Log("Completely charged.");}
			break;
	}
	return resIapp;
}

inline void SetCurrentIapp(real t)
{
	Iapp = ComplexChargingCycle(t);
}

// numerical solver setup
const real eps=1e-10;					// terminating coefficient for the iteration (difference between successive iterations)
const real eps_temp = 1e-3;				// terminating residual size for temperature diffusion
const int max_it= (int)1e6;					// maximum iterations
const int max_it_temp = 30;				// max iterations for temperature diffusion
//const int N=1e4;						// vector dimensions
const int it_print=1000;				// print at this iteration mod if V >= 2
const int V=0;							// verbosity 0: none 2: some 10: full
const real Vlada_damping = 0.005;		// iteration damping 1 ... full iteration 0... no progress

// global physical constants
const real R   = 8.314;              		// [J/mol/K]  universal gas constant
const real F   = 96487;             		// [C/mol]    Faraday constant
const real tp0= 0.363;         			// [1]        transferrence number of Li ions
const real PI = 3.14159265358;			// Pi

// dimensions
const real xA = 0; 					// [m]
const real xB = 8e-5;					// [m]
const real xC = xB+2.5e-5;				// [m]
const real xD = xC+8.8e-5;				// [m]
const real L = xD-xA;					// [m]        domain length

// Positive electrode (1)
const real sigma1 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const real R1s  = 2e-6;            	  		// [m]        particle radius
const real eps1 = 0.385; 				// [1]        electrode porosity
const real eps1f= 0.025;
const real brugg1 = 4.0;				// [1]        Brugg coefficient
const real a1 = 3.0/R1s*(1.0-eps1-eps1f);		//[m^-1]      specific pore area
const real sigma1_eff = sigma1*(1.0-eps1-eps1f);	// effective conductivity
const real K1=2.344e-11;				
const real csmax1=51554.0;
const real csurf1_factor=0.4955;
const real diff_solid1 = 1e-14;  //[m^2/s]	Diffusivity in solid

// Nagative electrode (3)
const real sigma3 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const real R3s  = 2e-6;            	  		// [m]        particle radius
const real eps3 = 0.485; 	    			// [1]        electrode porosity
const real eps3f= 0.0326;
const real brugg3 = 4.0;      	       		// [1]        Brugg coefficient
const real a3 = 3.0/R3s*(1.0-eps3-eps3f);		//[m^-1]      specific pore area
const real sigma3_eff = sigma3*(1.0-eps3-eps3f);	// effective conductivity
const real K3=5.0307e-11;
const real csmax3=30555.0;
const real csurf3_factor=0.8551;
const real diff_solid3 = 3.9e-14;  //[m^2/s]	Diffusivity in solid

// Separator (2)
const real brugg2 = 4.0;      	       		// [1]        Brugg coefficient
const real eps2 = 0.724; 	    			// [1]        separator porosity

//temperature params
const bool simulate_temperature = true; //Whether the temperature should be simulated
const real InitT   = 298.15;              		// [K]        battery temperature
const real h_temp = 1.0;				// [W m^-2 K^-1]	effective heat transfer coefficient 1, 10, 19
const real u_ref_temp_pos = 1.0;		// []			open circuit potential under reference temp positive
const real u_ref_temp_neg = 1.0;		// []			open circuit potential under reference temp negative
const real lambda_pos_temp = 1.580;		// [W m^-1 K^-1]	thermal conductivity
const real lambda_neg_temp = 1.040;		// [W m^-1 K^-1]	thermal conductivity
const real lambda_sep_temp = 0.344;		// [W m^-1 K^-1]	thermal conductivity
const real Cp_pos_temp = 1269.21;		// [J kg^-1 K^-1]	specific heat
const real Cp_neg_temp = 1437.4;		// [J kg^-1 K^-1]	specific heat
const real Cp_sep_temp = 1978.16;		// [J kg^-1 K^-1]	specific heat
const real T_env_temp = 293.15;		// [K] environmental temperature
const real rho_pos_temp = 2328.5;		// [kg m^-3]		density
const real rho_neg_temp = 1347.33;		// [kg m^-3]		density
const real rho_sep_temp = 1008.98;		// [kg m^-3]		density

//Aging params
const bool simulate_aging = true;
const real fakeAgingMultiplier = 1;  // use this to make aging faster
const real initPFilm = 1e-9; //[m] initial film size of the byproduct
const real rho_p = 2.1e3;  //[kg/m^3] density of the byproduct
const real Mp = 7.3e4;     //[mol/kg]
const real ios = 1.5e-6;   //[A/m^2]
const real RSei = 0.01;	 //[Ohm*m^2] initial resistance of the film
const real Kp = 1;		 //[S/m] conductivity of the byproduct
const real URefS = 0.4;    //[V] reference voltage for the byproduct reaction

// Initial concentration profiles
// [mol/m^3]
inline real c_init(real x){
	return 1000.0;
	//return 200.0 + 200.0 * sin(PI/L*(x - L/2.0));
}

real c_el(int i); //Concentration in electrolyte via global cell index <0,N-1>
real t_el(int i); //Temperature in electrolyte via global cell index <0,N-1>

// open-circuit pontential
// i.... global cell index
real U(int i);

// tortuosity factor (eps ^ brugg)
// ei .... domain index
inline real tau(SimParts ei)		// [-]        dimensionless tortuosity factor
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
real kappa(int i);

// i .... global cell index
// ei ... domain index
inline real kappa_eff(int i, SimParts ei)
{
	return tau(ei) * kappa(i);
}


//-------------Other parts
const int N=100; 		//Number of elements to divide area in
const int N_solid = 50; //Number of elements for each N element (for simulation of solid diffusion)
const int iB = (int)(xB/L * (N-1.0) + 1.0); //Index of element where separator starts (position xB)
const int iC = (int)(xC/L * (N-1.0) + 1.0); //Index of element where negative electrode starts (position xC);
const real hNorm = L/(N-1.0);
const real hInv =  (N-1.0)/L;
const int DiffStepsToPotential = (int)1e3; //How many diffusion steps should be done for one potential one
const int ItersToRender = 150; //How many iterations before one render
const real time_delta = 1e-3; //dt in simulation
const int DefaultSaveAfter = 1000; //Do save after this much seconds (if not overriden from command line)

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
