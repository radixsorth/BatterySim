#include "solution.h"

#ifndef USE_NEW_INTEGRAL
int iL(int ei){return ei==E2? iB : (ei==E3 || ei==S3)? iC : 0;}
int iR(int ei){return (ei==E1 || ei==S1)? iB-1 : ei==E2? iC-1 : N-1;}
int IinEi(SimParts ei, int ii)
{
	if (ei==E1 || ei == S1) return ii;
	if (ei==E2) return iB + ii;
	if (ei==E3 || ei == S3) return iC + ii;
	return -1;
}

// returns a F^2 / 2/R/T * (1/sigma + 1/kappa_eff)
// x .... position
// ei ... equation index
double alpha(int i)
{
//RF7.3.	if (IsPositiveEl(i)) return a1*F*F/2.0/R/t_el(i)*(1.0/sigma1_eff + 1.0/kappa_eff(i, E1));
//RF7.3.	if (IsNegativeEl(i)) return a3*F*F/2.0/R/t_el(i)*(1.0/sigma3_eff + 1.0/kappa_eff(i, E3));
	if (IsPositiveEl(i)) return a1*F*(1.0/sigma1_eff + 1.0/kappa_eff(i, E1));	// podle aktualni verze clanku
	if (IsNegativeEl(i)) return a3*F*(1.0/sigma3_eff + 1.0/kappa_eff(i, E3));	// podle aktualni verze clanku
	return 0;
}

// returns Iapp/sigma*F/2/R/T
// x .... position
// ei ... equation index
double beta(int i)
{
//RF7.3.	if (IsPositiveEl(i)) return Iapp/sigma1_eff*F/2.0/R/t_el(i);
	if (IsPositiveEl(i)) return Iapp/sigma1_eff;
	if (IsNegativeEl(i)) {
		int ii = i - iC;
//RF7.3.		double originalPart = -Iapp/kappa_eff(i, E3)*F/2.0/R/t_el(i);
//RF7.3.		double parasiticPart = -alpha(i) * sol.int_js3[ii];
		double originalPart = -Iapp/kappa_eff(i, E3);
		double parasiticPart = -alpha(i) * sol.int_js3[ii];
		return originalPart + parasiticPart;
	}
	return 0;
}

// returns 1-tp0
// ei ... equation index
double gamma(SimParts ei)
{
//RF7.3.	if (ei==1) return 1.0-tp0;
//RF7.3.	if (ei==3) return 1.0-tp0;
//RF8.3.	if (ei==1) return (1.0-tp0)*2.0*R*TVladaHelp/F;		// B in the paper
//RF8.3.	if (ei==3) return (1.0-tp0)*2.0*R*TVladaHelp/F;		// B in the paper
	if (ei==1) return (1.0-tp0)*2.0*R*sol.T/F;		// B in the paper
	if (ei==3) return (1.0-tp0)*2.0*R*sol.T/F;		// B in the paper
	return 0;
}

// returns 2 * K * (c_s,max - c_s,surf) ^ 0.5 * c^0.5 * c_s,surf^0.5
// x .... position
// ei ... equation index
double delta(SimParts ei, int ii)
{
	const double reg = 1e-11;
	int i = IinEi(ei, ii);
	if (ei==1) {
		double csurfx = sol.csR1[ii];
		clamp(csurfx, 1e-10, csmax1);
		return 2.0 * K1 * sqrt(csmax1 - csurfx) * sqrt(csurfx) * sqrt(c_el(i)) + reg;
		// return delta1;
	}
	if (ei==3) {
		double csurfx = sol.csR3[ii];
		clamp(csurfx, 1e-10, csmax3);
		return 2.0 * K3 * sqrt(csmax3 - csurfx) * sqrt(csurfx) * sqrt(c_el(i)) + reg;
		// return delta3;
	}
	return reg;
}

//RF7.3. double upsilon(int i)
double upsilon()
{
//RF7.3.	return  F/2.0/R/t_el(i);
//	return  2.0*R*TVladaHelp/F;
	return  2.0*R*sol.T/F;
}

