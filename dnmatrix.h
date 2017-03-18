// DnMatrix
// (c) Radek Fučík
// 2013
// Main class for the dense matrix storage format
// using: LAPACK BLAS
// warning -- this is implemented for double precision only

#ifndef __DnMatrix_H
#define __DnMatrix_H

//#include "control.h"
//#include "mesh.h"

//#ifndef __LAPACK__
//#define __LAPACK__
extern "C"
{
	// lapack routine (Instead of including header files)
	void dgesv_(const int *N, const int *m_nrhs, double *A, const int *lda, int *ipiv, double *b, const int *ldb, int *info);
	void dgels_(const char *trans, const int *M, const int *N, const int *m_nrhs, double *A, const int *lda, double *b, const int *ldb, double *work, const int * lwork, int *info); 
	// LU decomoposition of a general matrix
	void dgetrf_(int* M, int *N, double* A, int* lda, int* IPIV, int* INFO);
	// generate inverse of a matrix given its LU decomposition
	void dgetri_(int* N, double* A, int* lda, int* IPIV, double* WORK, int* lwork, int* INFO);

}
//#endif

class DnMatrix
{
protected:
	double null;

public:   
	double *m_matrix;		// dense matrix

int Ncols; 
int Nrows;

double& get(int i, int j) 
{
	if (i<0 || j<0 || i>=Nrows || j>= Ncols) { printf("DnMatrix::get() out of bounds %d %d vs. %d %d\n",i,j,Ncols,Nrows); return null;}
        return m_matrix[j*Nrows + i];
}

void empty() 
{ 
	for (int i=0;i<Ncols*Nrows;i++) m_matrix[i]=0; 
}

// matrix multiplication: THIS * RHSS -> TARGET
// THIS is m_N x m_N 
// RHSS is m_M x m_N
// TARGET is m_M x m_N
int multiply(DnMatrix *RHSS, DnMatrix *TARGET)
{
	if (Ncols!=Nrows) { printf("DnMatrix::multiply()\tnot a square matrix %d %d\n",Nrows, Ncols); return 0; }
	if (TARGET->Nrows != RHSS->Nrows || TARGET->Nrows !=Nrows || TARGET->Ncols != RHSS->Ncols) { printf("DnMatrix::mupltiply()\tmismatch in matrix dimensions THIS %d %d vs RHSS %d %d vs TARGET %d %d \n",Nrows, Ncols, RHSS->Nrows,RHSS->Ncols,TARGET->Nrows,TARGET->Nrows); return 0; }

//	#pragma omp parallel for schedule(static)
	for (int i=0;i<Nrows;i++) 
	for (int j=0;j<RHSS->Ncols;j++) 
	{
		TARGET->get(i,j)=0;
		for (int k=0;k<RHSS->Nrows;k++) TARGET->get(i,j) += this->get(i,k)*RHSS->get(k,j);
	}
	return 1;
}

int print()
{
	printf("DnMatrix printing (dim %d x %d):\n",Nrows,Ncols);
	for (int i=0;i<Nrows;i++)
	{
		for (int j=0;j<Ncols;j++) printf(" %1.1e",get(i,j));
		printf("\n");
	}
	return 1;
}

/*
int print_extra()
{
	printf("DnMatrix printing (dim %d):\n",m_N);
	for (int i=0;i<m_N;i++)
	{
		for (int j=0;j<m_N;j++) printf("\t %1.20e",get(i,j)/get(i,i));
		printf("\n");
	}
	return 1;
}
*/
void inverse()
{
	if (Nrows!=Ncols) { printf("DnMatrix::inverse()\tnot a square matrix %d %d\n",Nrows, Ncols); return; }
	int N = Ncols;
	int *IPIV = new int[N+1];
	int LWORK = N*N;
	double *WORK = new double[LWORK];
	int INFO;

	dgetrf_(&N,&N,m_matrix,&N,IPIV,&INFO);
	dgetri_(&N,m_matrix,&N,IPIV,WORK,&LWORK,&INFO);

	delete IPIV;
	delete WORK;
}

void resize(int rows, int cols)
{
	if (rows==Nrows && cols==Ncols) return;
	if (m_matrix) delete [] m_matrix;
	m_matrix = NULL;
	if (rows>0 && cols>0)
	{
		Nrows=rows;
		Ncols=cols;
		m_matrix = new double[Nrows*Ncols];
	}
}

DnMatrix(int rows=0, int cols=0)
{
	Ncols = cols;
	Nrows = rows;
	m_matrix = NULL;
	resize(Ncols,Nrows);
}

~DnMatrix()
{
	if (m_matrix) delete [] m_matrix;
}
	
};
#endif
