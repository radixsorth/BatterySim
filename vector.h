#ifndef __VECTOR_H__
#define __VECTOR_H__
#include <math.h>
#include <stdio.h>
#include "params.h"

template <class T> T max(T a, T b){return a>=b?a:b;}
template <class T> T min(T a, T b){return a<=b?a:b;}
template <class T> T abs(T x){return x > 0? x : -x;}
template <class T> void clamp(T & x, T min, T max){if (x < min) x = min; if (x > max) x = max;}
template <class T> void swap(T &a, T &b){T c = a; a=b; b=c;}

class Vector
{
protected:
	real *m_data;
	int m_N; //How long is the vector
	int m_reserved; //How much data is currently reserved, m_reserved can be greater than m_N
	
	static void CreateOutputName(char* buff, const char* id)
	{
		const char * output_directory = "res";
		//mkdir(output_directory,0777);
		sprintf(buff, "%s/%s.txt", output_directory, id);
	}

public:

	inline real& get(int i)
	{
		if (i < -(m_N) || i >= m_N)
		{
			printf("Vector::get::error:unexpected index %d\n",i);
			return m_data[0];
		}
		if (i < 0) i = m_N + i;
		return m_data[i];
	}
	inline const real& get(int i) const
	{
		if (i < -(m_N) || i >= m_N)
		{
			printf("Vector::get::error:unexpected index %d\n",i);
			return m_data[0];
		}
		return ((i < 0)? m_data[m_N+i] : m_data[i]);
	}
	inline real& operator[](int i) { return m_data[i]; }
	inline const real& operator[](int i) const { return m_data[i]; }
	inline int N() const { return m_N; }
	inline int size() const {return m_N;}

	void print()
	{
		printf("Vector print\n");
		for (int i=0;i<m_N;i++) printf("%1.2e ", get(i));
		printf("\n");
	}

	void write(const char *id, real xA, real xB) const
	{
		char txt[200];
		CreateOutputName(txt, id);
		FILE*out=fopen(txt,"w");
		if (!out) {printf("Unable to open file %s for writing\n", txt); return;}
		for (int i=0;i<m_N;i++) fprintf(out,"%e\t%e\n",xA + i/((real)m_N-1.0)*(xB-xA),get(i));
		fclose(out);		
	}
	
	void write(int it, real xA, real xB) const
	{
		char str[10];
		sprintf(str, "vec_%06d", it);
		write(str, xA, xB);
	}

	void save(const char *id, real xStart = 0, real xEnd = 1){write(id, xStart, xEnd);}
	static void Save(const char *id, real xStart, real xEnd, const Vector* a, const Vector* b = NULL, const Vector *c = NULL,
			  const Vector* d = NULL, const Vector *e = NULL, const Vector *f = NULL)
	{
		char txt[200];
		CreateOutputName(txt, id);
		FILE*out=fopen(txt,"w");
		if (!out) {printf("Unable to open file %s for writing\n", txt); return;}
		int N = a->size();
		for (int i=0;i<N;i++)
		{
			double x = xStart + i/((real)N-1.0)*(xEnd-xStart);
			if (f) fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\t%.12lf\t%12.lf\t%.12lf\n",x, a->get(i), b->get(i), c->get(i), d->get(i), e->get(i), f->get(i));
			else if (e) fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\t%.12lf\t%12.lf\n",x, a->get(i), b->get(i), c->get(i), d->get(i), e->get(i));
			else if (d) fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\t%.12lf\n",x, a->get(i), b->get(i), c->get(i), d->get(i));
			else if (c)	fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\n",x, a->get(i), b->get(i), c->get(i));
			else if (b) fprintf(out,"%.12lf\t%.12lf\t%.12lf\n",x, a->get(i), b->get(i));
			else fprintf(out,"%.12lf\t%.12lf\n",x, a->get(i));
		}
		fclose(out);
	}

	void copy(const Vector &V)
	{
		if (V.N()!=N()) return;
		for (int i=0;i<m_N;i++) m_data[i] = V[i];
	}

	void copy(Vector *V)
	{
		if (V) copy(*V);
	}
	
	real diff(Vector *V)
	{
		if (V->N()!=N()) return 1e50;
		real norm=0, dx = 1.0/((real)m_N);
		for (int i=0;i<m_N;i++) norm += ( get(i) - V->get(i) )*( get(i) - V->get(i) )*dx;
		return sqrt(norm);
	}
	real min() const {real res =  1e100; for (int i=0;i<m_N;i++) if (m_data[i] < res) res = m_data[i]; return res;}
	real max() const {real res = -1e100; for (int i=0;i<m_N;i++) if (m_data[i] > res) res = m_data[i]; return res;}
	
	void fill(real val = 0){for (int i = 0; i < m_N; i++) m_data[i]  = val;}
	void add (real val)    {for (int i = 0; i < m_N; i++) m_data[i] += val;}
	void shift_data(real value_to_add){ add(value_to_add); }

	void differentiate(const Vector &V, real xL, real xR)
	{
		if (V.N() != N()) return;
		real h = (xR - xL)/((real) m_N - 1.0);
		get(0) = (V.get(1) - V.get(0))/h;
		for (int i = 1; i < m_N-1; i++) 
			get(i) = (V.get(i+1) - V.get(i-1))/(2.0*h);
		get(m_N-1) = (V.get(m_N-1) - V.get(m_N-2))/h;
	}
	
	//Really always changes the vector size
	void resize(int N, real val_to_fill = 0)
	{
		if (m_N != N)
		{
			if (m_data) delete[] m_data;
			m_N = (N > 0)? N : 0;
			m_reserved = 0;
			m_data = m_N > 0? new real[m_N] : NULL;
		}
		fill(val_to_fill);
	}

	//Only resizes if N > m_reserved
	void resize_soft(int N, real val_to_fill = 0)
	{
		if (N > m_reserved) resize(N, val_to_fill);
		else {m_N = N; fill(val_to_fill);}
	}
	
	void zero()
	{
		if (m_data) 
		for (int i=0;i<m_N;i++) m_data[i]=0;
	}
	
	Vector(int N = 0, real val_to_fill = 0)
	{
		m_data = NULL;
		resize(N);
		fill(val_to_fill);
	}

	~Vector()
	{
		if (m_data) delete [] m_data;
	}
};

#endif //__VECTOR_H__
