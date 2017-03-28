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

	if (useImplicitSolver)
	{
		if (!diffusion_DnMatrix_allocated)
		{
			MT.resize(N);
			MT.RHS.resize(N,1);
			diffusion_DnMatrix_allocated=true;
		}
		// assembly
		//first row
		MT.get(0,0) = 1.0;
		MT.get(0,1) = -1.0;
		MT.RHS.get(0,0) = 0;
		for (int i=1;i<iB;i++)
		{
			MT.get(i,i-1) = - coeff*Diff(te, i-1);
			MT.get(i,i) = eps1 + coeff*( Diff(te, i-1) + Diff(te, i)  );
			MT.get(i,i+1) = - coeff*Diff(te, i);
			MT.RHS.get(i,0) = eps1 * ce[i] + dt*transf_pos*j1[i];
		}
		for (int i=iB;i<iC;i++)
		{
			MT.get(i,i-1) = - coeff*Diff(te, i-1);
			MT.get(i,i) = eps2 + coeff*( Diff(te, i-1) + Diff(te, i)  );
			MT.get(i,i+1) = - coeff*Diff(te, i);
			MT.RHS.get(i,0) = eps2 * ce[i];
		}
		for (int i=iC;i<N-1;i++)
		{
			MT.get(i,i-1) = - coeff*Diff(te, i-1);
			MT.get(i,i) = eps3 + coeff*( Diff(te, i-1) + Diff(te, i)  );
			MT.get(i,i+1) = - coeff*Diff(te, i);
			MT.RHS.get(i,0) = eps3 * ce[i] + dt*transf_neg*jeNeg(j3, js3, i-iC);;
		}

		// last row
		MT.get(N-1,N-1) = 1.0;
		MT.get(N-1,N-2) = -1.0;
		MT.RHS.get(N-1,0) = 0;
		// solve
		MT.solve();
		// transfer
		for (int i=0;i<N;i++) ce[i] = fmax(0, MT.RHS.get(i,0) );
	} else
	{
		ce_aux.fill(0);
		for (int i = 1; i < ce_aux.N()-1; i++)
		{
			ce_aux[i] = coeff*(fluxp(ce, te, i)-fluxm(ce, te, i));
		}
		for (int i =0; i < iB; i++) 	ce_aux[i] += dt*transf_pos*j1[i];
		for (int i =iC; i < N; i++) 	ce_aux[i] += dt*transf_neg*jeNeg(j3, js3, i-iC);

		for (int i = 0; i < iB; i++)  ce[i] += ce_aux[i]/eps1;
		for (int i = iB; i < iC; i++) ce[i] += ce_aux[i]/eps2;
		for (int i = iC; i < N; i++)  ce[i] += ce_aux[i]/eps3;
		for (int i = 0; i < N; i++) if (ce[i] < 0) ce[i] = 0;
		ce[0] = ce[1]; ce[ce.N()-1]=ce[ce.N()-2];
	}
}

void SimSolidDiffusion(Vector & cs, Vector & cs_aux, double dt, double j, double R_solid, double diff_solid, double maxValue)
{
	//VAR(d,uc)[_] = param[D] * h_sq * ( VAR(u,uc)[p] - 2*VAR(u,uc)[_] + VAR(u,uc)[m] ) + pd[_].diff_coef * h * ( VAR(u,uc)[p] - VAR(u,uc)[_] );
	double dx = R_solid/(cs.N() - 2.0); //-2 because last point is just virtual, x should be equal to R in i = N-2;
	cs[0]  = cs[1];
	cs[cs.N()-1] = cs[cs.N()-2] - j/diff_solid*dx;
	
	for (int i = 1; i < cs.N()-1; i++)
		cs_aux[i] = cs[i] + diff_solid*dt/(dx*dx)*(cs[i-1] - 2.0*cs[i] + cs[i+1]) + dt/dx*2.0*diff_solid/(dx*i)*(cs[i] - cs[i-1]);
	for (int i = 1; i < cs.N()-1; i++) {cs[i] = cs_aux[i]; if (cs[i] < 0) cs[i] = 0;}

	if (isnan(cs[cs.N()-2])) {
		throw "NAN in solid diffusion\n";
	}
}


