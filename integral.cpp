#include "solution.h"

real Iapp = 10;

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
		cache_int->get(i) =  - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) );
	}
	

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
// 			Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) ));
			//			Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) - gamma(x,ei) * log( c(x) / c(xL(ei)) ) - upsilon(ei) * ( U(x,ei) - U(xL(ei),ei) ));
			Q->get(i) = (1.0-Vlada_damping)*Q0->get(i) + Vlada_damping*( inner_int->get(i) + cache_int->get(i) );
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


void Solution::simPotencial(real dt)
{
	// 2. solve equations for J1 and J3
	equation(&J1,&Q1,1);
	equation(&J3,&Q3,3);
	
	// 3. differentiate J1 and J3
	j1.differentiate(J1, xL(1), xR(1));
	j3.differentiate(J3, xL(3), xR(3));
}

