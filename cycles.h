#ifndef __CYCLES_H__
#define __CYCLES_H__

#include "solution.h"

void Log(const char* str, ...);

template <class T> T RemoveMult(const T& val, const T& mult)
{
	int wholePart = val/mult;
	return val - wholePart*mult;
}

inline int FindTInCycle(const double* times, int numTimes, double& t)
{
	double cycleTime = 0;
	for (int i = 0; i < numTimes; ++i) cycleTime += times[i];
	t = RemoveMult(t, cycleTime);
	for (int i = 0; i < numTimes; i++)
	{
		t -= times[i];
		if (t < 0) return i;
	}
	printf("Chyba pri hledani casu.\n");
	return 0;
}

class PavelsCycler: public OnTimeEventHandler
{
	double _Iapp;				 // [A/m^2]

public:
	PavelsCycler():_Iapp(0) {}

	// the functions below return true if the respective experiment phase is over.

	inline double Voltage() {return bSystem.voltage();}

	inline bool CC_Charge(double I_C, double U_max, double & Iapp)
	{
		static bool first_call = true;
		if(first_call) { first_call = false; Log("CC charging: I_C = %lf A, U_max = %lf V.", I_C, U_max); }

		Iapp = I_C / current_collector_area;
		return( first_call = Voltage()>U_max );
	}

	inline bool CCCV_Charge(double I_C, double U_max, double I_min, double tau_relax, double t, double & Iapp)
	{
		static bool first_call = true;
		if(first_call) { first_call = false; Log("CCCV charging: I_C = %lf A, U_max = %lf V, I_min = %lf A, tau_relax = %lf s.", I_C, U_max, I_min, tau_relax); }

		enum CCCV_Phase { CC, CV, RELAX };
		static CCCV_Phase phase = CC;
		static double t_relax_start;

		const double I_step = 0.5;
		const double U = Voltage();

		switch(phase)
		{
			case CC:	Iapp = I_C / current_collector_area;
					if(U > U_max) phase = CV;
					break;
			case CV:	Iapp += (U<U_max) ? I_step : -I_step;
					if(Iapp < I_min) { t_relax_start = t; phase = RELAX; }
					break;
			case RELAX:	Iapp = 0;
					if(t-t_relax_start > tau_relax) { phase = CC; return( first_call = true ); }
		}
		return(false);
	}

	inline bool CC_Discharge(double I_D, double U_min, double & Iapp)
	{
		static bool first_call = true;
		if(first_call) { first_call = false; Log("CC discharging: I_D = %lf A, U_min = %lf V.", I_D, U_min); }

		Iapp = -I_D / current_collector_area;
		return( first_call = Voltage()<U_min );
	}

	inline bool InitCycle(double t, double & Iapp)
	{
		static int cycle_no = 0;
		cycle_no++;
		Log("Cycle %d init.", cycle_no);

		Iapp = 0.0;
		return(true);
	}

	inline bool Cycle(double I_D, double U_min, double I_C, double U_max, double t, double & Iapp)
	{
		enum CyclePhase { INIT, DISCHARGE, CHARGE };
		static CyclePhase phase = INIT;

		switch(phase) {
			case INIT:		if(InitCycle(t, Iapp)) phase = DISCHARGE;
						break;
			case DISCHARGE:		if(CC_Discharge(I_D, U_min, Iapp)) phase = CHARGE;
						break;
			case CHARGE:		if(CC_Charge(I_C, U_max, Iapp)) { phase = INIT; return(true); }
		}
		return(false);
	}

	inline bool LimitedPattern(double t, double & Iapp)
	{
		static bool next_interval = true;
		static double t_interval_start;
		static int i = 0;
		static bool cutoff;

		// pattern specification (for discharging only)
		double I_D[] = { 2.5, 0.0, 10.0, 0.0, 25.0, 0.0, 50.0, 0.0 };
		double tau[] = { 36.*C/2.5*5., 600.0, 36.*C/10.*5., 600.0, 36.*C/25.*5., 600.0, 36.*C/50.*5., 600.0 };
		double U_min = 2.0;
		int pattern_length = sizeof(I_D) / sizeof(double);

		if(next_interval) {
			Log("Limited pattern; interval %d, I_D = %lf A, tau = %lf s, U_min = %lf V.", i+1, I_D[i], tau[i], U_min);
			t_interval_start = t;
			next_interval = false;
			cutoff = false;
		}

		// proceed to the next time interval
		if(t-t_interval_start > tau[i]) {
			next_interval = true;
			if((++i)==pattern_length) { i = 0; return(true); }
		}

		if(Voltage()<U_min) cutoff = true;	// Iapp will be zero for the rest of the current time interval
		Iapp = cutoff ? 0.0 : -I_D[i] / current_collector_area;

		return(false);
	}