// returns Iapp/a/F
// x .... position
// ei ... equation index
double epsilon(int ei)
{
	if (ei==1) return Iapp/a1/F;
	if (ei==3) return -sol.int_js3[sol.js3.N() - 1] - Iapp/a3/F;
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

// improved iteration scheme ... using Q as unknown function
int equation_v1(Vector *J, Vector *Q, SimParts ei, bool init_step, double Vlada_damping)
{
	int N=J->N();
	static Vector st_inner_int, st_arg, st_cache_int, st_Q0, st_int_exp1, st_int_exp2;
	st_inner_int.resize_soft(N); st_arg.resize_soft(N); st_cache_int.resize_soft(N);
	st_Q0.resize_soft(N); st_int_exp1.resize_soft(N); st_int_exp2.resize_soft(N);

	// 1. allocate
	Vector *inner_int = &st_inner_int;	// inner_int integral: int alpha
	Vector *arg = &st_arg;				// integrand
	Vector *cache_int = &st_cache_int;	// cache in the main integral
	Vector *Q0 = &st_Q0;				// backup vector for Q
	Vector *int_exp1 = &st_int_exp1;	// outer integral delta(x)exp(Q(x))
	Vector *int_exp2 = &st_int_exp2;	// outer integral delta(x)exp(-Q(x))

	double h = (xR(ei) - xL(ei))/((double)N-1.0);		// integration step
	int it=0;
	double diff=eps+1.0;
	double A;							// int delta * exp ( Q )
	double B;							// int delta * exp (- Q )
	double expz;							// integration constant

	// 2. initial guess:::reuse given Q
//	Q->get(0)=0;
//	for (int i=1;i<N;i++) Q->get(i) = 0;

	// 2.2 Cache
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei, ii), iLe = iL(ei), iiLe = J->size() - 1;
		double gammaPartInt = gamma(ei) * log( c_el(i) / c_el(iLe) );			// gamma must be constant here
		double nuPartIntU = U(i) - U(iLe);
		double nuPartIntFilm = 0;
		//Parasitic resistance modification for anode nu = U + FRj = U + FR(j_int + j_para)
		if (ei==E3) nuPartIntFilm = F * (sol.RFilm3(ii) * (sol.j3[ii] + sol.js3[ii]) -  sol.RFilm3(iiLe) * (sol.j3[iiLe] + sol.js3[iiLe]) );
		cache_int->get(ii) = -(gammaPartInt + nuPartIntU + nuPartIntFilm); // Result of the integral has minus sign
	}

	double m_Vlada_damping = Vlada_damping;

	if (init_step) m_Vlada_damping = 1e-5;
	// 3. iteration
//	Q->fill(0);//  <--------------- nerikali jsme tu, ze to dame z predchozi vrstvy?
	while (it < max_it && diff > eps)
	{
		Q0->copy(Q);
again:
		// 3.1 compute int_exp1 and A = int _ x_L to x_R delta exp ( Q / upsilon)
		for (int ii=0;ii<N;ii++)
		{
			double deltaVal = delta(ei,ii);
//RF7.3.			double qVal = Q->get(ii);
			double qVal = Q->get(ii)  / upsilon();
			if (fabs(deltaVal) < 1e-10)
				arg->get(ii) = 0;
			else if (deltaVal*exp(qVal) > 1e100)
				throw "Numerical nonsense ocurred in arg calculation";
			else
				arg->get(ii) = deltaVal*exp(qVal);
		}
		int_exp1->get(0)=0;
		for (int i=1;i<N;i++) int_exp1->get(i) = int_exp1->get(i-1) +  h/2.0*( arg->get(i-1) + arg->get(i) );
		A=int_exp1->get(N-1);

		// 3.2 compute int_exp2 and B = int _ x_L to x_R delta exp ( -Q / upsilon)
		for (int ii=0;ii<N;ii++)
		{
			arg->get(ii) = delta(ei,ii) * exp(-Q->get(ii) / upsilon() );
		}
		int_exp2->get(0)=0;
		for (int ii=1;ii<N;ii++) int_exp2->get(ii) = int_exp2->get(ii-1) +  h/2.0*( arg->get(ii-1) + arg->get(ii) );
		B=int_exp2->get(N-1);

		if (V>=10) int_exp1->print();
		if (V>=10) int_exp2->print();
		if (V>=10) printf("integrals \tA=%e B=%e\n",A,B);

		// 3.3 compute exp(z) where z = asinh(y) where y = \zeta in the paper .....chaos chaos chaos :-]
		expz = (epsilon(ei) + sqrt(epsilon(ei)*epsilon(ei) + A*B) ) / A;

		// 3.4 compute outer integral
		for (int ii=0;ii<N;ii++)
		{
			int i = IinEi(ei,ii);
			arg->get(ii) = alpha(i) * (expz * int_exp1->get(ii) - 1.0/expz * int_exp2->get(ii))/2.0 - beta(i);
		}
		inner_int->get(0)=0;
		for (int ii=1;ii<N;ii++) inner_int->get(ii) = inner_int->get(ii-1) + h/2.0*( arg->get(ii-1) + arg->get(ii) );

		if (V>=10) inner_int->print();
		// 3.5 compute next iteration
		Q->get(0)=0;
		for (int ii=1;ii<N;ii++)
		{
			Q->get(ii) = (1.0-m_Vlada_damping)*Q0->get(ii) + m_Vlada_damping*( inner_int->get(ii) + cache_int->get(ii) );
			J->get(ii) = (expz * int_exp1->get(ii) - 1.0/expz * int_exp2->get(ii))/2.0;
		}

		// 3.6 compute diff
		diff = Q->diff(Q0);

#ifdef Vlada_damping_adaptivity
		if (isnan(diff) || diff > 1e-5) {
			if (m_Vlada_damping > 1e-8)
			{
//				printf("NAN detected diff %e Vlada_damping %e goto again\n",diff, m_Vlada_damping);
				m_Vlada_damping /= 2.0;
				Q->copy(Q0);
				goto again;
			}
			printf("NAN iteration %05d diff %e \n",it,diff);
			throw "NaN encountered";
		}
#else
		if (isnan(diff)) {
			printf("NAN iteration %05d diff %e \n",it,diff);
			throw "NaN encountered";
		}
#endif


		it++;
		/*if (V>=5)
		 printf("iteration %05d diff %e \n",it,diff);
		if (V>=2)
		if (it % it_print==0)
		 printf("iteration %05d diff %e \n",it,diff);*/
	}
	if (V>=1)
		printf("Complete. Iterations %d Diff:%e\n",it,diff);
	// 4. delete
