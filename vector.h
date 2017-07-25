#ifndef __VECTOR_H__
#define __VECTOR_H__

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include "params.h"

template <class T> void clamp(T & x, T min, T max){if (x < min) x = min; if (x > max) x = max;}
template <class T> int sgn(T val) { return val > 0? 1 : val < 0? -1 : 1; }
template <class T> T removeMult(const T& val, const T& mult)
{
	int wholePart = val/mult;
	return val - wholePart*mult;
}

inline double RemoveMult(const double& val, const double& mult){ return removeMult(val, mult); }
inline int FindTInCycle(const double* times, int numTimes, double& t)
{
	double cycleTime = 0;
	for (int i = 0; i < numTimes; ++i) cycleTime += times[i];
	t = removeMult(t, cycleTime);
	for (int i = 0; i < numTimes; i++)
	{
		t -= times[i];
		if (t < 0) return i;
	}
	printf("Chyba pri hledani casu.\n");
	return 0;
}

inline bool IsNum(char c){return c >= '0' && c <= '9';}
inline void SkipWhite(const char* &str){while (*str==' ' || *str =='	' || *str==10 || *str==13) str++;}
inline double ParseNumPart(const char* &str, int powMult=1)
{
	double res = 0; int pow=1;
	while (IsNum(*str))
	{
		res *= 10; pow *=powMult;
		res += *str - '0';
		str++;
	}
	return res/pow;
}

inline double ParseRealNumber(const char* &str)
{
	int mult = *str=='-'? -1 : 1;
	if (*str=='-' || *str=='+') str++;
	double res = ParseNumPart(str);
	if (*str=='.'){str++; res += ParseNumPart(str, 10);}
	return res*mult;
}

inline bool TryParseNum(const char * str, int &res)
{
	if (!IsNum(*str) && *str!='+' && *str!='-') return false;
	res = (int)ParseNumPart(str);
	return true;
}

inline bool AddLine(const char * path, double a, double b)
{
	FILE *fp=fopen(path, "a");
	if (fp)
	{
		fprintf(fp,"%e\t%e\n", a, b);
		fclose(fp);
		return true;
	}
	return false;
}

inline bool AddLine(const char * path, double a, double b, double c, double d)
{
	FILE *fp=fopen(path, "a");
	if (fp)
	{
		fprintf(fp, "%lf	%lf	%lf	%lf\n", a, b, c, d);
		fclose(fp);
		return true;
	}
	return false;
}
inline void RewriteFile(const char * path)
{
	FILE *fp=fopen(path, "w");
	if (fp)	fclose(fp);
}

inline int CopyFile(const char *from, const char *to)
{
	FILE *fd_to, *fd_from;
	char buf[4096];
	ssize_t nread;

	fd_from = fopen(from, "r");
	if (fd_from < 0)
		return -1;

	fd_to = fopen(to, "w");
	if (fd_to < 0)
		goto out_error;

	while ((nread = fread(buf, 1, sizeof(buf), fd_from)))
	{
		char *out_ptr = buf;
		ssize_t nwritten;

		do {
			nwritten = fwrite(out_ptr, 1, nread, fd_to);

			if (nwritten >= 0)
			{
				nread -= nwritten;
				out_ptr += nwritten;
			}
			else goto out_error;
		} while (nread > 0);
	}

	if (nread == 0)
	{
		if (fclose(fd_to) < 0)
		{
			fd_to = 0;
			goto out_error;
		}
		fclose(fd_from);

		return 0;
	}

  out_error:

	if (fd_from) fclose(fd_from);
	if (fd_to) fclose(fd_to);

	return -1;
}


class Vector
{
protected:
	double *m_data;
	int m_N; //How long is the vector
	int m_reserved; //How much data is currently reserved, m_reserved can be greater than m_N

public:

	static double& IndexOutOfRangeError(int i)
	{
		static double dummy = 0;
		printf("Vector::get::error:unexpected index %d\n",i); fflush(stdout);
		return dummy;
	}

	bool inRange(int i) const
	{
		if (i < 0) return false;
		if (i - m_N >= 0) return false;
		return true;
	}

	double& get(int i) //get function can take negative indeces (-1 last element, -2 second from end, ...)
	{
		if (i < 0) i = m_N + i;
		return (*this)[i];
	}
	const double& get(int i) const //get function can take negative indeces (-1 last element, -2 second from end, ...)
	{
		if (i < 0) i = m_N + i;
		return (*this)[i];
	}
	double& operator[](int i) {
		if (!inRange(i)) return IndexOutOfRangeError(i);
		return m_data[i];
	}
	const double& operator[](int i) const {
		if (!inRange(i)) return IndexOutOfRangeError(i);
		return m_data[i];
	}
	inline int N() const { return m_N; }
	inline int size() const {return m_N;}

