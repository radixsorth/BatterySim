#include "solution.h"

int main(int argc, char **argv)
{
	sol.saveAfter = 20;
	sol.parseParams(argc, argv);
	int steps = 0;
	while(sol.tryStep())
	{
		steps++;
		if (steps % 10000) printf("Simulation time: %lf, voltage: %lf\r", sol.t, sol.voltage());
	}
	printf("Simulation ended in %lf\r", sol.t);
}
