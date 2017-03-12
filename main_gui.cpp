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
	if (sol._useIappCycle) return;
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

const float y_menu = 0.92f;
const float y_one = 0.1f;
const float h_one = 0.8f;
const float y_upper = 0.50f;
const float h_upper = 0.41f;
const float y_lower = 0.03f;
const float h_lower = 0.41f;

struct HistoryView: UI::ElemGroup<UI::UIElem>, public UI::ButtonParent
{
	struct HistoryButton: UI::Button
	{
		VectorX data;
		HistoryButton(float x, float y, float w, float h, int id, const std::string & text, ButtonParent * parent = 0): Button(x,y,w,h,id,text,parent)
		{
			enableSwitching(true);
		}

		VectorX * getData(const std::string & varName) //Loads them if not already loaded
		{
			if (data.size() == 0) data.load(("saves/" + text + "/" + varName + ".txt").c_str());
			return &data;
		}
	};

	typedef ElemGroup<UI::UIElem> base;
	UI::MouseMultiPlot* _mmp;
	std::string _varName;
	std::vector<HistoryButton*> _buttons;

	HistoryView(VectorX* currVar, const char * varName): _varName(varName)
	{
		const float buttWidth = 0.2f, buttHeight = 0.06f;
		_mmp = new UI::MouseMultiPlot(0.1f, y_upper, 0.8f, h_upper);
		addElem(_mmp->set(*currVar, 0.8*currVar->vec_min(), 1.2*currVar->vec_max()+1, varName)->addXLines(xB,xC));
		addElem(new UI::Button(0.1f, 0.38f, buttWidth, buttHeight, -1, "Add all", this));
		addElem(new UI::Button(0.35f, 0.38f, buttWidth, buttHeight, -2, "Clear all", this));
		addElem(new UI::Button(0.6f, 0.38f, buttWidth, buttHeight, -3, "Export sel", this));

		UI::ScrollableArea * scrollArea = addElem(new UI::ScrollableArea(0.1f, y_lower, 0.8f, 0.3));
		std::vector <std::string> dirs = ReadDirectory("saves");
		_buttons.resize(dirs.size());
		for (unsigned int i = 0; i < dirs.size(); i++)
		{
			_buttons[i] = new HistoryButton(0.1f + (i%3)*0.25f, -0.08f*(i/3), buttWidth, buttHeight, i, dirs[i], this);
			_buttons[i]->data.setXRange(_mmp->ys->xStart, _mmp->ys->xEnd);
			scrollArea->addElem(_buttons[i]);
		} //for
		scrollArea->resetScroll();
	}

	void onButtonFn(UI::Button * bt)
	{
		if (!bt) return;

		int i = bt->id;
		if (i >=0)
		{
			if (bt->switched)
				_mmp->addData(_buttons[i]->getData(_varName));
			else
				_mmp->removeData(_buttons[i]->getData(_varName));
		}
		else if (i==-1)
		{
			for (unsigned int i = 0; i < _buttons.size(); i++)
				if (_buttons[i]->switched==0)
					_buttons[i]->click();
		}
		else if (i==-2) {_mmp->_data.clear(); for (unsigned int i = 0; i < _buttons.size(); i++) _buttons[i]->switched = 0;}
		else if (i==-3) exportSelected();
	}

	virtual void draw()
	{
		_mmp->_highlightedData  = 0;
		for (unsigned int i = 0; i < _buttons.size(); i++)
			if (_buttons[i]->mouseOver)
				_mmp->_highlightedData = _buttons[i]->getData(_varName);
		base::draw();
	}

	void exportSelected()
	{
		std::string path = "export/" + _varName + "/";
		if (system((std::string("mkdir -p ") + path).c_str()) !=0) {printf("Some error in mkdir encountered\n"); return;}
		for (unsigned int i = 0; i < _buttons.size(); i++)
			if (_buttons[i]->switched==1)
				_buttons[i]->data.save((path + _buttons[i]->text + ".txt").c_str());
	}
};

struct ConcentrationView: UI::UIElem
{
	UI::MousePlot cePlot, csR1Plot, csR3Plot, csPlot;
	Solution * _sol;

