#ifndef __TIMEDIFF_H
#define __TIMEDIFF_H

#include <stdio.h>
#include <time.h>

class TimeDiff
{
private:
	clock_t m_clockinit, m_clockmark, m_clocklast;
public:

	int diff()
	{ 
		int ret = (clock()-m_clockmark); 
		mark(); 
		return ret; 
	}
	
	void mark()
	{
		mark(m_clockmark);
	}
	
	void mark(clock_t &m_clock)
	{ 
		m_clock = clock();
	}
	
	double total() 
	{ 
		return  (clock()-m_clockinit)/(double)CLOCKS_PER_SEC; 
	}
	
	double lastdiff() 
	{ 
		return  (clock()-m_clocklast)/(double)CLOCKS_PER_SEC; 
	}
	
	inline void diff(const char *txt)
	{ 
		printf("timediff %1.5f s \t %s\n", diff()/(double)CLOCKS_PER_SEC,txt); 
	}

	clock_t &clock_last() { return m_clocklast; }
	clock_t &clock_init() { return m_clocklast; }
	clock_t &clock_mark() { return m_clockmark; }

	inline void print_time(int timems)
	{
		int ms = timems%1000;
		int s = (timems/1000)%60;
		int m = (timems/(60*1000))%60;
		int h = (timems/(60*60*1000));
		printf("%03d:%02d:%02d:%03d",h,m,s,ms);
	}

	TimeDiff()
	{
		m_clockinit = clock();
		m_clockmark = clock();
		m_clocklast = clock();
	}
	
	~TimeDiff()
	{
	}

};

#endif


