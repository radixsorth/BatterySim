#include "solution.h"
#include <math.h>

inline real soc_p(const Vector & csR1, int i)
{
      return csR1[i]/csmax1;
}

inline real soc_n(const Vector & csR3, int i)
{
      return csR3[-iC+i]/csmax3;
}

inline real getSoC(const Vector & csR1, const Vector & csR3, int i)
{
	  if (IsPositiveEl(i))
		return soc_p(csR1, i);
	  else if (IsNegativeEl(i))
		return soc_n(csR3, i);
      else return 0.0;
}


//---------------------------------------------------------------------------------------------
// tyto fce pocitaji OCP z empirickych vztahu, pouzit radeji \eta od Radka
//---------------------------------------------------------------------------------------------

inline real U_p(real soc)
{
      return 4.04596 + exp(-42.30027*soc + 16.56714) - 0.04880*atan(50.01833*soc - 26.48897) - 
	0.05447*atan(18.99678*soc - 12.32362) - exp(78.24095*soc - 78.68074);
}

inline real U_n(real soc)
{
      return 0.13966 + 0.68920*exp(-49.20361*soc) + 0.41903*exp(-254.40067*soc) - 
	exp(49.97886*soc - 43.37888) - 0.028221*atan(22.52300*soc - 3.65328) - 
	0.01308*atan(28.34801*soc - 13.43960);
}

inline real dU_p(real soc)
{
      return -0.001*(0.19952 - 0.92837*soc + 1.36455*soc*soc - 0.61154*soc*soc*soc) / 
	(1.0 - 5.66148*soc + 11.47636*soc*soc - 9.82431*soc*soc*soc + 3.04876*pow(soc, 4.0));
}

inline real dU_n(real soc)
{
      return 0.001*(0.00527 + 3.29927*soc - 91.79326*soc*soc + 1004.91101*soc*soc*soc - 5812.27813*pow(soc, 4.0) + 
	19329.75490*pow(soc, 5.0) - 37147.89470*pow(soc, 6.0) + 38379.18127*pow(soc, 7.0) - 16515.05308*pow(soc, 8.0)
      ) / (1.0 - 48.09287*soc + 1017.23480*soc*soc - 10481.80419*soc*soc*soc + 59431.30001*pow(soc, 4.0) - 
	195881.64880*pow(soc, 5.0) + 374577.31520*pow(soc, 6.0) - 385821.16070*pow(soc, 7.0) + 165705.85970*pow(soc, 8.0)
      );
}

inline real OCP(const Vector & te, const Vector & csR1, const Vector & csR3, int i)
{
      real U, dU;
	  real soc = getSoC(csR1, csR3, i);
      
	 if (IsPositiveEl(i))
     {
	    U = U_p(soc);
	    dU = dU_p(soc);
	    return U + (te[i] - T_env_temp)*dU;
      }
	  else if (IsNegativeEl(i))
      {
	    U = U_n(soc);
	    dU = dU_n(soc);
	    return U + (te[i] - T_env_temp)*dU;
      }
      else
      {
	    return 0.0;
      }
}

//---------------------------------------------------------------------------------------------

inline real OCP(const Vector & eta1, const Vector & eta3, const Vector & phie, const Vector & phis1, 
		const Vector & phis3, int i)
{
	 if (IsPositiveEl(i))
     {
	    return -eta1[i] + phis1[i] - phie[i];
      }
	  else if (IsNegativeEl(i))
      {
	    return -eta3[i-iC] + phis3[i-iC] - phie[i];
      }
      else
      {
	    return 0.0;
      }
}

//pozn. 2.4.2016 - konzultace s Radkem - nutne pouzivat jednostranne derivace na hranicich, phi neni hladky
inline real differentiate(const Vector & vec, real dx, int i)
{  
      if ( (i == 0) || (i == iB) || (i == iC))
      {
	    return (vec[i+1] - vec[i])/(dx);
      }
      else if ( (i == N) || (i == iB-1) || (i == iC-1) )//(i == N) || (i == iB-1) )//|| (i == iC-1) )
      {
	    return (vec[i] - vec[i-1])/(dx);
      }
      else
      {
	    return (vec[i+1] - vec[i-1])/(2.0*dx);
      }
}

