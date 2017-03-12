#ifndef __PARAMS_H__
#define __PARAMS_H__
#include <math.h>

typedef double real;
enum SimParts{ E1=1, E2=2, E3=3, S1=4, S3=5};

const real StartingIapp = -30;//Dao 250.0; // [A/m^2]
extern real Iapp;				// [A/m^2]
//real Iapp = 0.25*1e4;				// 0.25 A/cm^2 from https://books.google.cz/books?id=ZDRxBAAAQBAJ&pg=PA182&lpg=PA182&dq=typical+current+density+applied+to+lithium+ion+battery&source=bl&ots=F9hD8GIby4&sig=fBAGWaOc4gJyeeayGGkMVnvEhnk&hl=en&sa=X&ved=0CGQQ6AEwCGoVChMI47TziqSryAIVCwUsCh2TKAcl#v=onepage&q=typical%20current%20density%20applied%20to%20lithium%20ion%20battery&f=false

// numerical solver setup
const real eps=1e-10;					// terminating coefficient for the iteration (difference between successive iterations)
const int max_it=1e5;					// maximum iterations
//const int N=1e4;					// vector dimensions
const int it_print=1000;				// print at this iteration mod if V >= 2
const int V=2;					// verbosity 0: none 2: some 10: full
const real Vlada_damping = 0.005;			// iteration damping 1 ... full iteration 0... no progress

// global physical constants
const real T   = 200.15;//453.15;//353.15;//298.15; //Subramanian;//293.15;              		// [K]        battery temperature
const real R   = 8.314;//Dao 8.3145;              		// [J/mol/K]  universal gas constant
const real F   = 96487;//Dao 96458.3;             		// [C/mol]    Faraday constant
const real tp0= 0.364;//Subramanian 0.363;         			// [1]        transferrence number of Li ions
const real PI = 3.14159265358;			// Pi

// dimensions
const real xA = 0; 					// [m]
const real xB = 8e-5;					// [m]
const real xC = xB+2.5e-5;				// [m]
const real xD = xC+8.8e-5;				// [m]
const real L = xD-xA;					// [m]        domain length

//Diffusion constants
const real diff_el = 7.5e-10;  //[m^2/s]	Diffusivity in electrolyte

// Positive electrode (1)
const real sigma1 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const real R1s  = 2e-6;            	  		// [m]        particle radius
const real eps1 = 0.385; 				// [1]        electrode porosity
const real eps1f= 0.025;
const real brugg1 = 4.0;				// [1]        Brugg coefficient
const real a1 = 3.0/R1s*(1.0-eps1-eps1f);		//[m^2]      specific pore area
const real sigma1_eff = sigma1*(1.0-eps1-eps1f);	// effective conductivity
const real K1=2.344e-11;				
const real csmax1=51554.0;
const real csurf1_factor=0.4995;//Subramanian 0.4955;// Dao 0.5;
const real diff_solid1 = 1e-14;  //[m^2/s]	Diffusivity in solid

// Nagative electrode (3)
const real sigma3 = 100.0;            		// [S/m]      electrical conductivity (electrode);
const real R3s  = 2e-6;            	  		// [m]        particle radius
const real eps3 = 0.485; 	    			// [1]        electrode porosity
const real eps3f= 0.0326;
const real brugg3 = 4.0;      	       		// [1]        Brugg coefficient
const real a3 = 3.0/R3s*(1.0-eps3-eps3f);		//[m^2]      specific pore area
const real sigma3_eff = sigma3*(1.0-eps3-eps3f);	// effective conductivity
const real K3=5.0307e-11;
const real csmax3=30555.0;
const real csurf3_factor=0.8551;// Dao 0.5;
const real diff_solid3 = 3.9e-14;  //[m^2/s]	Diffusivity in solid

// Separator (2)
const real brugg2 = 4.0;      	       		// [1]        Brugg coefficient
const real eps2 = 0.724; 	    			// [1]        separator porosity

// Concentration profiles
// [mol/m^3]
inline real c_init(real x){
	return 1000.0;// Dao
	const double s1 = 5.0e6, s2 =4e5, s3=1.985e6;
	double res = 200.0;
	if (x < xB) return res + x*s1;
	res += xB*s1;
	if (x < xC) return res + (x - xB)*s2;
	res += (xC-xB)*s2;
	return res + (x - xC)*s3;
	//return 200.0 + 200.0 * sin(PI/L*(x - L/2.0));*/
}
/*
inline real c(real x) {return c_init(x)}DiffStepsToPotential
inline real csurf1(real x) { return csurf1_factor*csmax1; }
inline real csurf3(real x) { return csurf3_factor*csmax3; }
*/
real c(real x);
real csurf1(real x);
real csurf3(real x);

// open-circuit pontential
// x.... position
// ei .. domain index
inline real U(real x, int ei)
{
	real theta;
	switch (ei)
	{
		case 1:
			theta=csurf1(x)/csmax1;
			return (-4.875 + 5.839*theta - 1.507*theta*theta*theta + 0.531 * theta*theta*theta*theta*theta)/(theta - 1.005);  	// Dao
		case 3:
			theta=csurf3(x)/csmax3;
			return 0.15 - 0.10*theta + 0.00778/theta;   // Dao
	}
	return 0;
}

// tortuosity factor (eps ^ brugg)
// ei .... domain index
inline real tau(int ei)		// [-]        dimensionless tortuosity factor
{
	switch (ei)
	{
		case 1: return pow(eps1, brugg1);
		case 2: return pow(eps2, brugg2);
		case 3: return pow(eps3, brugg3);
	}
	return 0;
}

// returns kappa as function of concentration
inline real kappa(real x)
{
	real cx=c(x);
// 	return 4.1253e-2 + 5.007e-4 * cx - 4.7212e-7 *cx*cx + 1.5094e-10*cx*cx*cx - 1.6018e-14*cx*cx*cx*cx;     // Dao
        return 1e-4 * cx * pow(-10.5 + 0.668*1e-3*cx + 0.494*1e-6*cx*cx + 0.074*T - 1.78*1e-5*cx*T - 8.86*1e-10*cx*cx*T - 6.96*1e-5*T*T + 2.8*1e-8*cx*T*T, 2.0);  // Comsol - article
}

// x .... position
// ei ... domain index
inline real kappa_eff(real x, int ei)
{
	return tau(ei) * kappa(x);
}


//-------------Other parts
const int N=(193+1)*1; 		//Number of elements to divide area in
const int N_solid = 11; //Number of elements for each N element (for simulation of solid diffusion)
const int iB = xB/L * (N-1); //Index of element where separator starts (position xB)
const int iC = xC/L * (N-1); //Index of element where negative electrode starts (position xC);
const int DiffStepsToPotential = 2e3; //How many diffusion steps should be done for one potential one
const int ItersToRender = 1000;// 150; //How many iterations before one render
const real time_delta = 0.00005; //dt in diffusion simulation
const int maxTime = 10000; //max time in seconds to create history
#endif //__PARAMS_H__
