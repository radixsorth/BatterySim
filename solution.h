#include <vector>
#include "params.h"
#include "vector.h"

struct Solution
{
    Vector xs1, xs2, xs3, xsL, xsSolid, xTime; //X values for all types of vectors

	//Temperature
	Vector te, te_aux;
	Vector ocpv, q_rxn, q_rev, q_ohm, q_tot;
	Vector dphi1, dphi2, dce;

	Vector ce, ce_aux;
    std::vector<Vector> cs1, cs3;
	Vector J1,J2,J3,Q1,Q3,j1,j3,phis1,phis3,phie1,phie2, phie3, phie, eta1, eta3, csR1, csR3, cs_aux, U_hist;
    real t, dx;
    int N;

	double _IappRemainingTime;
	int _actIaap;
	std::vector<real> _iAppCycleVal;
	std::vector<real> _iAppCycleTime;


	int lastSave;
	int saveAfter;

	Solution(int numElems): xsL(numElems), te(numElems), te_aux(numElems), ce(numElems), ce_aux(numElems), phie(numElems)
    {
		lastSave = 0; saveAfter = -1;

		t = 0;
		_IappRemainingTime = 0;
		_actIaap = -1;
		int iAppCycSize = sizeof(IappCycTime)/sizeof(real);
		for (int i = 0; i < iAppCycSize; i++)
		{
			_iAppCycleTime.push_back(IappCycTime[i]);
			_iAppCycleVal.push_back(IappCycVal[i]);
		}

		N = numElems;
        t = 0; dx = L/(numElems-1.0); //domain step
        int Np = iB, Ns = iC-iB, Nn = N-iC;
		xs1.resize(Np); J1.resize(Np); Q1.resize(Np); phie1.resize(Np); j1.resize(Np); phis1.resize(Np); cs1.resize(Np); eta1.resize(Np); csR1.resize(Np);
		xs2.resize(Ns); J2.resize(Ns);                phie2.resize(Ns);
		xs3.resize(Nn); J3.resize(Nn); Q3.resize(Nn); phie3.resize(Nn); j3.resize(Nn); phis3.resize(Nn); cs3.resize(Nn); eta3.resize(Nn); csR3.resize(Nn);
		xsSolid.resize(N_solid); cs_aux.resize(N_solid);
        
        for (unsigned int i = 0; i < cs1.size(); i++) {cs1[i].resize(N_solid); cs1[i].fill(csurf1_factor*csmax1);}
        for (unsigned int i = 0; i < cs3.size(); i++) {cs3[i].resize(N_solid); cs3[i].fill(csurf3_factor*csmax3);}
        
		for (int i = 0; i < xsL.N(); i++) xsL[i] = xA + i*L/(numElems-1);
		for (int i = 0; i < xs1.N(); i++) xs1[i] = xA + i*(xB-xA)/(Np-1);
		for (int i = 0; i < xs2.N(); i++) xs2[i] = xB + i*(xC-xB)/(Ns-1);
		for (int i = 0; i < xs3.N(); i++) xs3[i] = xC + i*(xD-xC)/(Nn-1);
		for (int i = 0; i < xsSolid.N(); i++) xsSolid[i] = i*R1s/(N_solid-2); //-2 because last not is virtual and behind R1s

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
		for (int i = 0; i < phie2.N(); i++) phie[i+iB] = phie2[i];
		for (int i = 0; i < phie3.N(); i++) phie[i+iC] = phie3[i];
	}

    void copyCStoCSR()
	{
		for (unsigned int i = 0; i < cs1.size(); i++) csR1[i] = (cs1[i])[cs1[i].N()-2];
		for (unsigned int i = 0; i < cs3.size(); i++) csR3[i] = (cs3[i])[cs3[i].N()-2];
	}
    
	real voltage()
	{
		return phis1.get(0) - phis3.get(-1);
	}

	void saveVoltage()
	{
		int intTime = (int) t;
		xTime.push(intTime);
		U_hist.push(voltage());
		if (intTime %5 == 4) U_hist.save("res/u_hist.txt", 0, U_hist.size()-1);
	}

    void init()
    {
		t = 0;
		_IappRemainingTime = 0;
		_actIaap = -1;
		te.fill(InitT); te_aux.fill(InitT);
		for (int i = 0; i < ce.N(); i++) ce[i] = c_init(i*L/(N-1));
		for (unsigned int i = 0; i < cs1.size(); i++) {cs1[i].fill(csurf1_factor*csmax1);}
		for (unsigned int i = 0; i < cs3.size(); i++) {cs3[i].fill(csurf3_factor*csmax3);}
		copyCStoCSR();
		Q1.zero();
		Q3.zero();
		simPotencial(time_delta);
		saveVoltage();
    }

    void simPotencial(real dt);
    void simDiffusion(real dt);
	void simSolidDiffusion(real dt);
	void simTemperature(real dt);
	void simTempDiffusion(real dt);

	void loadIAppCycle(const char * filename);

	void simIAppCycles(real dt)
	{
		if (_iAppCycleTime.size() == 0) return;
		_IappRemainingTime -= dt;
		if (_IappRemainingTime <= 0)
		{
			_actIaap = (_actIaap < (int)_iAppCycleTime.size() -1)? _actIaap + 1 : 0;
			_IappRemainingTime = _iAppCycleTime[_actIaap] + _IappRemainingTime;
			Iapp = _iAppCycleVal[_actIaap];
		}
	}
	
	void step(real dt = time_delta)
	{
		static int counter = 0;
		counter++;
		if (counter >= DiffStepsToPotential) {simPotencial(dt); counter = 0;}
		simDiffusion(dt);
		simSolidDiffusion(dt);
		if (simulate_temperature) simTemperature(dt);
		simIAppCycles(dt);

		int timeBef = (int) t;
		t+=dt;
		if (timeBef != (int)t) saveVoltage();

		if (saveAfter > 0 && lastSave + saveAfter <= (int)t )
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
			return true;
		}
		catch(std::exception & ex) {printf("Chyba %s\n", ex.what());}
		catch(const char *ex) {	printf("Chyba %s\n", ex); }
		catch(...)	{ printf("Neznama chyba\n");}
		fflush(stdout);
		return false;
	}

	void dataSaveLoad(const char * dirPath, bool save);
	void save();
	void load(const char *path);

	void parseParams(int argc, char **argv);
};

extern Solution sol;
