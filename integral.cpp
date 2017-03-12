#include "solution.h"

real Iapp = StartingIapp;

// returns a F^2 / 2/R/T * (1/sigma + 1/kappa_eff)
// x .... position
// ei ... equation index 
real alpha(int i)
{
	if (IsPositiveEl(i)) return a1*F*F/2.0/R/sol.te[i]*(1.0/sigma1_eff + 1.0/kappa_eff(i, E1));
	if (IsNegativeEl(i)) return a3*F*F/2.0/R/sol.te[i]*(1.0/sigma3_eff + 1.0/kappa_eff(i, E3));
	return 0;
}

// returns Iapp/sigma*F/2/R/T
// x .... position
// ei ... equation index 
real beta(int i)
{
	if (IsPositiveEl(i)) return Iapp/sigma1_eff*F/2.0/R/sol.te[i];
	if (IsNegativeEl(i)) return -Iapp/kappa_eff(i, E3)*F/2.0/R/sol.te[i];	// FIXME kappa_eff3(x) dependency is not implemented, kappa_eff3=konst only for now
	return 0;
}

// returns 1-tp0
// ei ... equation index 
real gamma(SimParts ei)
{
	if (ei==1) return 1.0-tp0;
	if (ei==3) return 1.0-tp0;
	return 0;
}

// returns 2 * K * (c_s,max - c_s,surf) ^ 0.5 * c^0.5 * c_s,surf^0.5
// x .... position
// ei ... equation index 
real delta(real x, int ei)
{
	if (ei==1) {
		real csurfx = csurf1(x);
		return 2.0 * K1 * sqrt(csmax1 - csurfx) * sqrt(csurfx) * sqrt(c(x));
	}
	if (ei==3) {
		real csurfx = csurf3(x);
		return 2.0 * K3 * sqrt(csmax3 - csurfx) * sqrt(csurfx) * sqrt(c(x));
	}
	return 0;
}

// returns F/2/R/T
// ei ... equation index 
real upsilon(int i)
{
	return F/2.0/R/sol.te[i];
}

// returns Iapp/a/F
// x .... position
// ei ... equation index 
real epsilon(int ei)
{
	if (ei==1) return Iapp/a1/F;
	if (ei==3) return -Iapp/a3/F;
	return 0;
}

// left coordinate
// ei ... equation index 
real xL(int ei)
{
	if (ei==1) return xA;
	if (ei==2) return xB;
	if (ei==3) return xC;
	return 0;
}

// right coordinate
// ei ... equation index 
real xR(int ei)
{
	if (ei==1) return xB;
	if (ei==2) return xC;
	if (ei==3) return xD;
	return 0;
}

int IinEi(int ei, int ii)
{
	if (ei==1) return ii;
	if (ei==2) return iB + ii;
	if (ei==3) return iC + ii;
	return -1;
}