	void print()
	{
		printf("Vector print\n");
		for (int i=0;i<m_N;i++) printf("%1.2e ", get(i));
		printf("\n");
	}

	void print(const char*txt)
	{
		printf("Vector print: %s\n", txt);
		for (int i=0;i<m_N;i++) printf("%1.2e ", get(i));
		printf("\n");
	}

	void save(const char *path, double xStart, double xEnd){
		FILE*out=fopen(path,"w");
		if (!out) {printf("Unable to open file %s for writing\n", path); return;}
		for (int i=0;i<m_N;i++)
		{
			double val = get(i);
			double x = m_N > 1? xStart + i/((double)m_N-1.0)*(xEnd-xStart) : xStart;
			fprintf(out,"%e\t%e\n", x, val);
		}
		fclose(out);
	}
	static void Save(const char *id, double xStart, double xEnd, const Vector* a, const Vector* b = NULL, const Vector *c = NULL,
			  const Vector* d = NULL, const Vector *e = NULL, const Vector *f = NULL)
	{
		FILE*out=fopen(id,"w");
		if (!out) {printf("Unable to open file %s for writing\n", id); return;}
		int N = a->size();
		for (int i=0;i<N;i++)
		{
			double x = xStart + i/((double)N-1.0)*(xEnd-xStart);
			if (f) fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\t%.12lf\t%12.lf\t%.12lf\n",x, a->get(i), b->get(i), c->get(i), d->get(i), e->get(i), f->get(i));
			else if (e) fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\t%.12lf\t%12.lf\n",x, a->get(i), b->get(i), c->get(i), d->get(i), e->get(i));
			else if (d) fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\t%.12lf\n",x, a->get(i), b->get(i), c->get(i), d->get(i));
			else if (c)	fprintf(out,"%.12lf\t%.12lf\t%.12lf\t%.12lf\n",x, a->get(i), b->get(i), c->get(i));
			else if (b) fprintf(out,"%.12lf\t%.12lf\t%.12lf\n",x, a->get(i), b->get(i));
			else fprintf(out,"%.12lf\t%.12lf\n",x, a->get(i));
		}
		fclose(out);
	}

	void load(const double * arr, int N)
	{
		resize(N);
		for (int i = 0; i < N; i++) m_data[i] = arr[i];
	}

	bool loadStr(const char * str)
	{
		resize(0);
		SkipWhite(str);
		if (*str!='[') return false;
		str++;
		while (true)
		{
			SkipWhite(str);
			if (*str==']') return true;

			if (!IsNum(*str) && *str!='-') break;
			push(ParseRealNumber(str));
			SkipWhite(str);
			if (*str != ']' && *str != ',') break;
			if (*str == ',') str++;
		}
		resize(0);
		return false;
	}

