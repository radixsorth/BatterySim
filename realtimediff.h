#ifndef __RealTimeDiff_H
#define __RealTimeDiff_H

#include <stdio.h>
#include <time.h>

class RealTimeDiff
{
private:
	time_t m_init, m_last;

public:

	void mark()
	{
		time(&m_last);
	}

	void sprint_time(char *output, double seconds)
	{
		int s = ((int)seconds)%60;
		int m = ((int)(seconds/60.0))%60;
		int h = ((int)(seconds/(60.0*60.0)))%24;
		int d = ((int)(seconds/(60.0*60.0*24.0)));
	//		sprintf(output, "%02dd%02dh%02dm%02ds",d,h,m,s);
	//		sprintf(output, "% 2dd% 2dh% 2dm% 2ds",d,h,m,s);
		if (d!=0) 	sprintf(output,"% 2dd% 2dh% 2dm% 2ds",d,h,m,s);
		else if (h!=0) 	sprintf(output,"   % 2dh% 2dm% 2ds",h,m,s);
		else if (m!=0)  sprintf(output,"      % 2dm% 2ds",m,s);
		else sprintf(output,"         % 2ds",s);
	}

	void diff(char *message)
	{ 
		sprint_time(message, diff());
	}

	int diff()
	{ 
		time_t now;
		time(&now);
		int ret = (int)difftime(now, m_last);
		m_last = now; // instead of mark();
		return ret;
	}

	int total()
	{ 
		time_t now;
		time(&now);
		return (int)difftime(now, m_init);
	}

	void total(char *message)
	{ 
		sprint_time(message, total());
	}

	RealTimeDiff()
	{
		time(&m_init);
		m_last = m_init;
	}

	~RealTimeDiff()
	{
	}

};

#endif