// improved iteration scheme ... using Q as unknown function
int equation(Vector *J, Vector *Q, int ei)
{
	int N=J->N();
	// 1. allocate
	Vector *inner_int = new Vector(N);			// inner_int integral: int alpha
	Vector *arg = new Vector(N);				// integrand
//	Vector *Q = new Vector(N);				// function Q = int alpha J - beta (z-xa) - gamma ln c(z)/c(x_A) - upsilon (U(z)-U(x_A)
	Vector *cache_int = new Vector(N);			// cache in the main integral
	Vector *Q0 = new Vector(N);				// backup vector for Q
	Vector *int_exp1 = new Vector(N);			// outer integral delta(x)exp(Q(x))
	Vector *int_exp2 = new Vector(N);			// outer integral delta(x)exp(-Q(x))
	real h = (xR(ei) - xL(ei))/((real)N-1.0);		// integration step
	int it=0;
	real diff=eps+1.0;
	real x;							// position x
	real A;							// int delta * exp ( Q )
	real B;							// int delta * exp (- Q )
	real expz;						// integration constant

	// 2. initial guess:::reuse given Q
//	Q->get(0)=0;
//	for (int i=1;i<N;i++) Q->get(i) = 0;
	
	// 2.2 Cache
	for (int i=0;i<N;i++)
	{
		x=xL(ei) + (i)*h;
		cache_int->get(i) =  - gamma(ei) * log( c(x) / c(xL(ei)) ) - upsilon(i) * ( U(x,ei) - U(xL(ei),ei) );
	}
	

	// 3. iteration
	Q->fill(0);
	while (it < max_it && diff > eps)
	{
		Q0->copy(Q);
		// 3.1 compute int_exp1 and A = int _ x_L to x_R delta exp ( Q )
		for (int i=0;i<N;i++)
		{
			x=xL(ei) + (i)*h;
			real deltaVal = delta(x,ei);
			real qVal = Q->get(i);
			if (abs(deltaVal) < 1e-10)
				arg->get(i) = 0;
			else
				arg->get(i) = deltaVal*exp(qVal);
		}
		int_exp1->get(0)=0;
		for (int i=1;i<N;i++) int_exp1->get(i) = int_exp1->get(i-1) +  h/2.0*( arg->get(i-1) + arg->get(i) );
		A=int_exp1->get(N-1);

		// 3.2 compute int_exp2 and B = int _ x_L to x_R delta exp ( -Q )
		for (int i=0;i<N;i++)
		{
			x=xL(ei) + (i)*h;
			arg->get(i) = delta(x,ei)*exp(-Q->get(i));
		}
		int_exp2->get(0)=0;
		for (int i=1;i<N;i++) int_exp2->get(i) = int_exp2->get(i-1) +  h/2.0*( arg->get(i-1) + arg->get(i) );
		B=int_exp2->get(N-1);
		
		if (V>=10) int_exp1->print();
		if (V>=10) int_exp2->print();
		if (V>=10) printf("integrals \tA=%e B=%e\n",A,B);
		
		// 3.3 compute exp(z) where z = asinh(y) where y = \zeta in the paper .....chaos chaos chaos :-]
		expz = (epsilon(ei) + sqrt(epsilon(ei)*epsilon(ei) + A*B) ) / A;

		// 3.4 compute outer integral 
		for (int i=0;i<N;i++)
		{
			arg->get(i) = alpha(IinEi(ei,i)) * (expz * int_exp1->get(i) - 1.0/expz * int_exp2->get(i))/2.0 - beta(IinEi(ei, i));
		}
		inner_int->get(0)=0;
		for (int i=1;i<N;i++) inner_int->get(i) = inner_int->get(i-1) + h/2.0*( arg->get(i-1) + arg->get(i) );

		if (V>=10) inner_int->print();
		// 3.5 compute next iteration
		Q->get(0)=0;
		for (int i=1;i<N;i++)
		{
			//real x=xL(ei) + (i)*h;
			//Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) ));
			//			Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) ));
			Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) + cache_int->get(i) );
			J->get(i) = (expz * int_exp1->get(i) - 1.0/expz * int_exp2->get(i))/2.0;
		}
		
		// 3.6 compute diff
		diff = Q->diff(Q0);
		
		it++;
		if (isnan(diff)) {
			diff = Q->diff(Q0);
			printf("NAN iteration %05d diff %e \n",it,diff);
			throw "NaN encountered";
		}
		/*if (V>=5)
		 printf("iteration %05d diff %e \n",it,diff);
		if (V>=2)
		if (it % it_print==0)
		 printf("iteration %05d diff %e \n",it,diff);*/
	}
//	if (V>=1)	
	printf("Complete. Iterations %d Diff:%e\n",it,diff);
	// 4. delete
	delete Q0;
//	delete Q;
	delete inner_int;
	delete int_exp1;
	delete int_exp2;
	delete arg;
	delete cache_int;
	return 1;
}

// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3real a()
real aei(int i, SimParts ei)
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
// ei: equation identifier: E1 E2 E3 S1 S3real a()
real bei(int i, SimParts ei)
{
	switch (ei)
	{
		case E1: case E2: case E3: return 2.0*R*sol.te[i]*(1.0-tp0)/F;
		case S1: case S3:  return 0;
		case None: throw "Error none encountered";
	}
	return 0;
}

// coefficient in the compute_phi function: phi' = a J + b Gamma + c
// ei: equation identifier: E1 E2 E3 S1 S3real a()
real cei(int i, SimParts ei)
{
	switch (ei)
	{
		case E1: return 0;
		case E2: return -Iapp/kappa_eff(i, E2);
		case E3: return -Iapp/kappa_eff(i, E3);

		case S1: return -Iapp/sigma1_eff;
		case S3: return 0;
		case None: throw "Error none encountered";
	}
	return 0;
}

