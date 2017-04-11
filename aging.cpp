#include "solution.h"

double Solution::RFilm3(int ii) //Only valid for negative electrode, ii is local index in it
{
	return RSei + PFilm3[ii]/Kp;
}

double Solution::parasiticPotential3(int ii) //Only valid for negative electrode, ii is local index in it
{
	if (!simulate_aging) return 0;
	const double j = j3[ii] + js3[ii];
	double R = RFilm3(ii);
	return j*F*R;
}

double Solution::etaS3(int ii)
{
	double phiDiff = phis3[ii] - phie3[ii];
	double parasitic = parasiticPotential3(ii);
	return phiDiff - URefS - parasitic;
}

void Solution::calcJs3()
{
	if (Iapp > 0) for (int ii = 0; ii < js3.size(); ii++)
	{
		double coeff = -0.5 * F / (R*te[iC + ii]); //0.5 is alphaC
		double etaS3ii = etaS3(ii);
		if (fabs(etaS3ii) > 10)
			etaS3ii = etaS3(ii);
		double expo = exp(coeff*fabs(etaS3ii));
		double res = -ios*sgn(Iapp)*expo;
		js3[ii] = fakeAgingMultiplier*res;
	}
	else js3.fill(0);
	// Calculate integral of j3s (parasitic current density)
	int_js3.integrate(js3, js3.xStart, js3.xEnd);
}

void Solution::simAging(double dt)
{
	for (int ii = 0; ii < PFilm3.size(); ii++)
	{
		PFilm3[ii] += dt * fabs(js3[ii]) * Mp / (rho_p * F);
	}

	const double dx = js3.dx();
	if (Iapp > 0) for (int ii = 0; ii < Qs3.size(); ii++) // Only when charging
	{
		Qs3[ii] -= dt*dx*js3[ii];
	}
	calcJs3();
}
