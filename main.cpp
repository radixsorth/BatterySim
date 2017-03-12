#include <exception>
#include <stdio.h>
#include <string.h>
#include <fenv.h>
#include <GL/freeglut.h>
#include "solution.h"
#include "ui.h"

void ChangeIapp(int sign)
{
	real absIapp = (Iapp > 0)? Iapp : -Iapp;
	real mult = 0.1;
	if (absIapp >= 5000) mult = 500;
	else if (absIapp >= 1000) mult = 100;
	else if (absIapp >= 500) mult = 50;
	else if (absIapp >= 100) mult = 10;
	else if (absIapp >= 50) mult = 5;
	else if (absIapp >= 1) mult = 1;

	Iapp += sign*mult;
}

struct ConcentrationView: UI::UIElem
{
	UI::MousePlot cePlot, csR1Plot, csR3Plot, csPlot;
	Solution * _sol;

	ConcentrationView(Solution *solution)
	{
		if (!solution) throw "No solution given";
		_sol = solution;
		cePlot.setRect(0.1f, 0.55f, 0.8f, 0.4f)->set(_sol->xsL, _sol->ce, 0, L, 0, 1300, "Celectrolyte")->addXLines(xB,xC);
		csPlot.setRect(0.1f, 0.1f, 0.8f, 0.4f);

		csR1Plot.setRect(0.1f, 0.1f, 0.35f, 0.4f)->set(_sol->xs1, _sol->csR1, xA, xB, 0, csmax1, "Csurf1");
		csR3Plot.setRect(0.55f, 0.1f, 0.35f, 0.4f)->set(_sol->xs3, _sol->csR3, xC, xD, 0, csmax1, "Csurf3");
	}
	virtual void draw() override
	{
		cePlot.draw();

		int selElemIndex = cePlot.mouseOver;
		const Vector * selElem = NULL;
		if (selElemIndex >= 0  && selElemIndex < iB) selElem = &(_sol->cs1[selElemIndex]);
		if (selElemIndex >= iC && selElemIndex < N ) selElem = &(_sol->cs3[selElemIndex-iC]);

		if (selElem) //Show selected solid phase element
		{
			std::string str = to_str("Csolid in elem ") + to_str(selElemIndex);
			csPlot.set(_sol->xsSolid, *selElem, _sol->xsSolid[_sol->xsSolid.N()-1], csmax1, str.c_str())->draw();
		}
		else //Show csR1 and csR3
		{
			csR1Plot.draw();
			csR3Plot.draw();
		}
	}
	virtual bool handleEvents(float mouseX, float mouseY) const override {return true;}
	virtual void onMouseMove(float x, float y) override {
		cePlot.onMouseMove(x,y); csPlot.onMouseMove(x,y);
		csR1Plot.onMouseMove(x,y); csR3Plot.onMouseMove(x,y);
	}
	virtual void onMouseDown(int butt, float x, float y) override{
		cePlot.onMouseDown(butt,x,y); csPlot.onMouseDown(butt,x,y);
		csR1Plot.onMouseDown(butt,x,y); csR3Plot.onMouseDown(butt,x,y);
	}
};

struct SolutionWindow: UI::Window
{
	bool running;
	std::string currViewName;

	SolutionWindow(): running(false) {}

	virtual void init (int win_w, int win_h, const char* title = "Solution window") override
	{
		switchToConcentration();
		Window::init(win_w, win_h, title); //This will never return it runs the window
	}

	virtual void idle() override
	{
		try
		{
			if (running)
				for (int i = 0; i < ItersToRender; i++)
					sol.step();
			//running = false;
		}
		catch(std::exception & ex)
		{
			printf("Chyba %s\n", ex.what());
			running = false;
		}
		catch(const char *ex)
		{
			printf("Chyba %s\n", ex);
			running = false;
		}
		glutPostRedisplay();	//Redraw
	}

	void switchToVoltage()
	{
		currViewName = "Voltage - U";
		clearElems();

		real rangeU = 6;
		addElem((new UI::MousePlot(0.1f, 0.55f, 0.8f, 0.4f))->set(sol.xTime, sol.U_hist, max(10, (int)sol.t), rangeU, "U history"));
	}

