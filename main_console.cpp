#include "solution.h"
#include "realtimediff.h"
#include "cycles.h"

struct ConsoleOnSaveEventHandler: OnSaveEventHandler
{
	virtual void onSave(double time, const char * path) {printf("Made save in %lf\n", time);}
	virtual void onLoad(double time, const char * path) {printf("Loaded to time %lf\n", time);}
};

int main(int argc, char **argv)
{
	std::vector<double> bStates(BatteryInitialStates, BatteryInitialStates + sizeof(BatteryInitialStates) / sizeof(double) );
	std::vector<double> bAgingMults(BatteryAgingMultipliers, BatteryAgingMultipliers + sizeof(BatteryAgingMultipliers) / sizeof(double) );
	ConsoleOnSaveEventHandler saveEH;
	bSystem.parseParams(argc, argv);
	bSystem.init(NumOfBatteries, bStates, bAgingMults, N, DefaultIapp);
	bSystem.addOnSaveEH(&saveEH);
	SetCyclerActivity();

	int steps = 0;
	RealTimeDiff RTD;

	while(bSystem.step())
	{
		steps++;
		if (steps % 1000 == 0) printf("Simulation time: %lf, voltage: %lf\n", bSystem._t, bSystem.voltage());
//		if (sol.t > 10000) break;

		// export iapp vs voltage curve
		if (steps % 100 == 0)
		{
			char txt[200];
			double iapp;
			sprintf(txt, "res/iapp_vs_voltage_step_%08d.txt", steps);
			FILE *fout = fopen(txt, "wt");
			for(double C = -50.0; C <= 50.0; C += 1.0) {
				iapp = C/current_collector_area*NumOfBatteries;
				fprintf(fout, "%e\t%e\n", C, bSystem.mainBattery().computeVoltage(iapp));
			}
			fclose(fout);
		}
	}


	printf("\n\rcomputational time: %d secs\n", RTD.diff());
	printf("Simulation ended in %lf\r", bSystem._t);
}