double fmax(double a, double b) { if (a>b) return a; else return b; }

void Solution::simSolidDiffusion(double dt, int repeat)
{
	// time explicit solver:
	if (useImplicitSolver)
	{
		double dx1 = R1s/(N_solid-2.0);
		double dx3 = R3s/(N_solid-2.0);
		// time implicit solver
		if (!simDiffusion_DnMatrix_allocated)
		{
			MsD1.resize(N_solid);
			MsD3.resize(N_solid);
			MsD1.RHS.resize(N_solid, cs1.size());
			MsD3.RHS.resize(N_solid, cs3.size());
			// fill Tridiagonal matrices
			// first row
			const double dtdxdx1=dt/dx1/dx1;
			const double dtdxdx3=dt/dx3/dx3;
		
			MsD1.get(0,0) = 1.0;
			MsD1.get(0,1) = -1.0;
			MsD3.get(0,0) = 1.0;
			MsD3.get(0,1) = -1.0;
			for (int i=1;i<N_solid-1;i++)
			{
				MsD1.get(i,i-1) = -diff_solid1*dtdxdx1*(1.0 - 2.0/((double)i));
				MsD1.get(i,i) = 1.0 + 2.0*diff_solid1*dtdxdx1*(1.0 - 1.0/((double)i));
				MsD1.get(i,i+1) = - diff_solid1*dtdxdx1;
				MsD3.get(i,i-1) = -diff_solid3*dtdxdx3*(1.0 - 2.0/((double)i));
				MsD3.get(i,i) = 1.0 + 2.0*diff_solid3*dtdxdx3*(1.0 - 1.0/((double)i));
				MsD3.get(i,i+1) = - diff_solid3*dtdxdx3;
			}
			// last row
			MsD1.get(N_solid-1,N_solid-2) = -1.0;
			MsD1.get(N_solid-1,N_solid-1) = 1.0;
			MsD3.get(N_solid-1,N_solid-2) = -1.0;
			MsD3.get(N_solid-1,N_solid-1) = 1.0;
			
			MsD1.solve_factorize();
			MsD3.solve_factorize();
			simDiffusion_DnMatrix_allocated = true;
		}

		// fill rhs vectors
		for (unsigned int j = 0; j < cs1.size(); j++)
		{
			MsD1.RHS.get(0,j) = 0;
			for (int i=1;i<N_solid-1;i++) MsD1.RHS.get(i,j) = cs1[j][i];
			MsD1.RHS.get(N_solid-1,j) = - j1[j]/diff_solid1*dx1;
		}
		for (unsigned int j = 0; j < cs3.size(); j++)
		{
			MsD3.RHS.get(0,j) = 0;
			for (int i=1;i<N_solid-1;i++) MsD3.RHS.get(i,j) = cs3[j][i];
			MsD3.RHS.get(N_solid-1,j) = - jsNeg(j3, js3, j)/diff_solid3*dx3;
		}
		
		if (repeat > 1)
		{
			MsD1.solve_apply(repeat);
			MsD3.solve_apply(repeat);
		} else
		{
			MsD1.solve_apply();
			MsD3.solve_apply();
		}

		for (int i=0;i<N_solid;i++)
		{
			for (unsigned int j=0;j<cs1.size();j++) cs1[j][i] = fmax(MsD1.RHS.get(i,j),0);
			for (unsigned int j=0;j<cs3.size();j++) cs3[j][i] = fmax(MsD3.RHS.get(i,j),0);
		}
	} else
	{
		for (unsigned int i = 0; i < cs1.size(); i++) SimSolidDiffusion(cs1[i], cs_aux, dt, j1[i], R1s, diff_solid1, csmax1);
		for (unsigned int i = 0; i < cs3.size(); i++) SimSolidDiffusion(cs3[i], cs_aux, dt, jsNeg(j3, js3, i), R3s, diff_solid3, csmax3);
	}
	copyCStoCSR();
}


void Solution::simSolidDiffusion(double dt)
{
	simSolidDiffusion(dt, 1);
}