	inline bool StabilizeTemp(double t, double & Iapp)
	{
		// TODO: add the function to evaluate cell temperature and perform the test here

		Iapp = 0.0;
		// for now, we terminate this phase immediately
		return(true);
	}

	inline bool InitAssessment(double t, double & Iapp)
	{
		static int assessment_no = 0;
		assessment_no++;
		Log("Assessment %d init.", assessment_no);

		Iapp = 0.0;
		return(true);
	}

	inline bool CellHealthAssessment(double t, double & Iapp)
	{
		enum HealthAssessmentPhase { INIT, DISCHARGE1, DISCHARGE2, CHARGE1, CHARGE2, CHARGE3, STABILIZE_TEMP, LIMITED_PATTERN };
		static HealthAssessmentPhase phase = INIT;

		switch(phase) {
			case INIT:		if(InitAssessment(t, Iapp)) phase = DISCHARGE1;
						break;
			case DISCHARGE1:	if(CC_Discharge(4*C, 2.0, Iapp)) phase = CHARGE1;
						break;
			case CHARGE1:		if(CCCV_Charge(4*C, 3.6, 0.1, 300.0, t, Iapp)) phase = STABILIZE_TEMP;
						break;
			case STABILIZE_TEMP:	if(StabilizeTemp(t,Iapp)) phase = LIMITED_PATTERN;
						break;
			case LIMITED_PATTERN:	if(LimitedPattern(t,Iapp)) phase = CHARGE2;
						break;
			case CHARGE2:		if(CCCV_Charge(4*C, 3.6, 0.1, 300.0, t, Iapp)) phase = DISCHARGE2;
						break;
			case DISCHARGE2:	if(CC_Discharge(1*C, 2.0, Iapp)) phase = CHARGE3;
						break;
			case CHARGE3:		if(CCCV_Charge(4*C, 3.6, 0.1, 300.0, t, Iapp)) { phase = INIT; return(true); }
		}
		return false;
	}


	inline bool InitExperiment(double t, double & Iapp)
	{
		Log("Experiment init.");

		Iapp = 0.0;
		return(true);
	}

	inline void AgingExperiment(double t)
	{
		enum ExperimentPhase { INIT, CELL_HEALTH_ASSESSMENT, CYCLE };
		static ExperimentPhase phase = INIT;

		static int cycle_no = 0;

		switch(phase) {
			case INIT:			if(InitExperiment(t, _Iapp)) phase = CELL_HEALTH_ASSESSMENT;
							break;
			case CELL_HEALTH_ASSESSMENT:	if(CellHealthAssessment(t, _Iapp)) phase = CYCLE;
							break;
			case CYCLE:			if(Cycle(4*C, 2.0, 4*C, 3.6, t, _Iapp))
								if((++cycle_no)==200) { cycle_no=0; phase = CELL_HEALTH_ASSESSMENT; }
		}
	}

	virtual void onPotentialRecalc(double t)
	{
		AgingExperiment(t);
		bSystem.setIapp(_Iapp);

		/*double dt = time_delta;
		double Vlada_damping = Vlada_damping_default;
		int DiffStepsToPotential = DiffStepsToPotential_default;
		if(_Iapp<0. && Voltage()<3.3) dt = 1e-4;
		if(fabs(_Iapp)>100.0) { dt = 1e-4; DiffStepsToPotential = 10; }
		bSystem.setSolverParams(dt, Vlada_damping, DiffStepsToPotential);*/
	}
};

// -------------------------------
class SimpleCycler: public OnTimeEventHandler
{
public:
	virtual void onPotentialRecalc(double t)
	{
		int dir = bSystem.sIapp <= 0 ? -1 : 1;
		if (dir < 0 && bSystem.voltage() < 2.5) {dir*=-1; Log("Completely discharged.");}
		if (dir > 0 && bSystem.voltage() > 3.5) {dir*=-1; Log("Completely charged.");}
		bSystem.setIapp(30*dir*NumOfBatteries);
	}
};

class SubCycle
{
public:
	virtual double iapp(double t, double voltage){return 0;}
	virtual bool finished(double t, double voltage) {return true;}
};

class FileCycler: public SubCycle, public OnTimeEventHandler
{
public:
	VectorX _iappData;
	double _startTime;