//ve vypoctu open circuit potential pouzit Radkovo \eta z Buttler-Volmer rce misto empirickych vzorcu
real Q_rxn(const Vector & te, const Vector & phie, const Vector & phis1, const Vector & phis3, 
	     const Vector & csR1, const Vector & csR3, const Vector & j1, const Vector & j3, 
	     const Vector & eta1, const Vector & eta3, 
		 int i)
{
	  if (IsPositiveEl(i))
      {
		return F*a1*j1[i]*(phis1[i] - phie[i] - OCP(eta1, eta3, phie, phis1, phis3, i));//OCP(te, csR1, csR3, i));
      }
	  else if (IsNegativeEl(i))
      {
		return F*a3*j3[i-iC]*(phis3[i-iC] - phie[i] - OCP(eta1, eta3, phie, phis1, phis3, i));//OCP(te, csR1, csR3, i));
      }
      else
      {
	    return 0.0;
      }
}

double Q_rev(const Vector & te, const Vector & csR1, const Vector & csR3, const Vector & j1, const Vector & j3, int i)
{
	  real soc = getSoC(csR1, csR3, i);
	  if (IsPositiveEl(i))
      {
	    return F*a1*j1[i]*dU_p(soc);
      }
	  else if (IsNegativeEl(i))
      {
	    return F*a3*j3[i-iC]*dU_n(soc);
      }
      else
      {
	    return 0.0;
      }
}

double Q_ohm(const Vector & te, const Vector & phie, const Vector & phis1, const Vector & phis3, const Vector & ce, 
	     int i, real dx)
{
	real kappa = 0, foo = 0;
	
	real diffCe = differentiate(ce, dx, i);
	real diffPhie = differentiate(phie, dx, i);
	real oneMinusTp0 = (1.0-tp0);
	real cei = ce[i];
	real baz = diffPhie/(F*cei);
	baz *= oneMinusTp0*diffCe;
	baz *= 2*R*te[i];
	real bar = diffPhie*diffPhie;

	if (IsPositiveEl(i))
	{
		kappa = kappa_eff(i, E1);
		foo = sigma1_eff*pow(differentiate(phis1, dx, i), 2.0);
	}
	else if (IsNegativeEl(i))
	{
		kappa = kappa_eff(i, E3);
		foo = sigma3_eff*pow(differentiate(phis3, dx, i-iC), 2.0);
	}
	else
	{
		kappa = kappa_eff(i, E2);
	}
	return foo + kappa*(bar+baz);
}

void setBoundaryTemperature(Vector & te, Vector & te_aux, real dx)
{
	double coef = h_temp*dx;
	te[0] = (lambda_pos_temp*te[1] + coef*T_env_temp) / (lambda_pos_temp + coef);
	te[te.N()-1] = (lambda_neg_temp*te[te.N()-2] + coef*T_env_temp) / (lambda_neg_temp + coef);//*/

	/*//Dirichlet
	te[0] = te_aux[0] = T_env_temp;
	te.get(-1) = te_aux.get(-1) = T_env_temp;*/
}

inline double calculateDiffTemp(const Vector & te, double dx, int i)
{
	return (te[i+1] - 2.0*te[i] + te[i-1])/(dx*dx);
}

void saveTemp(const Vector & te)
{
	double dx =  L / (N-1);
  
	FILE* file;
	file = fopen("aux/temp", "a");
	if (!file) return;
	for (int k = 0; k < N; k++) {
		fprintf(file, "%.12lf    %.12lf\n", k*dx, te[k]);
	}
	fprintf(file, "\n");
	fprintf(file, "\n");
	fclose(file);
}