// ei: equation identifier: E1 E2 E3 S1 S3
int compute_phi(Vector*phi, Vector*J, SimParts ei, real XL, real XR)
{
	// 1. allocate
	int N = phi->N();
	real h = (XR - XL)/((real)N-1.0);		// integration step
	Vector *arg = new Vector(N);

	// 2. prepare the integrand
	for (int ii=0;ii<N;ii++)
	{
		int i = IinEi(ei,ii);
		arg->get(ii) = aei(i,ei) * J->get(ii)  + cei(i,ei);
	}

	// 3. integrate (assuming phi(XL)=0)
	phi->get(0)=0;
	for (int i=1;i<N;i++)
	{
		phi->get(i) = phi->get(i-1) + h/2.0*(arg->get(i-1) + arg->get(i));
	}
	for (int i=1;i<N;i++)
	{
		real x= XL+i*h;
		phi->get(i) += bei(IinEi(ei,i), ei) * log ( c(x) / c(XL) );
	}

	// 4. free
	delete arg;

	return 1;
}



// compute eta1 and eta3 from the Buttler-Volmer relationship
// eta = 2RT/F argsinh( j / delta )
int compute_eta(Vector*eta, Vector*j, int ei)
{
	// 1. allocate
	int N = eta->N();
	real h = (xR(ei) - xL(ei))/((real)N-1.0);		// integration step
	real x;
	// 2. evaluate the formula
	for (int ii=0;ii<N;ii++)
	{
		x = xL(ei) + ii*h;
		real deltaVal =  delta(x, ei);
		real jVal = j->get(ii);
		if (deltaVal == 0) deltaVal = 1e-10;
		eta->get(ii) = 2.0*R*sol.te[IinEi(ei,ii)]/F * asinh ( jVal / deltaVal );
	}
	return 1;
}


void Solution::simPotencial(real dt)
{
	// 2. solve equations for J1 and J3
	equation(&J1,&Q1,1);
	equation(&J3,&Q3,3);
	
	// 3. differentiate J1 and J3
	j1.differentiate(J1, xL(1), xR(1));
	j3.differentiate(J3, xL(3), xR(3));


	// 4. compute phi_s1, phi_s3
	compute_phi(&phis1, &J1, S1, xL(1), xR(1));
	compute_phi(&phis3, &J3, S3, xL(3), xR(3));

	// 5. compute phi_e1, phi_e3
	compute_phi(&phie1, &J1, E1, xL(1), xR(1));
	compute_phi(&phie2, &J2, E2, xL(2), xR(2));	// J2 is unused, it's there just for compatibilty reasons of the algorithm
	compute_phi(&phie3, &J3, E3, xL(3), xR(3));

	// 6. compute eta1 and eta3 from the Buttler-Volmer relationship
	compute_eta(&eta1, &j1, 1);
	compute_eta(&eta3, &j3, 3);

	// 5. shift potentials
	phis3.shift_data(- (phis3.get(phis3.N()-1)) );					// phi_s3(xD) = 0;
	phie3.shift_data(- (phie3.get(0)) );						// phi_e3(xC) = 0;
	phie3.shift_data(  (phis3.get(0)) - U(xC,3) - eta3.get(0) );			// phi_e3(xC) = phi_s3(xC) - U3(xC) - eta3(xC)
	phie2.shift_data(- (phie2.get(phie2.N()-1)) );					// phi_e2(xC) = 0;
	phie2.shift_data(  (phie3.get(0)) );						// phi_e2(xC) = phi_e3(xC);
	phie1.shift_data(- (phie1.get(phie1.N()-1)) );					// phi_e1(xB) = 0;
	phie1.shift_data(  (phie2.get(0)) );						// phi_e1(xB) = phi_e2(xB);
	phis1.shift_data(- (phis1.get(phis1.N()-1)) );					// phi_s1(xB) = 0;
	phis1.shift_data(  (phie1.get(phie1.N()-1) + U(xB,1) + eta1.get(eta1.N()-1)) );		// phi_s1(xB) = phi_e1(xB) + U1(xB) + eta1(xB) ;

	copyPhie();
}

