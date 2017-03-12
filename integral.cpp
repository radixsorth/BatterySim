#include "solution.h"


// returns a F^2 / 2/R/T * (1/sigma + 1/kappa_eff)
// x .... position
// ei ... equation index 
real alpha(real x, int ei)
{
	if (ei==1) return a1*F*F/2.0/R/T*(1.0/sigma1_eff + 1.0/kappa_eff(x,1));
	if (ei==3) return a3*F*F/2.0/R/T*(1.0/sigma3_eff + 1.0/kappa_eff(x,3));
	return 0;
}

// returns Iapp/sigma*F/2/R/T
// x .... position
// ei ... equation index 
real beta(real x, int ei)
{
	if (ei==E1) return Iapp/sigma1_eff*F/2.0/R/T;
	if (ei==E3) return -Iapp/kappa_eff(x,3)*F/2.0/R/T;	// FIXME kappa_eff3(x) dependency is not implemented, kappa_eff3=konst only for now
	return 0;
}

// returns 1-tp0
// x .... position
// ei ... equation index 
real gamma(real x, int ei)
{
//return 0;
	if (ei==1) return 1.0-tp0;
	if (ei==3) return 1.0-tp0;
	return 0;
}

// returns 2 * K * (c_s,max - c_s,surf) ^ 0.5 * c^0.5 * c_s,surf^0.5
// x .... position
// ei ... equation index 
real delta(real x, int ei)
{
	if (ei==1) return 2.0 * K1 * sqrt(csmax1 - csurf1(x)) * sqrt(csurf1(x)) * sqrt(c(x));
	if (ei==3) return 2.0 * K3 * sqrt(csmax3 - csurf3(x)) * sqrt(csurf3(x)) * sqrt(c(x));
	return 0;
}

// returns F/2/R/T
// ei ... equation index 
real upsilon(int ei)
{
	return F/2.0/R/T;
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

// improved integral equation but still hard to converge for high current density
int equation_version_2015_10_05_a(Vector *J, int ei)
{
	int N=J->N();
	// 1. allocate
	Vector *J0 = new Vector(N);				// backup vector
	Vector *inner = new Vector(N);				// inner integral: int alpha J
	Vector *arg = new Vector(N);				// integrand
	Vector *Q = new Vector(N);				// function Q = int alpha J - beta (z-xa) - gamma ln c(z)/c(x_A)
	Vector *out_exp1 = new Vector(N);			// outer integral delta(x)exp(Q(x))
	Vector *out_exp2 = new Vector(N);			// outer integral delta(x)exp(-Q(x))
	real h = (xR(ei) - xL(ei))/((real)N-1.0);		// integration step
	int it=0;
	real diff=eps+1.0;
	real x;
	real A;							// int delta * exp ( Q )
	real B;							// int delta * exp (- Q )
	real expz;

	// 2. initial guess
	J->get(0)=0;
	for (int i=1;i<N;i++) J->get(i) = i/((real)N)*epsilon(ei);
//	for (int i=1;i<N;i++) J->get(i) = epsilon(ei);
//	for (int i=1;i<N;i++) J->get(i) = 0;

	// 3. iteration
	while (it < max_it && diff > eps)
	{
		J0->copy(J);
		
		// 3.1 compute inner integral alpha * J - beta  ... note beta can depend on x
		for (int i=0;i<N;i++) arg->get(i) = alpha(xL(ei) + (i)*h,ei)*J->get(i)  -  beta(xL(ei) + (i)*h,ei);
		inner->get(0)=0;
		for (int i=1;i<N;i++) inner->get(i) = inner->get(i-1) + h/2.0*( arg->get(i-1) + arg->get(i) );

		if (V>=10) inner->print();
		// 3.3 compute functin Q =  int alpha J - beta (z-xa) - gamma ln c(z)/c(x_A)
		Q->get(0)=0;
		for (int i=1;i<N;i++)
		{
			x=xL(ei) + (i)*h;
			Q->get(i) = inner->get(i) - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) );
		}
		
		// 3.4 compute out_exp1
		for (int i=0;i<N;i++) arg->get(i) = delta(xL(ei) + (i)*h,ei)*exp(Q->get(i));
		out_exp1->get(0)=0;
		for (int i=1;i<N;i++) out_exp1->get(i) = out_exp1->get(i-1) +  h/2.0*( arg->get(i-1) + arg->get(i) );
		A=out_exp1->get(N-1);

		// 3.5 compute out_exp2
		for (int i=0;i<N;i++) arg->get(i) = delta(xL(ei) + (i)*h,ei)*exp(-Q->get(i));
		out_exp2->get(0)=0;
		for (int i=1;i<N;i++) out_exp2->get(i) = out_exp2->get(i-1) +  h/2.0*( arg->get(i-1) + arg->get(i) );
		B=out_exp2->get(N-1);

		if (V>=10) out_exp1->print();
		if (V>=10) out_exp2->print();
		if (V>=10) printf("integrals \tA=%e B=%e\n",A,B);
		
		// 3.6 compute exp(z) where z = asinh(y) where y = \zeta in the paper .....chaos chaos chaos
		expz = (epsilon(ei) + sqrt(epsilon(ei)*epsilon(ei) + A*B) ) / A;
		if (V>=10) printf("expz %e epsilon %e A*B %e\n",expz,epsilon(ei),A*B);
		
		// 3.7 compute next iteration
		J->get(0)=0;
		for (int i=1;i<N;i++)
		{
			J->get(i) = (1.0-Vlada_damping)*J->get(i) + Vlada_damping*(expz * out_exp1->get(i) - 1.0/expz * out_exp2->get(i))/2.0;
		}
		
		// 3.8 compute diff
		diff = J->diff(J0);
		
		it++;
		if (isnan(diff)) printf("NAN iteration %05d diff %e \n",it,diff);
		if (V>=2)
		if (it % it_print ==0)
			printf("iteration %05d diff %e \n",it,diff);
	}
	if (V>=1)
	printf("Complete. Iterations %d Diff:%e\n",it,diff);
	// 4. delete
	delete J0;
	delete inner;
	delete out_exp1;
	delete out_exp2;
	delete arg;
	return 1;
}


