#include "solution.h"
#include "realtimediff.h"

struct ConsoleOnSaveEventHandler: OnSaveEventHandler
{
	virtual void onSave(double time, const char * path) {printf("Made save in %lf\n", time);}
	virtual void onLoad(double time, const char * path) {printf("Loaded to time %lf\n", time);}
};

int main(int argc, char **argv)
{
	ConsoleOnSaveEventHandler saveEH;
	sol.parseParams(argc, argv);
	sol.addOnSaveEH(&saveEH);
	int steps = 0;
	RealTimeDiff RTD;
	
	while(sol.tryStep())
	{
		steps++;
		if (steps % 1000 == 0) printf("Simulation time: %lf, voltage: %lf\n", sol.t, sol.voltage());
//		if (sol.t > 10000) break;

/*
		// export iapp
		if (steps % 100 == 0)
		{
			char txt[200];
			sprintf(txt, "res/iapp_vs_voltage_step_%08d.txt",steps);
			FILE*fout = fopen(txt,"wt");
			for (double iapp=-200.0;iapp<=200;iapp+=1.0) fprintf(fout,"%e\t%e\n",iapp,sol.computeVoltage(iapp));
			fclose(fout);
			sol.computeVoltage(Iapp);
		}
*/		
	}
	
	
	printf("\n\rcomputational time: %d secs\n", RTD.diff());
	printf("Simulation ended in %lf\r", sol.t);
}
