#include "solution.h"

int iL(int ei){return ei==E2? iB : (ei==E3 || ei==S3)? iC : 0;}
int iR(int ei){return (ei==E1 || ei==S1)? iB-1 : ei==E2? iC-1 : N-1;}
int IinEi(SimParts ei, int ii)
{
	if (ei==E1 || ei == S1) return ii;
	if (ei==E2) return iB + ii;
	if (ei==E3 || ei == S3) return iC + ii;
	return -1;
}

double Solution::alpha(int i) const
{
	if (IsPositiveEl(i)) return a1*F*(1.0/sigma1_eff + 1.0/kappa_eff(i, E1));
	if (IsNegativeEl(i)) return a3*F*(1.0/sigma3_eff + 1.0/kappa_eff(i, E3));
	return 0;
}

double Solution::betaA(int i, double iIapp) const
{
	if (IsPositiveEl(i)) return -iIapp/sigma1_eff;
	if (IsNegativeEl(i)) return iIapp/kappa_eff(i, E3);
	return 0;
}

// integral of betaB ... integral from xl to x
double Solution::betaB_int(SimParts ei, int ii) const
{
	int i = IinEi(ei, ii), iLe = iL(ei);
	return -2.0*R*T/F*(1.0-tp0) * log( c_el(i) / c_el(iLe) ) - U(i) + U(iLe);
}

double Solution::gamma() const
{
//	return F/2.0/R/T;
	return F/R/T;
}

double Solution::delta(SimParts ei, int ii) const
{
	const double reg = 1e-8;
	int i = IinEi(ei, ii);
	if (ei==1) {
		double csurfx = csR1[ii];
		double cex = (c_el(i) > reg) ? c_el(i) : reg;
		clamp(csurfx, reg, csmax1-reg); // RF modif
//		return 2.0 * K1 * sqrt(csmax1 - csurfx) * sqrt(csurfx) * sqrt(cex);
		return K1 * sqrt(csmax1 - csurfx) * sqrt(csurfx) * sqrt(cex);		// dvojka odstranena kvuli opustneni sinh a nahrazeni exp - exp
	}
	if (ei==3) {
		double csurfx = csR3[ii];
		double cex = (c_el(i) > reg) ? c_el(i) : reg;
		clamp(csurfx, reg, csmax3-reg); // RF modif
//		return 2.0 * K3 * sqrt(csmax3 - csurfx) * sqrt(csurfx) * sqrt(cex);
		return K3 * sqrt(csmax3 - csurfx) * sqrt(csurfx) * sqrt(cex);		// dvojka odstranena kvuli opustneni sinh a nahrazeni exp - exp
	}
	return reg;
}

double Solution::delta(SimParts ei, int ii, double iapp) const
{
	int i = IinEi(ei, ii);
	const double reg = 0.1;
	double cex = c_el(i);

	if (ei == 1) {
		double csurfx = csR1[ii];
		double coeff = 0;
		if (iapp < 0)
			coeff = sqrt(csmax1 - csurfx) * sqrt(std::max(csurfx, reg*csmax1));
		else
			coeff = sqrt(std::max(csmax1 - csurfx, reg*csmax1)) * sqrt(csurfx);
		return K1 * coeff * sqrt(cex);	// pouzivame exp - exp, takze tu neni krat 2 jako u sinh verze
	}
	if (ei == 3) {
		double csurfx = csR3[ii];
		double coeff = 0;
		if (iapp > 0)
			coeff = sqrt(csmax3 - csurfx) * sqrt(std::max(csurfx, reg*csmax3));
		else
			coeff = sqrt(std::max(csmax3 - csurfx, reg*csmax3)) * sqrt(csurfx);
		return K3 * coeff * sqrt(cex);	// pouzivame exp - exp, takze tu neni krat 2 jako u sinh verze
	}
	return 0;
}

