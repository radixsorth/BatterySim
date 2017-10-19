#ifndef __PARAM_FUNCTIONS_H__
#define __PARAM_FUNCTIONS_H__

#include "solution.h"
#include "params.h"

double Solution::diff_el(int i) const//Diffusivity in electrolyte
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

// returns kappa as function of concentration, i - global cell index
double Solution::kappa(int i) const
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
double Solution::kappa_eff(int i, SimParts ei) const
{
	return tau(ei) * kappa(i);
}

double partLinearFunc(double* xs, double* ys, int n, double x)
{
	if (x <= xs[0])
		return ys[0];

	int i = 0;
	while (i < n && x > xs[i]) i++;

	if (i >= n)
		return ys[n-1];

	double dy = ys[i] - ys[i-1];
	double dx = xs[i] - xs[i-1];
	double l = (x - xs[i - 1]);
	double res = ys[i - 1] + dy*l/dx;
	//printf("%lf %lf\n", x, res);
	return res;
}

double Solution::U(int i, bool debug) const
{
	if (IsPositiveEl(i))
	{
		int ii = i; //Local S1 index is same as the global one
		double theta = csR1[ii]/csmax1;
		if (U1FormulaType == 0)
		{
			double res = (-4.875 + 5.839*theta - 1.507*theta*theta*theta + 0.531 * theta*theta*theta*theta*theta)/(theta - 1.005);  	// Dao
			return res;
		}
		else if (U1FormulaType == 1)
		{
			double xs[] = {0.0, 0.05, 0.25, 0.3, 0.6, 0.9, 1};
			double ys[] = {4.0, 3.45, 3.44, 3.4, 3.4, 3.3, 2.4};

			int n = sizeof(xs)/sizeof(double);
			return partLinearFunc(xs, ys, n, theta);
		}
		else
		{
			double xs[] = {0.0, 0.09, 0.11, 0.32, 0.35, 0.58, 0.80, 0.95, 1.0};
			double ys[] = {5.0, 3.75, 3.45-0.041, 3.45-0.046, 3.41-0.027, 3.41-0.027, 3.40-0.027, 3.40-0.027, 3.35};

			int n = sizeof(xs)/sizeof(double);
			return partLinearFunc(xs, ys, n, theta);
		}
	}
	else if (IsNegativeEl(i))
	{
		int ii = i - iC;  //Must first calculate local S3 index!
		double theta = csR3[ii]/csmax3;
		if (debug) printf("U(%d): theta %e cs %e csmax3 %e\n",i, theta, csR3[ii], csmax3);
		//return 0.15 - 0.10*theta + 0.00778/theta;   // Dao
		return 0.15 - 0.10*theta + 0.00778/(theta+theta3_regularization);   // Dao with RF regularization 2017-10-16
	}
	return 0;
}

#endif //__PARAM_FUNCTIONS_H__
