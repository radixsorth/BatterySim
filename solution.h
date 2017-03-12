#include <vector>
#include "params.h"
#include "vector.h"

struct Solution
{
    Vector xs1, xs2, xs3, xsL, xsSolid; //X values for all types of vectors
    Vector ce, ce_aux , De;
    std::vector<Vector> cs1, cs3;
	Vector J1,J2,J3,Q1,Q3,j1,j3,phis1,phis3,phie1,phie2, phie3, phie, eta1, eta3, csR1, csR3, cs_aux;
    real t, dx;
    int N;

	Solution(int numElems): xsL(numElems), ce(numElems), ce_aux(numElems), phie(numElems), De(numElems-1)
    {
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
		for (int i = 0; i < xsSolid.N(); i++) xsSolid[i] = i*R1s/(N_solid-1);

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
		for (unsigned int i = 0; i < cs1.size(); i++) csR1[i] = (cs1[i])[cs1[i].N()-1];
		for (unsigned int i = 0; i < cs3.size(); i++) csR3[i] = (cs3[i])[cs3[i].N()-1];
	}
    
    void init()
    {
            for (int i = 0; i < ce.N(); i++) ce[i] = c_init(i*L/(N-1));
            for (int i = 0; i < De.N(); i++)
            {
                    De[i]=diff_el;
                    if (i < iB) De[i]*=pow(eps1,4); //eps^brugg
                    else if (i < iC) De[i]*=pow(eps2,4);
                    else De[i]*=pow(eps3,4);
            }
            Q1.zero();
            Q3.zero();
            simPotencial(time_delta);
			copyCStoCSR();
    }

    void simPotencial(real dt);
    void simDiffusion(real dt);
	void simSolidDiffusion(real dt);
	
	void step(real dt = time_delta)
	{
		static int counter = 0;
		counter++;
		try{
			if (counter > 50) {simPotencial(dt); counter = 0;}
			for (int i = 0; i < 100; i++)
			{
	//			simPotencial(dt);
				simDiffusion(dt);
				simSolidDiffusion(dt);
				t+=dt;
			}
			copyCStoCSR();
		}
		catch(const char *ex)
		{
			void pause();
			pause();
		}
	}
};

extern Solution sol;