void save(const Vector & a, const Vector & b, const Vector & c, const Vector & d, const Vector & e)
{
	double dx =  L / (N-1);
  
	FILE* file;
	file = fopen("aux/react", "a");
	if (!file) return;
	for (int k = 0; k < N; k++) {
		fprintf(file, "%.12lf		%.12lf		%.12lf		%.12lf		%.12lf		%.12lf\n", 
			k*dx, a[k], b[k], c[k], d[k], e[k]);
	}
	fprintf(file, "\n");
	fprintf(file, "\n");
	fclose(file);
}

void save2(const Vector & a, const Vector & b, const Vector & c)
{
	double dx =  L / (N-1);
  
	FILE* file;
	file = fopen("aux/diff", "a");
	if (!file) return;
	for (int k = 0; k < N; k++) {
		fprintf(file, "%.12lf		%.12lf		%.12lf		%.12lf\n", 
			k*dx, a[k], b[k], c[k]);
	}
	fprintf(file, "\n");
	fprintf(file, "\n");
	fclose(file);
}

void limit(real & x, const real &l1, const real &l2, const real &l3)
{
	real minL = min(min(l1,l2),l3);
	real maxL = max(max(l1,l2),l3);
	if (x < minL) x = minL;
	if (x > maxL) x = maxL;
}

double diffCoef(int i)
{
	if (IsPositiveEl(i)) return lambda_pos_temp/(rho_pos_temp*Cp_pos_temp);
	else if (IsNegativeEl(i)) return lambda_neg_temp/(rho_neg_temp*Cp_neg_temp);
	else return lambda_sep_temp/(rho_sep_temp*Cp_sep_temp);
}

void Solution::simTempDiffusion(real dt)
{
	const double dxInv = (N-1)/L;
	const double discr = dt*dxInv*dxInv; // dt/dx^2

	te_aux.copy(te);
	for (int iter = 0; iter < 20; iter++)
	{
		for (int i = 1; i < te.N()-1; i++)
		{
			double aip = discr*diffCoef(i);
			double aim = discr*diffCoef(i-1);
			double aii = 1 + aip + aim;
			te[i] = (te_aux[i] + aip*te[i+1] + aim*te[i-1])/aii;
		}
		setBoundaryTemperature(te, te_aux, dx);
	}
}

void Solution::simTemperature(real dt)
{	
	simTempDiffusion(dt);

	te_aux.copy(te);
	double dx = L / (N-1);
	for(int i = 1; i < N-1; i++)
	{
		double coeff = 0;
		if (IsPositiveEl(i)) coeff = rho_pos_temp*Cp_pos_temp;
		else if (IsNegativeEl(i)) coeff = rho_neg_temp*Cp_neg_temp;
		else coeff = rho_sep_temp*Cp_sep_temp;

		//ocp0 = OCP(te, csR1, csR3, i); //stara verze s komplikovanymi vztahy
		double ocp0 = OCP(eta1, eta3, phie, phis1, phis3, i);
		double a1 = Q_rxn(te_aux, phie, phis1, phis3, csR1, csR3, j1, j3, eta1, eta3, i);
		double a2 = Q_rev(te_aux, csR1, csR3, j1, j3, i);
		double a3 = Q_ohm(te_aux, phie, phis1, phis3, ce, i, dx);
		double reaction = a1+a2+a3;

		//zdrojove cleny - testovaci
		ocpv[i] = ocp0;
		q_rxn[i] = a1;
		q_rev[i] = a2;
		q_ohm[i] = a3;
		q_tot[i] = reaction;

		//derivace potencialu - testovaci
		/*if ( i < iB) dphi1[i] = differentiate(phis1, dx, i);
		dphi2[i] = differentiate(phie, dx, i);
		dce[i] = differentiate(ce, dx, i);*/

		te[i] += dt*reaction/coeff;
	}
	setBoundaryTemperature(te, te_aux, dx);
		
	/*int kk = (int) (t/dt);
	if (kk % 10000 == 0) {//100000
	  saveTemp(te);
	  save(ocpv, q_rxn, q_rev, q_ohm, q_tot);
	  save2(dphi1, dphi2, dce);
	}*/
}