double epsilon(int ei, double iIapp)
{
	if (ei==1) return iIapp/a1/F;
//	if (ei==3) return -int_js3[js3.N() - 1] - Iapp/a3/F; // RF FIX ME TODO CHYBA?? AGING ONLY
	if (ei==3) return - iIapp/a3/F; // RF FIX ME TODO CHYBA?? AGING ONLY
	return 0;
}

// left coordinate
// ei ... equation index
double xL(int ei)
{
	if (ei==E1 || ei==S1) return xA;
	if (ei==E2) return xB;
	if (ei==E3 || ei==S3) return xC;
	return 0;
}

// right coordinate
// ei ... equation index
double xR(int ei)
{
	if (ei==E1 || ei==S1) return xB;
	if (ei==E2) return xC;
	if (ei==E3 || ei==S3) return xD;
	return 0;
}

double solve_for_Lambda_f(double L, double Ia, double Ic, double aa, double ac, double E)
{
	return Ia * pow(L, aa) - Ic * pow(L, -ac) - E;
}
double solve_for_Lambda_df(double L, double Ia, double Ic, double aa, double ac)
{
	return Ia * aa * pow(L, aa-1.0) + Ic * ac * pow(L, -ac-1.0);
}

// solves Ia * Lambda^aa - Ic * Lambda*ac = E
double solve_for_Lambda(double Ia, double Ic, double aa, double ac, double E)
{
	double l=1.0, f0=1e10;
	const double mez=1e-20;
	int it=0;
	f0=solve_for_Lambda_f(l, Ia,Ic,aa,ac,E);
//	printf("solve for Lambda starting: f0=%e Ia=%e Ic=%e aa=%e ac=%e E=%e\n",f0,Ia,Ic,aa,ac,E);
	while (fabs(f0) > mez && it < 100)
	{
		l = l - f0/solve_for_Lambda_df(l, Ia,Ic,aa,ac);
		f0 = solve_for_Lambda_f(l, Ia,Ic,aa,ac,E);
//		printf("it %d l %e f0 %e\n",it, l, f0);
		it++;
	}
	if (fabs(f0)>mez || it >= 100)
	{
		printf("solve_for_Lambda did not converge: f0=%e Ia=%e Ic=%e aa=%e ac=%e E=%e it=%d\n",f0,Ia,Ic,aa,ac,E,it);
	}
	return l;
}