	bool load(const char *path, double* firstX, double* lastX)
	{
		FILE*out=fopen(path,"r");
		if (!out) {printf("Unable to open file %s for reading.\n", path); fflush(stdout); return false;}
		double firstXVal = 0, lastXVal = 0, ignore;
		int N = 0;
		if (fscanf (out,"%le\t%le\n", &firstXVal, &ignore)) N++;
		lastXVal = firstXVal;
		while (fscanf (out,"%le\t%le\n", &lastXVal, &ignore) == 2) N++;
		resize(N);
		rewind(out);
		for (int i=0;i<m_N;i++) if (fscanf (out,"%le\t%le\n", &ignore, &m_data[i]) !=2) throw "Error in vector data";
		fclose(out);
		if (firstX) *firstX = firstXVal;
		if (lastX) *lastX = lastXVal;
		if (m_N == 0){printf("Loaded empty file %s\n", path); fflush(stdout); }
		return true;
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

	void clone(const Vector &V)
	{
		resize(V.N());
		copy(V);
	}
	
	double diff(Vector *V)
	{
		if (V->N()!=N()) return 1e50;
		double norm=0, dx = 1.0/((double)m_N);
		for (int i=0;i<m_N;i++) norm += ( get(i) - V->get(i) )*( get(i) - V->get(i) )*dx;
		return sqrt(norm);
	}

	double diff(Vector &V)
	{
		return diff(&V);
	}

	double vec_min() const {double res =  1e100; for (int i=0;i<m_N;i++) if (m_data[i] < res) res = m_data[i]; return res;}
	double vec_max() const {double res = -1e100; for (int i=0;i<m_N;i++) if (m_data[i] > res) res = m_data[i]; return res;}
	double vec_sum() const {double res = 0; for (int i=0;i<m_N;i++) res += m_data[i]; return res;}
	double vec_avg() const {return vec_sum()/N();}
	void vec_clamp(double min, double max) {for (int i = 0; i < m_N; i++) clamp(m_data[i], min, max);}
	
	void fill(double val = 0){for (int i = 0; i < m_N; i++) m_data[i]  = val;}
	void zero()	{fill(0);}
	void add (double val)    {for (int i = 0; i < m_N; i++) m_data[i] += val;}
	void shift_data(double value_to_add){ add(value_to_add); }

	void differentiate(const Vector &V, double xL, double xR)
	{
		if (V.N() != N()) return;
		double h = (xR - xL)/((double) m_N - 1.0);
		get(0) = (V.get(1) - V.get(0))/h;
		for (int i = 1; i < m_N-1; i++) 
			get(i) = (V.get(i+1) - V.get(i-1))/(2.0*h);
		get(m_N-1) = (V.get(m_N-1) - V.get(m_N-2))/h;
	}

	void integrate(const Vector &V, double xL, double xR)
	{
		if (V.N() != N()) return;
		double h = (xR - xL)/((double) m_N - 1.0);
		get(0) = 0;
		for (int i = 1; i < m_N; i++)
			get(i) = get(i-1) + 0.5*h*(V.get(i-1) + V.get(i));
	}
	
	//Really always changes the vector size
	void resize(int N, double val_to_fill = 0)
	{
		if (m_N != N)
		{
			if (m_data) delete[] m_data;
			m_N = (N > 0)? N : 0;
			m_reserved = 0;
			m_data = m_N > 0? new double[m_N] : NULL;
		}
		fill(val_to_fill);
	}

	//Only resizes if N > m_reserved
	void resize_soft(int N, double val_to_fill = 0)
	{
		if (N > m_reserved) resize(N, val_to_fill);
		else {m_N = N; fill(val_to_fill);}
	}

	void push(double val)
	{
		if (m_N+1 > m_reserved)
		{
			m_reserved = std::max(10, 2*m_N);
			double* new_data = new double[m_reserved];
			for (int i = 0; i < m_N; i++) new_data[i] = m_data[i];
			for (int i = m_N; i < m_reserved; i++) new_data[i] = 0;
			if (m_data) delete[] m_data;
			m_data = new_data;
		}
		m_data[m_N] = val;
		m_N++;
	}
	
	void clear()
	{
		resize(0);
	}

	Vector(int N = 0, double val_to_fill = 0)
	{
		m_data = NULL;
		m_N = m_reserved = 0;
		resize(N);
		fill(val_to_fill);
	}
	double getLinearValue(double x) //x should be normalized to <0 to 1>
	{
		if (x < 0.0 || x > 1.0) return 0;
		double dx = 1.0/(size() - 1);
		int pos = (int)(x/dx);
		if (pos == size()-1) return (*this)[pos];
		x -= pos*dx; //x is now from found index
		x /= dx; //x is now normalize to dx
		return x*(*this)[pos] + (1-x)*(*this)[pos+1]; //Return linear combination of the two nearest
	}

	~Vector()
	{
		if (m_data) delete [] m_data;
	}
};

struct VectorX: public Vector
{
	double xStart, xEnd;
	VectorX(){xStart = 0; xEnd = 1;}
	void setXRange(double firstX, double lastX){xStart = firstX; xEnd = lastX;}
	void save(const char *path)
	{
		Vector::save(path, xStart, xEnd);
	}
	bool load(const char *path)
	{
		return Vector::load(path, &xStart, &xEnd);
	}
	void setSizeAndX(int size, double firstX, double lastX){setXRange(firstX, lastX); resize(size);}
	double getLinearValueX(double x) //x should be between xStart and xEnd
	{
		return getLinearValue( (x-xStart)/(xEnd-xStart) );
	}
	double dx() const {return size()>1? (xEnd-xStart)/(size()-1) : 1;}
	double dxInv() const {return size()>1? (size()-1)/(xEnd-xStart) : 1;}
	double x(int i) const {return xStart + i*dx(); }
	double vec_integrate()
	{
		return vec_avg()*(xEnd - xStart);
	}
};

#endif //__VECTOR_H__