//	delete Q;
	return 1;
}

// improved iteration scheme ... using Q as unknown function
int equation_v2(Vector *J, Vector *Q, SimParts ei, bool init_step, double Vlada_damping)
{
	int N=J->N();
	static Vector st_inner_int, st_arg, st_arg2, st_cache_int, st_Q0, st_int_exp1, st_int_exp2;
	st_inner_int.resize_soft(N); st_arg.resize_soft(N); st_arg2.resize_soft(N); st_cache_int.resize_soft(N);
	st_Q0.resize_soft(N); st_int_exp1.resize_soft(N); st_int_exp2.resize_soft(N);

	// 1. allocate
	Vector *inner_int = &st_inner_int;	// inner_int integral: int alpha
	Vector *arg = &st_arg;				// integrand
	Vector *arg2 = &st_arg2;				// integrand
//	Vector *Q = new Vector(N);			// function Q = int alpha J - beta (z-xa) - (gamma ln c(z)/c(x_A) + nu(z)-nu(x_A))
	Vector *cache_int = &st_cache_int;	// cache in the main integral
	Vector *Q0 = &st_Q0;				// backup vector for Q
	Vector *int_exp1 = &st_int_exp1;	// outer integral delta(x)exp(Q(x))
	Vector *int_exp2 = &st_int_exp2;	// outer integral delta(x)exp(-Q(x))

	double h = (xR(ei) - xL(ei))/((double)N-1.0);		// integration step
	int it=0;
	double diff=eps+1.0;
	double A;							// int delta * exp ( Q )
	double B;							// int delta * exp (- Q )
	double expz=1.0;							// integration constant

	// 2. initial guess:::reuse given Q
//	Q->get(0)=0;
//	for (int i=1;i<N;i++) Q->get(i) = 0;

	// 2.2 Cache
	// 2.1 cache integral from -beta
	for (int ii=0;ii<N;ii++) arg->get(ii) = - beta(IinEi(ei,ii));
	inner_int->get(0)=0;
	for (int ii=1;ii<N;ii++) inner_int->get(ii) = inner_int->get(ii-1) + h/2.0*( arg->get(ii-1) + arg->get(ii) );
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei, ii), iLe = iL(ei), iiLe = J->size() - 1;
		double gammaPartInt = gamma(ei) * log( c_el(i) / c_el(iLe) );			// gamma must be constant here