int Solution::equation(Vector &J, Vector &j, Vector &eta, SimParts ei, bool init_step, double Vlada_damping, double iIapp) const
{
	int N=J.N();
	static Vector inner_int, arg1, arg2, cache_int, J0, j0, int_exp1, int_exp2;
	inner_int.resize_soft(N);
	arg1.resize_soft(N);
	arg2.resize_soft(N);
	cache_int.resize_soft(N);
	J0.resize_soft(N);
	j0.resize_soft(N);
	int_exp1.resize_soft(N);
	int_exp2.resize_soft(N);

	double h = (xR(ei) - xL(ei))/((double)N-1.0);		// integration step
	int it=0;
	double diff=eps+1.0;
	double Ia;							// int delta * exp ( Q )
	double Ic;							// int delta * exp (- Q )
	double expz_a, expz_c, Lambda_a=1.0, Lambda_c=1.0, Lambda=1.0; // Lambda_a = Lambda^(alpha_a), Lambda_c=Lambda^(-alpha_c)

	// 2.2 cache integral
	for (int ii=0;ii<N;ii++) arg1[ii]=betaA(IinEi(ei,ii),iIapp);
	inner_int[0]=0;
	for (int ii=1;ii<N;ii++) inner_int[ii] = inner_int[ii-1] + h/2.0*( arg1[ii-1]+arg1[ii] );
	for (int ii=0;ii<N;ii++) cache_int[ii] = betaB_int(ei, ii) + inner_int[ii];

	double m_Vlada_damping = Vlada_damping;
	if (init_step)
	{
		m_Vlada_damping = 1e-5;
		J.fill(0);
		j.fill(0);
	}
	bool restarted=false;
restart:
	it=0;
	while ((it < max_it && diff > eps) || (it==0))
	{
		J0.copy(J);
		j0.copy(j);

#ifdef Vlada_damping_adaptivity
again:
#endif
		// 3.1 compute I(x)
		// I(x) =  int_xL^x alpha(xi) J(xi) dxi	<-- inner_int
		for (int ii=0;ii<N;ii++) arg1[ii]=alpha(IinEi(ei,ii))*J[ii];
		inner_int[0]=0;
		for (int ii=1;ii<N;ii++) inner_int[ii] = inner_int[ii-1]  + h/2.0*(arg1[ii-1]+arg1[ii] );

		// 3.2 compute IA, IB
		// IA(x) = int_xL^x delta(xi) exp(I(xi))	<-- int_exp1
		// IB(x) = int_xL^x delta(xi) exp(I(xi))	<-- int_exp2
		if (V>=20) printf("\nPRINTING IT %d\n",it);
		for (int ii=0;ii<N;ii++)
		{
			int i = IinEi(ei, ii);
			double expzarg = ((inner_int[ii] + cache_int[ii]) - ((ei==E3 && simulate_aging) ? j[ii]*F*RFilm3(ii) - j[0]*F*RFilm3(0) : 0));
			expz_a = exp(  alpha_a*gamma()*expzarg );
			expz_c = exp( -alpha_c*gamma()*expzarg );
			if (V>=20) if (ei==E3) printf("expzarg(%d)=%e parts: %e %e %e : %e %e : j %e\n",ii,expzarg, inner_int[ii], cache_int[ii], - (j[ii]*F*RFilm3(ii) - j[0]*F*RFilm3(0)), -j[ii]*F*RFilm3(ii), j[0]*F*RFilm3(0), j[ii]);
			double deltaI = iappBasedDelta ? delta(ei, ii, iIapp) : delta(ei, ii);
			arg1[ii] = deltaI*expz_a;
			arg2[ii] = (deltaI + ((ei==E3 && simulate_aging && iIapp>0) ? AgingMultiplier * ios * exp( -alpha_c*gamma()*( U(i) - URefS ) )  : 0) )*expz_c; // BE CAREFUL, THIS IS IMPORTANT: eta_s !=eta_3
		}
		if (V>=20) j.print("j");
		if (V>=20) arg1.print("arg1: delta*expz_a");
		if (V>=20) arg2.print("arg2: delta*expz_c");

		int_exp1[0]=0;
		int_exp2[0]=0;
		for (int i=1;i<N;i++)
		{
			int_exp1[i] = int_exp1[i-1] +  h/2.0*( arg1[i-1]+arg1[i] );
			int_exp2[i] = int_exp2[i-1] +  h/2.0*( arg2[i-1]+arg2[i] );
		}
		if (V>=20) int_exp1.print("int_exp1");
		if (V>=20) int_exp2.print("int_exp2");
		Ia=int_exp1[N-1]; // <--- Ia
		Ic=int_exp2[N-1]; // <--- Ic

		// 3.3 compute exp( gamma * lambda )
		if (alpha_a==alpha_c)
		{
			Lambda_a = (epsilon(ei, iIapp) + sqrt(epsilon(ei, iIapp)*epsilon(ei, iIapp) + 4.0*Ia*Ic) ) / 2.0/ Ia;
			Lambda_c = 1.0/Lambda_a;
		} else
		{
			Lambda = solve_for_Lambda(Ia, Ic, alpha_a, alpha_c, epsilon(ei, iIapp));
			Lambda_a = pow(Lambda, alpha_a);
			Lambda_c = pow(Lambda, -alpha_c);
		}


		// 3.4 compute next iteration
		J[0]=0; // boundary condition at xL
		for (int ii=1;ii<N;ii++) J[ii] = (1.0-m_Vlada_damping)*J0[ii] + m_Vlada_damping*( int_exp1[ii]*Lambda_a - int_exp2[ii]*Lambda_c);
		if (V>=20) J.print("J newly computed");
		// export j (based on pre-computed arg, arg2
		for (int ii=0;ii<N;ii++) j[ii] = (1.0-m_Vlada_damping)*j0[ii] + m_Vlada_damping*(arg1[ii] * Lambda_a - arg2[ii] * Lambda_c);
		if (V>=20) j.print("j newly computed");


		// 3.6 compute diff
		diff = J.diff(J0)/m_Vlada_damping;
//		diff = fabs(lambda-lambda0);
//		diff = J.diff(J0) + fabs(lambda-lambda0); // kdyby lambda bylo nula, coz asi nemuze muze???

//int V=2;
		if (V>=2) printf("it %d Lambda_a %e Lambda_c %e Ia %e Ic %e diff %e eps %e\n",it, Lambda_a, Lambda_c, Ia, Ic, diff, eps);

#ifdef Vlada_damping_adaptivity
		if (isnan(diff) || diff > 1e-5) {
			if (m_Vlada_damping > 1e-8)
			{
//				printf("NAN detected diff %e Vlada_damping %e goto again\n",diff, m_Vlada_damping);
				m_Vlada_damping /= 2.0;
				J.copy(J0);
				j.copy(j0);
				goto again;
			}
			printf("NAN iteration %05d diff %e \n",it,diff);
			int_exp1.print("int_exp1");
			int_exp2.print("int_exp2");
			inner_int.print("inner_int");
			cache_int.print("cachce_int");
			throw "NaN encountered";
		}
#else
		if (isnan(diff)) {
			printf("NAN iteration %05d diff %e Ia %e Ib %e\n",it,diff, Ia, Ic);
			int_exp1.print();
			int_exp2.print();
			inner_int.print();
			cache_int.print();
			for (int ii=0;ii<N;ii++)
			{
				int i = IinEi(ei, ii), iLe = iL(ei);
				expz_a = (  alpha_a*gamma()*(inner_int[ii] + cache_int[ii]) - ((ei==E3 && simulate_aging) ? j[ii]*F*RFilm3(ii) : 0) );
				expz_c = ( -alpha_c*gamma()*(inner_int[ii] + cache_int[ii]) - ((ei==E3 && simulate_aging) ? j[ii]*F*RFilm3(ii) : 0) );
//				return -2.0*R*sol.T/F*(1.0-tp0) * log( c_el(i) / c_el(iLe) ) - U(i) + U(iLe);
				printf(" ii %d expz_a_arg %e expz_c_arg %e expz_a %e expz_c %e betaB %e \n",ii, expz_a, expz_c, exp(expz_a), exp(expz_c), betaB_int(ei,ii));
				printf(" betaB_int: %e %e %e\n",-2.0*R*T/F*(1.0-tp0) * log( c_el(i) / c_el(iLe) ), -U(i, true), U(iLe));
//				printf(" U: %e\n",sol.csR3[i-iC]/csmax3);
			}
			if (!restarted)
			{
				J.fill(0);
				j.fill(0);
				restarted=true;
				goto restart;
			}
			throw "NaN encountered";
		}
#endif
		it++;
	}
	// export eta
	double lambda = log( Lambda_a )/gamma()/alpha_a;
	for (int ii=0;ii<N;ii++) eta[ii] = lambda + inner_int[ii] + cache_int[ii];
	if (V>=1)
		printf("Complete. Iterations %d Diff:%e\n",it,diff);

	return 1;
}


// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3double a()
double Solution::aei(int i, SimParts ei) const
{
	switch (ei)
	{
		case E1: return - a1*F/kappa_eff(i,E1);
		case E2: return 0;
		case E3: return - a3*F/kappa_eff(i,E3);

		case S1: return a1*F/sigma1_eff;
		case S3: return a3*F/sigma3_eff;
	default: return 0;
	}
	return 0;
}

// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3double a()
double Solution::bei(int i, SimParts ei) const
{
	switch (ei)
	{
//		case E1: case E2: case E3: return 2.0*R*t_el(i)*(1.0-tp0)/F;
		case E1: case E2: case E3: return 2.0*R*T*(1.0-tp0)/F;
		case S1: case S3:  return 0;
		case None: throw "Error none encountered";
	}
	return 0;
}

// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3double a()
double Solution::cei(int i, SimParts ei, double iIapp) const
{
	switch (ei)
	{
		case E1: return 0;
		case E2: return -iIapp/kappa_eff(i, E2);
		case E3: return -iIapp/kappa_eff(i, E3);

		case S1: return -iIapp/sigma1_eff;
		case S3: return 0;
		case None: throw "Error none encountered";
	}
	return 0;
}

// ei: equation identifier: E1 E2 E3 S1 S3
void Solution::compute_phi(Vector &phi, Vector &J, SimParts ei, double iIapp) const
{
	// 1. allocate
	double XL = xL(ei), XR = xR(ei);
	int N = phi.N();
	double h = (XR - XL)/((double)N-1.0);		// integration step
	double cXL = c_el(iL(ei));
	static Vector st_arg;
	st_arg.resize_soft(N);

	// 2. prepare the integrand
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		st_arg[ii] = aei(i,ei) * J[ii] + cei(i,ei,iIapp);
	}

	// 3. integrate (assuming phi(XL)=0)
	phi[0]=0;
	for (int ii=1;ii<N;ii++) phi[ii] = phi[ii-1] + h/2.0*(st_arg[ii-1] + st_arg[ii]);
	for (int ii=1;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		phi[ii] += bei(i, ei) * log ( c_el(i) / cXL );
	}
}