// improved iteration scheme ... using Q as unknown function
int equation_version_2015_10_05_b(Vector *J, int ei)
{
	int N=J->N();
	// 1. allocate
	Vector *inner_int = new Vector(N);			// inner_int integral: int alpha
	Vector *arg = new Vector(N);				// integrand
	Vector *Q = new Vector(N);				// function Q = int alpha J - beta (z-xa) - gamma ln c(z)/c(x_A) - upsilon (U(z)-U(x_A)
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

	// 2. initial guess
	Q->get(0)=0;
	for (int i=1;i<N;i++) Q->get(i) = 0;

	// 3. iteration
	while (it < max_it && diff > eps)
	{
		Q0->copy(Q);

		// 3.1 compute int_exp1 and A = int _ x_L to x_R delta exp ( Q )
		for (int i=0;i<N;i++)
		{
			x=xL(ei) + (i)*h;
			arg->get(i) = delta(x,ei)*exp(Q->get(i));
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
			x=xL(ei) + (i)*h;
			arg->get(i) = alpha(x,ei) * (expz * int_exp1->get(i) - 1.0/expz * int_exp2->get(i))/2.0 - beta(x,ei);
		}
		inner_int->get(0)=0;
		for (int i=1;i<N;i++) inner_int->get(i) = inner_int->get(i-1) + h/2.0*( arg->get(i-1) + arg->get(i) );

		if (V>=10) inner_int->print();
		// 3.5 compute next iteration
		Q->get(0)=0;
		for (int i=1;i<N;i++)
		{
			x=xL(ei) + (i)*h;
			Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) ));
			J->get(i) = (expz * int_exp1->get(i) - 1.0/expz * int_exp2->get(i))/2.0;
		}
		
		// 3.6 compute diff
		diff = Q->diff(Q0);
		
		it++;
		if (isnan(diff)) printf("NAN iteration %05d diff %e \n",it,diff);
		/*if (V>=5)
		 printf("iteration %05d diff %e \n",it,diff);
		if (V>=2)
		if (it % it_print==0)
		 printf("iteration %05d diff %e \n",it,diff);*/
	}
	//if (V>=1)	printf("Complete. Iterations %d Diff:%e\n",it,diff);
	// 4. delete
	delete Q0;
	delete Q;
	delete inner_int;
	delete int_exp1;
	delete int_exp2;
	delete arg;
	return 1;
}

int equation(Vector *J, int ei)
{
//	return equation_version_2015_10_05_a(J,ei);
	return equation_version_2015_10_05_b(J,ei);
}


void Solution::simPotencial(real dt)
{
	// 2. solve equations for J1 and J3
	equation(&J1,1);
	equation(&J3,3);
	
	// 3. differentiate J1 and J3
	j1.differentiate(J1, xL(1), xR(1));
	j3.differentiate(J3, xL(3), xR(3));
}