//RF7.3.		double nuPartInt = upsilon(i)*U(i) - upsilon(iLe)*U(iLe); //nu = upsilon*U
		double nuPartIntU = U(i) - U(iLe);
		double nuPartIntFilm = 0;
		//Parasitic resistance modification for anode nu = U + FRj = U + FR(j_int + j_para)
		if (ei==E3) nuPartIntFilm = F * (sol.RFilm3(ii) * (sol.j3[ii] + sol.js3[ii]) -  sol.RFilm3(iiLe) * (sol.j3[iiLe] + sol.js3[iiLe]) );
		cache_int->get(ii) =  -(gammaPartInt + nuPartIntU + nuPartIntFilm) + inner_int->get(ii); // Result of the integral has minus sign
	}



	double m_Vlada_damping = Vlada_damping;
	if (init_step)
	{
		m_Vlada_damping = 1e-5;
		Q->fill(0);
	}
	it=0;
	while (it < max_it && diff > eps)
	{
		Q0->copy(Q);
#ifdef Vlada_damping_adaptivity
again:
#endif
		// 3.1 compute int_exp1 and A = int _ x_L to x_R delta exp ( Q / upsilon)
		for (int ii=0;ii<N;ii++)
		{
/*
			double deltaVal = delta(ei,ii);
//RF7.3.			double qVal = Q->get(ii);
			double qVal = Q->get(ii)  / upsilon();
			if (fabs(deltaVal) < 1e-10)
				arg->get(ii) = 0;
			else if (deltaVal*exp(qVal) > 1e100)
				throw "Numerical nonsense ocurred in arg calculation";
			else
				arg->get(ii) = deltaVal*exp(qVal);
*/
			expz = exp(Q->get(ii)  / upsilon());
			arg->get(ii) = delta(ei,ii)*expz;
			arg2->get(ii) = delta(ei,ii)/expz;
		}
		int_exp1->get(0)=0;
		int_exp2->get(0)=0;
		for (int i=1;i<N;i++)
		{
			int_exp1->get(i) = int_exp1->get(i-1) +  h/2.0*( arg->get(i-1) + arg->get(i) );
			int_exp2->get(i) = int_exp2->get(i-1) +  h/2.0*( arg2->get(i-1) + arg2->get(i) );
		}
		A=int_exp1->get(N-1);
		B=int_exp2->get(N-1);

		// 3.3 compute exp(z) where z = asinh(y) where y = \zeta in the paper .....chaos chaos chaos :-]
		expz = (epsilon(ei) + sqrt(epsilon(ei)*epsilon(ei) + A*B) ) / A;

		// 3.4 compute outer integral
		for (int ii=0;ii<N;ii++) arg->get(ii) = alpha(IinEi(ei,ii)) * (expz * int_exp1->get(ii) - 1.0/expz * int_exp2->get(ii))/2.0;// - beta(i);
		inner_int->get(0)=0;
		for (int ii=1;ii<N;ii++) inner_int->get(ii) = inner_int->get(ii-1) + h/2.0*( arg->get(ii-1) + arg->get(ii) );

		// 3.5 compute next iteration
		Q->get(0)=0;
		for (int ii=1;ii<N;ii++) Q->get(ii) = (1.0-m_Vlada_damping)*Q0->get(ii) + m_Vlada_damping*( inner_int->get(ii) + cache_int->get(ii));

		// 3.6 compute diff
		diff = Q->diff(Q0);

#ifdef Vlada_damping_adaptivity
		if (isnan(diff) || diff > 1e-5) {
			if (m_Vlada_damping > 1e-8)
			{
//				printf("NAN detected diff %e Vlada_damping %e goto again\n",diff, m_Vlada_damping);
				m_Vlada_damping /= 2.0;
				Q->copy(Q0);
				goto again;
			}
			printf("NAN iteration %05d diff %e \n",it,diff);
			throw "NaN encountered";
		}
#else
		if (isnan(diff)) {
			printf("NAN iteration %05d diff %e \n",it,diff);
			throw "NaN encountered";
		}
#endif
		it++;
	}
	// export J
	J->get(0)=0;
	for (int ii=1;ii<N;ii++) J->get(ii) = (expz * int_exp1->get(ii) - 1.0/expz * int_exp2->get(ii))/2.0;

	if (V>=1)
		printf("Complete. Iterations %d Diff:%e\n",it,diff);

	return 1;
}


// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3double a()
double aei(int i, SimParts ei)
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
double bei(int i, SimParts ei)
{
	switch (ei)
	{
		case E1: case E2: case E3: return 2.0*R*t_el(i)*(1.0-tp0)/F;
		case S1: case S3:  return 0;
		case None: throw "Error none encountered";
	}
	return 0;
}

// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3double a()
double cei(int i, SimParts ei)
{
	switch (ei)
	{
		case E1: return 0;
		case E2: return -Iapp/kappa_eff(i, E2);
		case E3:  printf("You are using integral.cpp - old version. There is probably a mistake in cei() for case E3: sol.int_js3 correction is missing there. Using of inegral2.cpp is recommended ...\n");
		return -Iapp/kappa_eff(i, E3);

		case S1: return -Iapp/sigma1_eff;
		case S3: return a3*F/sigma3_eff*sol.int_js3[i - iC];
		case None: throw "Error none encountered";
	}
	return 0;
}

