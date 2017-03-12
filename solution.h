#include <vector>
#include "params.h"
#include "vector.h"

template <class T> void Remove(std::vector<T> & vec, T elemToRemove)
{
	for (int i = (int)vec.size() - 1; i >= 0; i--)
		if (vec[i] == elemToRemove)
			vec.erase(vec.begin() + i);
}

#if _WIN32 || _WIN64
#define MK_DIR_CMD "mkdir "
#define SLASH "\\"
#else
#define MK_DIR_CMD "mkdir -p "
#define SLASH "/"
#endif

struct DataVector
{
	VectorX te, ce, J1, J2, J3, Je, Q1, Q3, j1, j3, phis1, phis3, phie1, phie2, phie3, phie, eta1, eta3, csR1, csR3,
		PFilm3, js3, Qs3; //Aging values filmThickness, side reaction current, total loss of capacity
	std::vector<VectorX> cs1, cs3;
	double t, _IappRemainingTime;
	int _actIaap;
	bool _useIappCycle;

	void dataSaveLoad(const char * dirPath, bool save);
	void clone(DataVector & src)
	{
		t = src.t;
		_IappRemainingTime = src._IappRemainingTime;
		_actIaap = src._actIaap;
		_useIappCycle = src._useIappCycle;
		te.clone(src.te); ce.clone(src.ce); phie.clone(src.phie); Je.clone(src.Je);
		J1.clone(src.J1); J2.clone(src.J2); J3.clone(src.J3);
		phie1.clone(src.phie1); phie2.clone(src.phie2); phie3.clone(src.phie3);
		phis1.clone(src.phis1); phis3.clone(src.phis3);
		Q1.clone(src.Q1); Q3.clone(src.Q3);
		j1.clone(src.j1); j3.clone(src.j3);
		eta1.clone(src.eta1); eta3.clone(src.eta3);
		csR1.clone(src.csR1); csR3.clone(src.csR3);
		PFilm3.clone(src.PFilm3); js3.clone(src.js3); Qs3.clone(src.Qs3);

		if (cs1.size() != src.cs1.size()) cs1.resize(src.cs1.size());
		if (cs3.size() != src.cs3.size()) cs3.resize(src.cs3.size());
		for (unsigned int i = 0; i < cs1.size(); i++) cs1[i].clone(src.cs1[i]);
		for (unsigned int i = 0; i < cs3.size(); i++) cs3[i].clone(src.cs3[i]);
	}
};

struct OnSaveEventHandler
{
	virtual void onSave(double time, const char * path) = 0;
	virtual void onLoad(double time, const char * path) = 0;
	virtual ~OnSaveEventHandler(){}
};

struct Solution : DataVector
{
	//Temperature
	Vector ocpv, q_rxn, q_rev, q_ohm, q_tot;
	Vector dphi1, dphi2, dce;

	VectorX te_aux, ce_aux, cs_aux;
	real dx;
	int N;

	Vector _iAppCycleVal;
	Vector _iAppCycleTime;

	int lastSave;
	int saveAfter;
	int nextSave() { return lastSave + saveAfter; }

	DataVector backUp[3];
	int actBackUP;

	std::vector<OnSaveEventHandler *> _onSaveEH;
	void addOnSaveEH(OnSaveEventHandler * eh) { _onSaveEH.push_back(eh); }
	void removeOnSaveEH(OnSaveEventHandler * eh) { Remove(_onSaveEH, eh); }

