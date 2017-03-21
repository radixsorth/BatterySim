#ifndef __TriMatrix_H
#define __TriMatrix_H

#include "dnmatrix.h"

//#define __USELAPACK__
#ifdef __USELAPACK__
extern "C"
{
//         // lapack routine (Instead of including header files)
//         void dgesv_(const int *N, const int *m_nrhs, double *A, const int *lda, int *ipiv, double *b, const int *ldb, int *info);
//         void dgels_(const char *trans, const int *M, const int *N, const int *m_nrhs, double *A, const int *lda, double *b, const int *ldb, double *work, const int * lwork, int *info);
//         // LU decomoposition of a general matrix
//         void dgetrf_(int* M, int *N, double* A, int* lda, int* IPIV, int* INFO);
//         // generate inverse of a matrix given its LU decomposition
//         void dgetri_(int* N, double* A, int* lda, int* IPIV, double* WORK, int* lwork, int* INFO);
	extern void dgtsv_(const int *Np, const int *NRHSp, double *DL, double *D, double *DU, double *B, const int *LDBp, int *INFOp);
}
#endif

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
#ifdef __USELAPACK__
	int info;
	int NRHS = RHS.Ncols;
	dgtsv_(&N, &NRHS, DL, D, DU, RHS.m_matrix, &N, &info);
	if (info!=0) printf("LAPACK dgtsv_ returned %d\n",info);
#else
	// see https://en.wikipedia.org/wiki/Tridiagonal_matrix_algorithm
	c.resize(N,1);
	d.resize(N,RHS.Ncols);
	// allocate c
	c.get(0,0) = DU[0]/D[0];
	for (int i=1;i<N-1;i++) c.get(i,0)=DU[i]/(D[i] - DL[i-1]*c.get(i-1,0));
//	#pragma omp parallel for schedule(static)
	for (int col=0;col<RHS.Ncols;col++)
	{
		d.get(0,col) = RHS.get(0,col)/D[0];
		for (int i=1;i<N;i++) d.get(i,col) = ( RHS.get(i,col) - DL[i-1]*d.get(i-1,col) ) / ( D[i] - DL[i-1]*c.get(i-1,0) );
		// fill solution
		RHS.get(N-1,col) = d.get(N-1,col);
		for (int i=N-2;i>=0;i--) RHS.get(i,col) = d.get(i,col) - c.get(i,0) * RHS.get(i+1,col);
	}
#endif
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
//	D = new double[N];
//	DU = new double[N-1];
//	DL = new double[N-1];
}

~TriMatrix()
{
	if (D) delete [] D;
	if (DU) delete [] DU;
	if (DL) delete [] DL;
}

};
#endif