	void switchToConcentration()
	{
		currViewName = "Concentrations";
		clearElems();

		addElem(new ConcentrationView(&sol));
		/*concentrationPlot = new UI::MousePlot(0.1f, 0.55f, 0.8f, 0.4f);
		concentrationPlot->set(sol.xsL, sol.ce, 0, L, 0, 1300, "Celectrolyte")->addXLines(xB,xC);
		addElem(concentrationPlot);

		addElem((new UI::MousePlot(0.1f, 0.1f, 0.35f, 0.4f))->set(sol.xs1, sol.csR1, xA, xB, 0, csmax1, "Csurf1"));
		addElem((new UI::MousePlot(0.55f, 0.1f, 0.35f, 0.4f))->set(sol.xs3, sol.csR3, xC, xD, 0, csmax1, "Csurf3"));*/
	}

	void switchToPotentials()
	{
		currViewName = "Potencial";
		clearElems();

		real rangePhie = 5e-1, rangePhis1 = 10, rangePhis3 = 1e-3;
		addElem((new UI::MousePlot(0.1f, 0.55f, 0.8f, 0.4f))->set(sol.xsL, sol.phie, 0, L, -rangePhie, rangePhie, "Phie")->addXLines(xB,xC));
		addElem((new UI::MousePlot(0.1f, 0.1f, 0.35f, 0.4f))->set(sol.xs1, sol.phis1, xA, xB, -rangePhis1, rangePhis1, "Phis1"));
		addElem((new UI::MousePlot(0.55f, 0.1f, 0.35f, 0.4f))->set(sol.xs3, sol.phis3, xC, xD, -rangePhis3, rangePhis3, "Phis3"));
	}

	void switchToJs()
	{
		currViewName = "J and j flows";
		clearElems();

		real rangeJ = 5e-9;
		addElem((new UI::MousePlot(0.1f, 0.55f, 0.35f, 0.4f))->set(sol.xs1, sol.J1, xA, xB, -rangeJ, rangeJ, "J1"));
		addElem((new UI::MousePlot(0.55f, 0.55f, 0.35f, 0.4f))->set(sol.xs3, sol.J3, xC, xD, -rangeJ, rangeJ, "J3"));

		real rangej = 2e-3;
		addElem((new UI::MousePlot(0.1f, 0.1f, 0.35f, 0.4f))->set(sol.xs1, sol.j1, xA, xB, -rangej, rangej, "j1"));
		addElem((new UI::MousePlot(0.55f, 0.1f, 0.35f, 0.4f))->set(sol.xs3, sol.j3, xC, xD, -rangej, rangej, "j3"));
	}

	void switchToTemperature()
	{
		currViewName = "Temperature - K";
		clearElems();
		addElem((new UI::MousePlot(0.1f, 0.55f, 0.8f, 0.4f))->set(sol.xsL, sol.te, xA, xD, 290, 300, "Temperature")->addXLines(xB,xC));
	}

	virtual void draw() override
	{
		UI::Window::draw();
		glColor3f(0,0,0);
		UI::Label(0.01, 0.97, currViewName).draw();
		UI::Label(0.45f, 0.97f, to_str("Time: ") + to_str(sol.t)).draw();
		UI::Label(0.45f, 0.95f, to_str("IApp: ") + to_str(Iapp)).draw();
	}

	virtual void onKeyDown(int key) override
	{
		UI::Window::onKeyDown(key);
		if (key == 1101) ChangeIapp(1);
		else if(key == 1103) ChangeIapp(-1);
		else if (key == ' ') running = !running;
		else if (key == 'c') switchToConcentration();
		else if (key == 'j') switchToJs();
		else if (key == 'p') switchToPotentials();
		else if (key == 'u') switchToVoltage();
		else if (key == 't') switchToTemperature();
		else if (key == 's')
		{
			sol.ce.write("ce", xA, xD);
			sol.csR1.write("cs1", xA, xB);
			sol.csR3.write("cs3", xC, xD);
		}
	}
};

SolutionWindow mainWindow;

int main(int argc, char **argv)
{
	if (argc > 1) sol.loadIAppCycle(argv[1]);
	else sol.loadIAppCycle("iapp.txt");
	feenableexcept(FE_ALL_EXCEPT & ~FE_INEXACT);  // Enable all floating point exceptions but FE_INEXACT
	glutInit(&argc, argv);	//Inicializuje glut
	mainWindow.init(800, 800, "Battery Simulator");
	return 0;
}
