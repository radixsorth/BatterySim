#include "solution.h"

Solution sol(N);

real c(real x)
{
	real dx = L/(N-1);
	int i = (x-xA)/dx;
	return max(1e-10, sol.ce.get(i));
}
real csurf1(real x)
{
	real dx = (xB - xA)/(iB-1);
	int i = (x - xA)/dx;
	return min(csmax1, max(1e-10,(sol.cs1[i])[sol.cs1[i].N()-2]));
}
real csurf3(real x)
{
	real dx = (xD - xC)/(N-iC-1);
	int i = (x - xC)/dx;
	return min(csmax3, max(1e-10,(sol.cs3[i])[sol.cs3[i].N()-2]));
}


void handleEdge(Vector & u, const Vector & De, int x)
{
	u[x] = (De[x-1]*u[x-1] + De[x]*u[x+1])/(De[x-1]+De[x]);
}
double fluxp(const Vector & u, const Vector & De, int x)
{
	return De[x]*(u[x+1]-u[x]);
}
double fluxm(const Vector & u, const Vector & De, int x)
{
	return De[x-1]*(u[x]-u[x-1]);
}

void Solution::simDiffusion(real dt)
{
	const double transf_pos = 885000 * (1 - tp0);
	const double transf_neg = 723600 * (1 - tp0);
	const double hInv = (N-1)/L; //inversion of h
	const double coeff = dt*hInv*hInv; // dt/h^2
	
	ce_aux.fill(0);
	for (int i = 1; i < ce_aux.N()-1; i++)
	{
		ce_aux[i] = coeff*(fluxp(ce, De, i)-fluxm(ce, De, i));
	}
	for (int i =0; i < iB; i++) 	ce_aux[i] += dt*transf_pos*j1[i];
	for (int i =iC; i < N; i++) 	ce_aux[i] += dt*transf_neg*j3[i-iC];
	
	for (int i = 1; i < N; i++) {ce[i] += ce_aux[i]; if (ce[i] < 0) ce[i] = 0;}
	ce[0] = ce[1]; ce[ce.N()-1]=ce[ce.N()-2];
	//handleEdge(iB); handleEdge(iC);
}

void SimSolidDiffusion(Vector & cs, Vector & cs_aux, real dt, real J, real R_solid, real diff_solid)
{
	//VAR(d,uc)[_] = param[D] * h_sq * ( VAR(u,uc)[p] - 2*VAR(u,uc)[_] + VAR(u,uc)[m] ) + pd[_].diff_coef * h * ( VAR(u,uc)[p] - VAR(u,uc)[_] );
	real dx = R_solid/(cs.N() -2); //-2 because last point is just virtual, x should be equal to R in i = N-2;
	cs[0]  = cs[1];
	cs[cs.N()-1] = cs[cs.N()-2] - J/diff_solid*dx;
	
	for (int i = 1; i < cs.N()-1; i++)
		cs_aux[i] = cs[i] + diff_solid*dt/(dx*dx)*(cs[i-1] - 2*cs[i] + cs[i+1]) + dt/dx*2*diff_solid/(dx*i)*(cs[i] - cs[i-1]);
	for (int i = 1; i < cs.N()-1; i++) {cs[i] = cs_aux[i]; if (cs[i] < 0) cs[i] = 0;}

	if (isnan(cs[cs.N()-2])) {
		throw "NAN in solid diffusion\n";
	}
}

void Solution::simSolidDiffusion(real dt)
{
	for (unsigned int i = 0; i < cs1.size(); i++)
		SimSolidDiffusion(cs1[i], cs_aux, dt, j1[i], R1s, diff_solid1);
	for (unsigned int i = 0; i < cs3.size(); i++)
		SimSolidDiffusion(cs3[i], cs_aux, dt, j3[i], R3s, diff_solid3);	
}