	Solution(int numElems)
	{
		lastSave = 0; saveAfter = DefaultSaveAfter; actBackUP = 0;

		_iAppCycleVal.load(IappCycVal, sizeof(IappCycVal) / sizeof(real));
		_iAppCycleTime.load(IappCycTime, sizeof(IappCycTime) / sizeof(real));

		N = numElems;
		t = 0; dx = L / (numElems - 1.0); //domain step
		int Np = iB, Ns = iC - iB, Nn = N - iC;

		te.setSizeAndX(N, xA, xD); ce.setSizeAndX(N, xA, xD); phie.setSizeAndX(N, xA, xD);
		te_aux.setSizeAndX(N, xA, xD); ce_aux.setSizeAndX(N, xA, xD); Je.setSizeAndX(N, xA, xD);

		J1.setSizeAndX(Np, xA, xB); Q1.setSizeAndX(Np, xA, xB); phie1.setSizeAndX(Np, xA, xB); j1.setSizeAndX(Np, xA, xB);
		phis1.setSizeAndX(Np, xA, xB); eta1.setSizeAndX(Np, xA, xB); csR1.setSizeAndX(Np, xA, xB);

		J2.setSizeAndX(Ns, xB, xC); phie2.setSizeAndX(Ns, xB, xC);

		J3.setSizeAndX(Nn, xC, xD); Q3.setSizeAndX(Nn, xC, xD); phie3.setSizeAndX(Nn, xC, xD); j3.setSizeAndX(Nn, xC, xD);
		phis3.setSizeAndX(Nn, xC, xD); eta3.setSizeAndX(Nn, xC, xD); csR3.setSizeAndX(Nn, xC, xD);
		PFilm3.setSizeAndX(Nn, xC, xD); js3.setSizeAndX(Nn, xC, xD); Qs3.setSizeAndX(Nn, xC, xD);

		real lastSolid = R1s*(N_solid - 1) / (N_solid - 2); cs_aux.setSizeAndX(N_solid, 0, lastSolid);
		cs1.resize(Np); cs3.resize(Nn);
		for (unsigned int i = 0; i < cs1.size(); i++) { cs1[i].setSizeAndX(N_solid, 0, lastSolid); cs1[i].fill(csurf1_factor*csmax1); }
		for (unsigned int i = 0; i < cs3.size(); i++) { cs3[i].setSizeAndX(N_solid, 0, lastSolid); cs3[i].fill(csurf3_factor*csmax3); }

		//Temperature
		ocpv.resize(N);
		q_rxn.resize(N);
		q_rev.resize(N);
		q_ohm.resize(N);
		q_tot.resize(N);
		dphi1.resize(N);
		dphi2.resize(N);
		dce.resize(N);

		init();
	}

	void copyPhie()
	{
		for (int i = 0; i < phie1.N(); i++) phie[i] = phie1[i];
		for (int i = 0; i < phie2.N(); i++) phie[i + iB] = phie2[i];
		for (int i = 0; i < phie3.N(); i++) phie[i + iC] = phie3[i];
	}
	void copyJe()
	{
		for (int i = 0; i < J1.N(); i++) Je[i] = J1[i];
		for (int i = 0; i < J2.N(); i++) Je[i + iB] = J2[i];
		for (int i = 0; i < J3.N(); i++) Je[i + iC] = J3[i];
	}

	void copyCStoCSR()
	{
		for (unsigned int i = 0; i < cs1.size(); i++) csR1[i] = (cs1[i])[cs1[i].N() - 2];
		for (unsigned int i = 0; i < cs3.size(); i++) csR3[i] = (cs3[i])[cs3[i].N() - 2];
	}

	real voltage()
	{
		return phis1.get(0) - phis3.get(-1);
	}

	void saveVoltage();

	void init()
	{
		t = 0;
		_IappRemainingTime = 0;
		_actIaap = -1;
		_useIappCycle = _iAppCycleVal.size() > 1 ? true : false;
		if (_iAppCycleVal.size() == 1) { Iapp = _iAppCycleVal[0]; _actIaap = 0; }
		else simIAppCycles(0);

		te.fill(InitT); te_aux.fill(InitT);
		for (int i = 0; i < ce.N(); i++) ce[i] = c_init(i*L / (N - 1));
		for (unsigned int i = 0; i < cs1.size(); i++) { cs1[i].fill(csurf1_factor*csmax1); }
		for (unsigned int i = 0; i < cs3.size(); i++) { cs3[i].fill(csurf3_factor*csmax3); }
		copyCStoCSR(); copyPhie(); copyJe();
		Q1.zero();
		Q3.zero();
		simPotencial(time_delta);
		PFilm3.fill(initPFilm);

		RewriteFile(AuxUHistoryFilePath);
		saveVoltage();
	}

	void simPotencial(real dt);
	void simDiffusion(real dt);
	void simSolidDiffusion(real dt);
	void simTemperature(real dt);
	void simTempDiffusion(real dt);