// ei: equation identifier: E1 E2 E3 S1 S3
void compute_phi(Vector*phi, Vector*J, SimParts ei)
{
	// 1. allocate
	double XL = xL(ei), XR = xR(ei);
	int N = phi->N();
	double h = (XR - XL)/((double)N-1.0);		// integration step
	double cXL = c_el(iL(ei));
	static Vector st_arg;
	st_arg.resize_soft(N);

	// 2. prepare the integrand
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		st_arg[ii] = aei(i,ei) * J->get(ii)  + cei(i,ei);
	}

	// 3. integrate (assuming phi(XL)=0)
	phi->get(0)=0;
	for (int ii=1;ii<N;ii++)
	{
		phi->get(ii) = phi->get(ii-1) + h/2.0*(st_arg[ii-1] + st_arg[ii]);
	}
	for (int ii=1;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		phi->get(ii) += bei(i, ei) * log ( c_el(i) / cXL );
	}
}


// compute eta1 and eta3 from the Butler-Volmer relationship
// eta = 2RT/F argsinh( j / delta )
int compute_eta1(Vector*eta, Vector*j, SimParts ei)
{
	int N = eta->N();
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		double deltaVal =  delta(ei, ii);
		double jVal = j->get(ii);
		if (deltaVal == 0) deltaVal = 1e-10;
		eta->get(ii) = 2.0*R*t_el(i)/F * asinh ( jVal / deltaVal );
	}
	return 1;
}
int compute_eta3(Vector*eta, Vector*j, SimParts ei)
{
	int N = eta->N();
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		double deltaVal =  delta(ei, ii);
		double jVal = j->get(ii);
		if (deltaVal == 0) deltaVal = 1e-10;
		eta->get(ii) = 2.0*R*t_el(i)/F * asinh ( jVal / deltaVal ) - sol.parasiticPotential3(ii);
	}
	return 1;
}


void Solution::simPotential(bool init_step)
{
	// 2. solve equations for J1 and J3
	equation_v2(&J1,&Q1,E1,init_step,Vlada_damping);
	equation_v2(&J3,&Q3,E3,init_step,Vlada_damping);

	// 3. differentiate J1 and J3
	j1.differentiate(J1, xL(1), xR(1));
	j3.differentiate(J3, xL(3), xR(3));

	// 4. compute phi_s1, phi_s3
	compute_phi(&phis1, &J1, S1);
	compute_phi(&phis3, &J3, S3);

	// 5. compute phi_e1, phi_e3
	compute_phi(&phie1, &J1, E1);
	compute_phi(&phie2, &J2, E2);	// J2 is unused, it's there just for compatibilty reasons of the algorithm
	compute_phi(&phie3, &J3, E3);

        // 6. compute eta1 and eta3 from the Butler-Volmer relationship
	compute_eta1(&eta1, &j1, E1);
	compute_eta3(&eta3, &j3, E3);

	// 5. shift potentials
	phis3.shift_data(- (phis3.get(phis3.N()-1)) );					// phi_s3(xD) = 0;
	phie3.shift_data(- (phie3.get(0)) );						// phi_e3(xC) = 0;
	phie3.shift_data(  (phis3.get(0)) - U(iL(E3)) - eta3.get(0) - parasiticPotential3(0) );	// phi_e3(xC) = phi_s3(xC) - U3(xC) - eta3(xC) - (j3(xC) + js3(xC))*F*RFilm
	phie2.shift_data(- (phie2.get(phie2.N()-1)) );					// phi_e2(xC) = 0;
	phie2.shift_data(  (phie3.get(0)) );						// phi_e2(xC) = phi_e3(xC);
	phie1.shift_data(- (phie1.get(phie1.N()-1)) );					// phi_e1(xB) = 0;
	phie1.shift_data(  (phie2.get(0)) );						// phi_e1(xB) = phi_e2(xB);
	phis1.shift_data(- (phis1.get(phis1.N()-1)) );					// phi_s1(xB) = 0;
	phis1.shift_data(  (phie1.get(phie1.N()-1) + U(iR(E1)) + eta1.get(eta1.N()-1)) );		// phi_s1(xB) = phi_e1(xB) + U1(xB) + eta1(xB) ;

	copyPhie();
	copyJe();
}

#endif
