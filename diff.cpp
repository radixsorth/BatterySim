#include "solution.h"


void handleEdge(Vector & u, const Vector & De, int x)
{
	u[x] = (De[x-1]*u[x-1] + De[x]*u[x+1])/(De[x-1]+De[x]);
}
inline double Diff(const Vector & te, int i)
{
	double diff_el = 7.5e-10;  //[m^2/s]	Dao Diffusivity in electrolyte
	if (use_comsol_for_kappa_and_diff)
        diff_el = 1e-4 * pow(10.0, -4.43 - 54/(te[i]-229-5e-3*1000) - 0.22*1e-3*1000); //[m^2/s] Comsol - article Diffusivity in electrolyte (for c = 1000)
	return diff_el * tau(SimPart(i));
}

double fluxp(const Vector & u, const Vector & te, int x)
{
	return Diff(te, x)*(u[x+1]-u[x]);
}
double fluxm(const Vector & u, const Vector & te, int x)
{
	return Diff(te, x-1)*(u[x]-u[x-1]);
}

double jeNeg(const Vector & j3, const Vector & js3, int x)
{
	//if (simulate_aging) // Probably shouldn't be used
	//	return j3[x] + ((j3[x] < 0)? js3[x] : 0);
	return j3[x];
}
double jsNeg(const Vector & j3, const Vector & js3, int x)
{
	if (simulate_aging && j3[x] < 0) //When charging (j3 < 0), lower the amount of ions that gets to the solid
	{
		double res = j3[x] - js3[x];
		return res < 0? res : 0; //Can't change the direction
	}
	return j3[x];
}

void Solution::simDiffusion(double dt)
{
	const double transf_pos = a1 * (1.0 - tp0);
	const double transf_neg = a3 * (1.0 - tp0);
	const double hInv = (N-1)/L; //inversion of h
	const double coeff = dt*hInv*hInv; // dt/h^2
	
	ce_aux.fill(0);
	for (int i = 1; i < ce_aux.N()-1; i++)
	{
		ce_aux[i] = coeff*(fluxp(ce, te, i)-fluxm(ce, te, i));
	}
	for (int i =0; i < iB; i++) 	ce_aux[i] += dt*transf_pos*j1[i];
	for (int i =iC; i < N; i++) 	ce_aux[i] += dt*transf_neg*jeNeg(j3, js3, i-iC);
	
	for (int i = 1; i < N; i++) {ce[i] += ce_aux[i]; if (ce[i] < 0) ce[i] = 0;}
	ce[0] = ce[1]; ce[ce.N()-1]=ce[ce.N()-2];
	//handleEdge(iB); handleEdge(iC);
}

void SimSolidDiffusion(Vector & cs, Vector & cs_aux, double dt, double j, double R_solid, double diff_solid, double maxValue)
{
	//VAR(d,uc)[_] = param[D] * h_sq * ( VAR(u,uc)[p] - 2*VAR(u,uc)[_] + VAR(u,uc)[m] ) + pd[_].diff_coef * h * ( VAR(u,uc)[p] - VAR(u,uc)[_] );
	double dx = R_solid/(cs.N() -2); //-2 because last point is just virtual, x should be equal to R in i = N-2;
	cs[0]  = cs[1];
	cs[cs.N()-1] = cs[cs.N()-2] - j/diff_solid*dx;
	
	for (int i = 1; i < cs.N()-1; i++)
		cs_aux[i] = cs[i] + diff_solid*dt/(dx*dx)*(cs[i-1] - 2*cs[i] + cs[i+1]) + dt/dx*2*diff_solid/(dx*i)*(cs[i] - cs[i-1]);
	for (int i = 1; i < cs.N()-1; i++) {cs[i] = cs_aux[i]; if (cs[i] < 0) cs[i] = 0;}

	if (isnan(cs[cs.N()-2])) {
		throw "NAN in solid diffusion\n";
	}
}

void Solution::simSolidDiffusion(double dt)
{
	for (unsigned int i = 0; i < cs1.size(); i++)
		SimSolidDiffusion(cs1[i], cs_aux, dt, j1[i], R1s, diff_solid1, csmax1);
	for (unsigned int i = 0; i < cs3.size(); i++)
		SimSolidDiffusion(cs3[i], cs_aux, dt, jsNeg(j3, js3, i), R3s, diff_solid3, csmax3);
	copyCStoCSR();
}