void Solution::simPotential(DataVector& data, bool init_step, double iIapp) const
{
	// computes j and J and eta
	equation(data.J1, data.j1, data.eta1, E1, init_step, _vlada_damping, iIapp);
	equation(data.J3, data.j3, data.eta3, E3, init_step, _vlada_damping, iIapp);

	// 4. compute phi_s1, phi_s3
	compute_phi(data.phis1, data.J1, S1, iIapp);
	compute_phi(data.phis3, data.J3, S3, iIapp);

	// 5. compute phi_e1, phi_e3
	compute_phi(data.phie1, data.J1, E1, iIapp);
	compute_phi(data.phie2, data.J2, E2, iIapp);
	compute_phi(data.phie3, data.J3, E3, iIapp);

	// 5. shift potentials
	data.phis3.shift_data(- (data.phis3[data.phis3.N()-1]) );					// phi_s3(xD) = 0;
	data.phie3.shift_data(- (data.phie3[0]) );						// phi_e3(xC) = 0;
	//	phie3.shift_data(  (data.phis3[0]) - U(iL(E3)) - data.eta3[0] - parasiticPotential3(0) );	// phi_e3(xC) = phi_s3(xC) - U3(xC) - eta3(xC) - (j3(xC) + js3(xC))*F*RFilm
	data.phie3.shift_data(  (data.phis3[0]) - U(iL(E3)) - data.eta3[0] - data.j3[0]*F*data.RFilm3(0) );	// phi_e3(xC) = phi_s3(xC) - U3(xC) - eta3(xC) - (j3(xC) + js3(xC))*F*RFilm
	data.phie2.shift_data(- (data.phie2[data.phie2.N()-1]) );					// phi_e2(xC) = 0;
	data.phie2.shift_data(  (data.phie3[0]) );						// phi_e2(xC) = phi_e3(xC);
	data.phie1.shift_data(- (data.phie1[data.phie1.N()-1]) );					// phi_e1(xB) = 0;
	data.phie1.shift_data(  (data.phie2[0]) );						// phi_e1(xB) = phi_e2(xB);
	data.phis1.shift_data(- (data.phis1[data.phis1.N()-1]) );					// phi_s1(xB) = 0;
	data.phis1.shift_data(  (data.phie1[data.phie1.N()-1] + U(iR(E1)) + data.eta1[data.eta1.N()-1]) );		// phi_s1(xB) = phi_e1(xB) + U1(xB) + eta1(xB) ;

	data.copyPhie();
	data.copyJe();
}
