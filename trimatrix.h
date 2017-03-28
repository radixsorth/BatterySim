#ifndef __TriMatrix_H
#define __TriMatrix_H

#include "dnmatrix.h"

class TriMatrix
{
protected:
	double null;
	double *DL;	// below diagonal
	double *D;	// main diagonal
	double *DU; 	// above diagonal

	DnMatrix c;	// wikipedia notation = c primes
	DnMatrix d;

public:
	DnMatrix RHS;

int N; 

double& get(int i, int j) 
{
	if (i<0 || j<0 || i>=N || j>= N) { printf("TriMatrix::get() out of bounds %d %d vs. %d\n",i,j,N); return null;}
	if (i==j) return D[i]; else
	if (j==i+1) return DU[i]; else
	if (j==i-1) return DL[j];
	printf("TriMatrix::get() i,j out of bounds %d %d",i,j);
	return null;
}

void print()
{
	printf("TriMatrix::print::D  ");
	for (int i=0;i<N;i++) printf("%1.2e ",get(i,i));
	printf("\n");
	printf("TriMatrix::print::D  ");
	for (int i=0;i<N;i++) printf("%1.2e ",D[i]);
	printf("\n");
	printf("TriMatrix::print::DU ");
	for (int i=0;i<N-1;i++) printf("%1.2e ",get(i,i+1));
	printf("\n");
	printf("TriMatrix::print::DU ");
	for (int i=0;i<N-1;i++) printf("%1.2e ",DU[i]);
	printf("\n");
	printf("TriMatrix::print::DL ");
	for (int i=1;i<N;i++) printf("%1.2e ",get(i,i-1));
	printf("\n");
	printf("TriMatrix::print::DL ");
	for (int i=0;i<N-1;i++) printf("%1.2e ",DL[i]);
	printf("\n");
}

void solve(double *RHS, int NRHS)
{

}

void solve()
{
	if (RHS.Nrows != N) { printf("TriMatrix::solve(): RHS dimensions %d x %d does not match matrix dimension %d\n",RHS.Nrows,RHS.Ncols,N); return; }
	// see https://en.wikipedia.org/wiki/Tridiagonal_matrix_algorithm
	c.resize(N,1);
	d.resize(N,RHS.Ncols);
	// allocate c
	c.get(0,0) = DU[0]/D[0];
	for (int i=1;i<N-1;i++) c.get(i,0)=DU[i]/(D[i] - DL[i-1]*c.get(i-1,0));
	for (int col=0;col<RHS.Ncols;col++)
	{
		d.get(0,col) = RHS.get(0,col)/D[0];
		for (int i=1;i<N;i++) d.get(i,col) = ( RHS.get(i,col) - DL[i-1]*d.get(i-1,col) ) / ( D[i] - DL[i-1]*c.get(i-1,0) );
		// fill solution
		RHS.get(N-1,col) = d.get(N-1,col);
		for (int i=N-2;i>=0;i--) RHS.get(i,col) = d.get(i,col) - c.get(i,0) * RHS.get(i+1,col);
	}
}

void solve_factorize()
{
	if (RHS.Nrows != N) { printf("TriMatrix::solve(): RHS dimensions %d x %d does not match matrix dimension %d\n",RHS.Nrows,RHS.Ncols,N); return; }
	// see https://en.wikipedia.org/wiki/Tridiagonal_matrix_algorithm
	c.resize(N,1);
	d.resize(N,RHS.Ncols);
	c.get(0,0) = DU[0]/D[0];
	for (int i=1;i<N-1;i++) c.get(i,0)=DU[i]/(D[i] - DL[i-1]*c.get(i-1,0));
}

void solve_apply()
{
//	#pragma omp parallel for schedule(static)
	for (int col=0;col<RHS.Ncols;col++)
	{
		d.get(0,col) = RHS.get(0,col)/D[0];
		for (int i=1;i<N;i++) d.get(i,col) = ( RHS.get(i,col) - DL[i-1]*d.get(i-1,col) ) / ( D[i] - DL[i-1]*c.get(i-1,0) );
		// fill solution
		RHS.get(N-1,col) = d.get(N-1,col);
		for (int i=N-2;i>=0;i--) RHS.get(i,col) = d.get(i,col) - c.get(i,0) * RHS.get(i+1,col);
	}
}

void solve_apply(int repeat)
{
#ifdef useOPENMP
	#pragma omp parallel for schedule(static)
#endif
	for (int col=0;col<RHS.Ncols;col++)
	{
		double RHSLAST=RHS.get(N-1,col);
		double RHSFIRST=RHS.get(0,col);
		for (int r=0;r<repeat;r++)
		{
			d.get(0,col) = RHSFIRST/D[0];
			for (int i=1;i<N-1;i++) d.get(i,col) = ( RHS.get(i,col) - DL[i-1]*d.get(i-1,col) ) / ( D[i] - DL[i-1]*c.get(i-1,0) );
			d.get(N-1,col) = ( RHSLAST - DL[N-2]*d.get(N-2,col) ) / ( D[N-1] - DL[N-2]*c.get(N-2,0) );
			// fill solution
			RHS.get(N-1,col) = d.get(N-1,col);
			for (int i=N-2;i>=0;i--) RHS.get(i,col) = d.get(i,col) - c.get(i,0) * RHS.get(i+1,col);
		}
	}
}


void resize(int size)
{
	if (size!=N)
	{
		if (D) delete [] D;
		if (DU) delete [] DU;
		if (DL) delete [] DL;
		N = size;
		D = (N>1) ? new double[N] : NULL;
		DU = (N>1) ? new double[N-1] : NULL;
		DL = (N>1) ? new double[N-1] : NULL;
	}
}

// construct&destruct
TriMatrix(int size=0)// square matrix constructor
{
	N = size;
	D=NULL;
	DU=NULL;
	DL=NULL;
	resize(N);
}

~TriMatrix()
{
	if (D) delete [] D;
	if (DU) delete [] DU;
	if (DL) delete [] DL;
}

};
#endif
