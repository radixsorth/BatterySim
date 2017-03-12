#define SOLUTION_CPP
#include <string>
#include <sstream>
#include <fstream>
#include "solution.h"

Solution sol(N);

real c(real x)
{
	real dx = L/(N-1);
	int i = (x-xA)/dx;
	return max(1e-10, sol.ce.get(i));
}
real csurf1(real x)
{
	real dx = (xB - xA)/(iB-1);
	int i = (x - xA)/dx;
	return min(csmax1, max(1e-10,(sol.cs1[i])[sol.cs1[i].N()-2]));
}
real csurf3(real x)
{
	real dx = (xD - xC)/(N-iC-1);
	int i = (x - xC)/dx;
	return min(csmax3, max(1e-10,(sol.cs3[i])[sol.cs3[i].N()-2]));
}

real kappa(int i)
{
	real cx=max(1e-1, sol.ce[i]), T = sol.te[i];
	//real res = 4.1253e-2 + 5.007e-4 * cx - 4.7212e-7 *cx*cx + 1.5094e-10*cx*cx*cx - 1.6018e-14*cx*cx*cx*cx;
	real aux = -10.5 + 0.668*1e-3*cx + 0.494*1e-6*cx*cx + 0.074*T - 1.78*1e-5*cx*T - 8.86*1e-10*cx*cx*T - 6.96*1e-5*T*T + 2.8*1e-8*cx*T*T;
	real res = 1e-4 * cx * aux*aux; // Comsol - article
	return res;
}

void Solution::loadIAppCycle(const char * filename)
{
	std::ifstream infile(filename);
	if (!infile.is_open()) return;
	_iAppCycleTime.clear();
	_iAppCycleVal.clear();
	for (std::string line; std::getline(infile, line);)
	{
		if (line.empty()) continue;
		if (line.size() > 1 && line[0] == '#') continue;
		std::istringstream iss(line);
		real time, value;
		if (!(iss >> value >> time)) continue;
		_iAppCycleTime.push_back(time);
		_iAppCycleVal.push_back(value);
	}
	_IappRemainingTime = 0;
	_actIaap = -1;
}