	ConcentrationView(Solution *solution)
	{
		if (!solution) throw "No solution given";
		_sol = solution;
		cePlot.setRect(0.1f, y_upper, 0.8f, h_upper)->set(_sol->ce, 0, 1300, "Celectrolyte")->addXLines(xB,xC);
		csPlot.setRect(0.1f, y_lower, 0.8f, h_lower);

		csR1Plot.setRect(0.1f, y_lower, 0.35f, h_lower)->set(_sol->csR1, 0, csmax1, "Csurf1");
		csR3Plot.setRect(0.55f, y_lower, 0.35f, h_lower)->set(_sol->csR3, 0, csmax1, "Csurf3");
	}
	virtual void draw()
	{
		cePlot.draw();

		int selElemIndex = cePlot.mouseOver;
		const VectorX * selElem = NULL;
		if (selElemIndex >= 0  && selElemIndex < iB) selElem = &(_sol->cs1[selElemIndex]);
		if (selElemIndex >= iC && selElemIndex < N ) selElem = &(_sol->cs3[selElemIndex-iC]);

		if (selElem) //Show selected solid phase element
		{
			std::string str = to_str("Csolid in elem ") + to_str(selElemIndex);
			csPlot.set(*selElem, csmax1, str.c_str())->draw();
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
	typedef UI::Window base;
	bool running;
	std::string currViewName;
	UI::Plot * currMousePlot;
	enum Buttons {Button_PlayPause, Button_Load, Button_Temp};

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
		else if (bt->id == Button_Load)
		{
			running = false;
			sol.load(("saves/" + bt->text).c_str());
			switchFunc = &SolutionWindow::switchToConcentration; //Can't directly switch would kill the button
		}
		else if (bt->id == Button_PlayPause) running = !running;
	}

	virtual void clearElems(){base::clearElems(); currMousePlot = 0;}

	void switchToLoad()
	{
		currViewName = "Loading";
		clearElems();

		UI::ScrollableArea * scrollArea = addElem(new UI::ScrollableArea(0.1f, y_one, 0.8f, h_one));
		std::vector <std::string> dirs = ReadDirectory("saves");
		for (unsigned int i = 0; i < dirs.size(); i++)
		{
			std::string dirName = dirs[i];
			scrollArea->addElem(new UI::Button(0.1f + (i%3)*0.25f, -0.08f*(i/3), 0.2f, 0.06f, Button_Load, dirName, this));
		} //for
		scrollArea->resetScroll();
	}

	void switchToVoltage()
	{
		currViewName = "Voltage - U";
		clearElems();

		real rangeU = 6;
		addElem((new UI::MousePlot(0.1f, y_upper, 0.8f, h_upper))->set(sol.U_hist, rangeU, "U history"));
	}

	void switchToConcentration()
	{
		currViewName = "Concentrations";
		clearElems();

		addElem(new ConcentrationView(&sol));
		addElem(new UI::Button(0.8f,y_menu+0.01f,0.12f,0.04f, Button_PlayPause, "Start/Stop", this));
	}

	void switchToPotentials()
	{
		currViewName = "Potencial";
		clearElems();

		real rangePhie = 5e-1, rangePhis1 = 10, rangePhis3 = 1e-3;
		addElem((new UI::MousePlot(0.1f, y_upper, 0.8f, h_upper))->set(sol.phie, -rangePhie, rangePhie, "Phie")->addXLines(xB,xC));
		addElem((new UI::MousePlot(0.1f, y_lower, 0.35f, h_lower))->set(sol.phis1, -rangePhis1, rangePhis1, "Phis1"));
		addElem((new UI::MousePlot(0.55f, y_lower, 0.35f, h_lower))->set(sol.phis3, -rangePhis3, rangePhis3, "Phis3"));
	}

	void switchToJs()
	{
		currViewName = "J and j flows";
		clearElems();

		real rangeJ = 5e-9;
		addElem((new UI::MousePlot(0.1f, y_upper, 0.35f, h_upper ))->set(sol.J1, -rangeJ, rangeJ, "J1"));
		addElem((new UI::MousePlot(0.55f, y_upper, 0.35f, h_upper))->set(sol.J3, -rangeJ, rangeJ, "J3"));

		real rangej = 2e-3;
		addElem((new UI::MousePlot(0.1f, y_lower, 0.35f, h_lower ))->set(sol.j1, -rangej, rangej, "j1"));
		addElem((new UI::MousePlot(0.55f, y_lower, 0.35f, h_lower))->set(sol.j3, -rangej, rangej, "j3"));
	}

	void switchToTemperature()
	{
		currViewName = "Temperature - K";
		clearElems();
		addElem(new HistoryView(&sol.te, "te"));
	}

	void switchToCeHistory()
	{
		currViewName = "C electrolyte history - mol";
		clearElems();
		addElem(new HistoryView(&sol.ce, "ce"));
	}

	virtual void draw()
	{
		UI::Window::draw();
		glColor3f(0,0,0);
		UI::Label(0.01, 0.97, currViewName).draw();
		UI::Label(0.45f, 0.97f, to_str("Time: ") + to_str(sol.t)).draw();
		UI::Label(0.45f, 0.95f, to_str("IApp: ") + to_str(Iapp) + to_str(sol._useIappCycle? " cycle" : "") ).draw();
		UI::Line(0, y_menu, 1.0f, 0.0f).draw();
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
		else if (key == 'h') switchToCeHistory();
		else if (key == 'i') sol.switchUseCycle();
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