	double parasiticPotential3(int ii) //Only valid for negative electrode, ii is local index in it
	{
		if (!simulate_aging) return 0;
		const double j = j3[ii] + js3[ii];
		double R = RSei + PFilm3[ii]/Kp;
		return j*R;
	}

	double etaS3(int ii)
	{
		double phiDiff = phis3[ii] - phie3[ii];
		double parasitic = parasiticPotential3(ii);
		return phiDiff - URefS - parasitic;
	}

	void calcJs3()
	{
		if (!simulate_aging) return;
		for (int ii = 0; ii < js3.size(); ii++)
		{
			double coeff = -0.5 * F / (R*t_el(iC + ii)); //0.5 is alphaC
			double expo = exp(coeff*fabs(etaS3(ii)));
			double res = -ios*sgn(Iapp)*expo;
			js3[ii] = res;
		}
	}

	void simAging(real dt)
	{
		for (int ii = 0; ii < PFilm3.size(); ii++)
		{
			PFilm3[ii] += dt * fabs(js3[ii]) * Mp / (rho_p * F);
		}

		const real dx = js3.dx();
		for (int ii = 0; ii < Qs3.size(); ii++)
		{
			Qs3[ii] += dt*dx*js3[ii];
		}
		calcJs3();
	}

	void loadIAppCycle(const char * filename);

	void switchUseCycle()
	{
		if (_iAppCycleVal.size() < 2) return;
		_useIappCycle = !_useIappCycle;
		Iapp = _iAppCycleVal[_actIaap];
	}

	void updateIApp() { Iapp = _iAppCycleVal[_actIaap]; }
	void simIAppCycles(real dt)
	{
		if (_iAppCycleVal.size() < 2) return;
		_IappRemainingTime -= dt;
#if ONDROVY_CYKLY
		if (_IappRemainingTime <= 0)    // two different cycles
		{
			if ((int(t /IappCycleSwitchTime) % 2) == 0)
			{
				_actIaap = (_actIaap < (int)_iAppCycleTime.size() -1)? _actIaap + 1 : 0;
				_IappRemainingTime = _iAppCycleTime[_actIaap] + _IappRemainingTime;
				Iapp = _iAppCycleVal[_actIaap];
			}
			else
			{
				int n2 = sizeof(IappCycVal2)/sizeof(real);
				_actIaap = (_actIaap < n2 -1)? _actIaap + 1 : 0;
				_IappRemainingTime = IappCycTime2[_actIaap] + _IappRemainingTime;
				Iapp = IappCycVal2[_actIaap];
			}
		}
#else
		if (_IappRemainingTime <= 0)
		{
			_actIaap = (_actIaap < (int)_iAppCycleTime.size() - 1) ? _actIaap + 1 : 0;
			_IappRemainingTime = _iAppCycleTime[_actIaap] + _IappRemainingTime;
			updateIApp();
		}
#endif
	}

	void step(real dt = time_delta)
	{
		static int counter = 0;
		counter++;
		if (counter >= DiffStepsToPotential) { simPotencial(dt); counter = 0; }
		simDiffusion(dt);
		simSolidDiffusion(dt);
		if (simulate_temperature) simTemperature(dt);
		if (simulate_aging) simAging(dt);
		if (_useIappCycle) simIAppCycles(dt);

		int timeBef = (int)t;
		t += dt;
		if (timeBef != (int)t) saveVoltage();

		if (saveAfter > 0 && nextSave() <= (int)t)
		{
			save();
			lastSave = (int)t;
		}
	}

	bool tryStep(real dt = time_delta)
	{
		try
		{
			step(dt);
			backUp[actBackUP].clone(*this);
			actBackUP = actBackUP < 2 ? actBackUP + 1 : 0;
			return true;
		}
		catch (std::exception & ex) { printf("Chyba %s\n", ex.what()); dump(); }
		catch (const char *ex) { printf("Chyba %s\n", ex); dump(); }
		catch (...) { printf("Neznama chyba\n"); dump(); }
		fflush(stdout);
		return false;
	}

	void dataSaveLoad(const char * dirPath, bool save);
	void save();
	void load(const char *path);
	void dump();

	void parseParams(int argc, char **argv);
};

extern Solution sol;
