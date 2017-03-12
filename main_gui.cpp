#include <sys/types.h>
#include <dirent.h>
#include <exception>
#include <algorithm>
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


double ParseNumPart(const char* &str, int powMult=1)
{
	double res = 0; int pow=1;
	while (*str >= '0' && *str <= '9')
	{
		res *= 10; pow *=powMult;
		res += *str - '0';
		str++;
	}
	return res/pow;
}

double ParseRealNumber(const std::string & str, unsigned int start)
{
	const char* st = &(str.c_str()[start]);
	double res = ParseNumPart(st);
	if (*st=='.'){st++; res += ParseNumPart(st, 10);}
	return res;
}

bool numeric_string_compare(const std::string& s1, const std::string& s2)
{
	for (unsigned int i = 0; i < s1.length(); i++)
	{
		if (s2.length() <= i) return true;
		if (std::isdigit(s1[i]))
		{
			double n1 = ParseRealNumber(s1, i);
			double n2 = ParseRealNumber(s2, i);
			if (n1 < n2) return true;
			if (n1 > n2) return false;
		}
		if (s1[i] < s2[i]) return true;
		if (s1[i] > s2[i]) return false;
	}
	return false;
}

std::vector <std::string> ReadDirectory( const std::string& path = std::string() )
{
	std::vector <std::string> result;
	dirent* de;
	DIR* dp;
	//errno = 0;
	dp = opendir( path.empty() ? "." : path.c_str() );
	if (!dp) return result;

	while ((de = readdir(dp)) != NULL)
	{
		std::string dirName(de->d_name);
		if (dirName == "." || dirName == "..") continue;
		result.push_back( dirName );
	}

	closedir( dp );
	std::sort( result.begin(), result.end(), numeric_string_compare);

	return result;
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
	virtual void draw()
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
	virtual bool handleEvents(float mouseX, float mouseY) const {return true;}
	virtual void onMouseMove(float x, float y) {
		cePlot.onMouseMove(x,y); csPlot.onMouseMove(x,y);
		csR1Plot.onMouseMove(x,y); csR3Plot.onMouseMove(x,y);
	}
	virtual void onMouseDown(int butt, float x, float y) {
		cePlot.onMouseDown(butt,x,y); csPlot.onMouseDown(butt,x,y);
		csR1Plot.onMouseDown(butt,x,y); csR3Plot.onMouseDown(butt,x,y);
	}
};

struct SolutionWindow: UI::Window
{
	bool running;
	std::string currViewName;
	enum Buttons {Button_PlayPause, Button_Load};

	typedef void (SolutionWindow::*switchFunPtr)();
	switchFunPtr switchFunc;

	SolutionWindow(): running(false) {switchFunc = NULL;}

	virtual void init (int win_w, int win_h, const char* title = "Solution window")
	{
		switchToConcentration();
		Window::init(win_w, win_h, title); //This will never return it runs the window
	}

	virtual void idle()
	{
		for (int i = 0; i < ItersToRender && running; i++)
				running = sol.tryStep();
		//running = false;

		if (switchFunc) {(this->*switchFunc)(); switchFunc = NULL;}
		glutPostRedisplay();	//Redraw
	}

	void onButtonFn(UI::Button * bt)
	{
		if (!bt) return;
		else if (bt->id == Button_Load){
			running = false;
			sol.load(("saves/" + bt->text).c_str());
			switchFunc = &SolutionWindow::switchToConcentration; //Can't directly switch would kill the button
		}
		else if (bt->id == Button_PlayPause) running = !running;
	}

	void switchToLoad()
	{
		currViewName = "Loading";
		clearElems();

		UI::ScrollableArea * scrollArea = addElem(new UI::ScrollableArea(0.1f, 0.1f, 0.8f, 0.8f));
		std::vector <std::string> dirs = ReadDirectory("saves");
		for (unsigned int i = 0; i < dirs.size(); i++)
		{
			std::string dirName = dirs[i];
			scrollArea->addElem(new UI::Button(0.1f + (i%3)*0.25f, -0.08f*(i/3), 0.2f, 0.06f, Button_Load, dirName, this));
		} //for
	}

	void switchToVoltage()
	{
		currViewName = "Voltage - U";
		clearElems();

		real rangeU = 6;
		addElem((new UI::MousePlot(0.1f, 0.55f, 0.8f, 0.4f))->set(sol.xTime, sol.U_hist, (int)sol.t+10, rangeU, "U history"));
	}

	void switchToConcentration()
	{
		currViewName = "Concentrations";
		clearElems();

		addElem(new ConcentrationView(&sol));
		addElem(new UI::Button(0.8f,0.9f,0.15f,0.06f, Button_PlayPause, "Start/Stop", this));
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

	virtual void draw()
	{
		UI::Window::draw();
		glColor3f(0,0,0);
		UI::Label(0.01, 0.97, currViewName).draw();
		UI::Label(0.45f, 0.97f, to_str("Time: ") + to_str(sol.t)).draw();
		UI::Label(0.45f, 0.95f, to_str("IApp: ") + to_str(Iapp)).draw();
	}

	virtual void onKeyDown(int key)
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
		else if (key == 's') {sol.save();}
		else if (key == 'l') switchToLoad();
		else if (key == 'd') sol.dump();
	}
};

SolutionWindow mainWindow;

int main(int argc, char **argv)
{
	//feenableexcept(FE_ALL_EXCEPT & ~FE_INEXACT);  // Enable all floating point exceptions but FE_INEXACT
	sol.parseParams(argc, argv);
	glutInit(&argc, argv);	//Inicializuje glut
	mainWindow.init(800, 800, "Battery Simulator");
	return 0;
}
