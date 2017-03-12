#include <stdio.h>

double pow4(double x){return x*x*x*x;}

int main2()
{
	const double L1 = 8e-5, L2 = 2.5e-5, L3=8.8e-5;
	const double eps1 = pow4(0.385), eps2 = pow4(0.724), eps3 = pow4(0.485);
	
	double slope1 = 5000000, slope2 = 0, slope3 = 0;
	
	slope2 = slope1*eps1/eps2;
	slope3 = slope1*eps1/eps3;
	
	printf("Slopes %e, %e, %e\n", slope1, slope2, slope3);
	double yd1 = slope1*L1, yd2 = slope2*L2, yd3 = slope3*L3;
	printf("Increaments %lf, %lf, %lf\n", yd1, yd2, yd3);
	printf("Complete inc: %lf\n", yd1+yd2+yd3);
	return 0;
}