	void init(const char* path)
	{
		_iappData.load(path);
		_startTime = 0;
	}
	void restart(double startingTime)
	{
		_startTime = startingTime;
	}
	bool finished(double t, double voltage) {return (t - _startTime) >= _iappData.xEnd * FileCycleLengthMultiplier;}
	bool initialized() const { return _iappData.size() > 0; }
	virtual double iapp(double t, double voltage)
	{
		double cycleTime = _iappData.xEnd*FileCycleLengthMultiplier;
		t = RemoveMult(t - _startTime, cycleTime);
		t /= FileCycleLengthMultiplier;
		return FileCycleCurrentMultiplier * _iappData.getLinearValueX(t);
	}
	virtual void onSecondChanged(double t)
	{
		bSystem.setIapp(iapp(t, bSystem.voltage()));
	}
};

class ConstantCurrentCharging: public SubCycle, public OnTimeEventHandler
{
public:
	double _iapp, _maxVoltage;
	ConstantCurrentCharging(double iapp, double maxVoltage): _iapp(iapp), _maxVoltage(maxVoltage){}
	virtual double iapp(double t, double voltage){return _iapp;}
	virtual bool finished(double t, double voltage) {return voltage >= _maxVoltage;}
	virtual void onSecondChanged(double t)
	{
		bSystem.setIapp(iapp(t, bSystem.voltage()));
	}
};

class ConstantVoltageCharging: public SubCycle, public OnTimeEventHandler
{
public:
	double _iapp, _desiredVoltage;
	ConstantVoltageCharging():_iapp(0),_desiredVoltage(0){}
	ConstantVoltageCharging(double iapp, double desiredVoltage): _iapp(iapp), _desiredVoltage(desiredVoltage){}
	void set(double iapp, double desiredVoltage){ _iapp = iapp; _desiredVoltage = desiredVoltage; }
	virtual double iapp(double t, double voltage)
	{
		double diff = fmax(0.05, fabs(0.02 * _iapp));
		_iapp += (voltage < _desiredVoltage)? diff : -diff;
		return _iapp;
	}
	virtual bool finished(double t, double voltage)
	{
		const double limit = 0.1*NumOfBatteries*C/current_collector_area;
		return fabs(_iapp) < limit;
	}
	virtual void onSecondChanged(double t)
	{
		bSystem.setIapp(iapp(t, bSystem.voltage()));
	}
};

class FileCyclerWithCharging: public OnTimeEventHandler
{
	FileCycler _fc;
	ConstantCurrentCharging _cc;
	ConstantVoltageCharging _cv;
	SubCycle* _act;
	int _cycNum;
	double _lastTime;
public:
	FileCyclerWithCharging(double chargingCurrent, double chargingVoltage):_cc(chargingCurrent, chargingVoltage),_cycNum(0),_lastTime(-1.0){_act = &_fc;}
	void init(const char* path){_fc.init(path);}
	bool initialized() const { return _fc.initialized(); }
	virtual void onStep(double t)
	{
		if (fabs(t - _lastTime) < 0.2) // It is costly to set new Iapp don't call it too often
			return;

		_lastTime = t;
		double voltage = bSystem.voltage();
		if (_act->finished(t, voltage))
		{
			if (_act == &_fc) _act = &_cc;
			else if (_act == &_cc) {_act = &_cv; _cv.set(bSystem.sIapp, _cc._maxVoltage);}
			else
			{
				AddLine(AuxDir "/cycles.txt", (int) t, _cycNum);
				_cycNum++;
				_act = &_fc;
				_fc.restart(t);
			}
		}
		bSystem.setIapp(_act->iapp(t, voltage));
	}
};

inline void SetCyclerActivity(int cycleType = CycleType)
{
	static SimpleCycler sCyc;
	static FileCyclerWithCharging fCyc(ChargingCurrent, ChargingVoltage);
	static PavelsCycler pCyc;

	static OnTimeEventHandler* mainCycler = 0;

	if (!fCyc.initialized())
		fCyc.init(DefaultCycleFile);

	if (mainCycler)
		bSystem.removeOnTimeEH(mainCycler);

	switch (cycleType) {
		case 0: mainCycler = 0; break;
		case 1: mainCycler = &sCyc; break;
		case 2: mainCycler = fCyc.initialized()? &fCyc : 0; break;
		case 3: mainCycler = &pCyc; break;
		default: break;
	}

	if (mainCycler)
	{
		bSystem.addOnTimeEH(mainCycler);
		mainCycler->onPotentialRecalc(0);
		mainCycler->onSecondChanged(0);
		mainCycler->onStep(0);
	}
	else
		bSystem.setIapp(DefaultIapp);
}

#endif// __CYCLES_H__
