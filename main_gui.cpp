#include <sys/types.h>
#include <exception>
#include <stdio.h>
#include <string.h>
#include <fenv.h>
#include <GL/freeglut.h>
#include "solution.h"
#include "ui.h"
#include "cycles.h"
#include <dirent.h>


const float y_menu = 0.92f;
const float y_one = 0.1f;
const float h_one = 0.8f;
const float y_upper = 0.50f;
const float h_upper = 0.41f;
const float y_lower = 0.03f;
const float h_lower = 0.41f;
const float buttWidth = 0.15f, buttHeight = 0.04f, buttDist = 0.2f;

bool guiCycleInUse = CycleType > 0;
int currBattery = 0;

Solution& ActSol()
{
	return *(bSystem._batteries[currBattery]);
}

void ChangeCurrBattery(int change)
{
	currBattery += change;
	clamp(currBattery, 0, (int) bSystem._batteries.size() - 1);
}

void SwitchUseCycle()
{
	guiCycleInUse = !guiCycleInUse;
	SetCyclerActivity(guiCycleInUse ? CycleType : 0);
}

void ChangeIapp(int sign)
{
	if (guiCycleInUse) return;
	double absIapp = fabs(bSystem.sIapp);
	double mult = 1;
	if (absIapp >= 5000) mult = 500;
	else if (absIapp >= 1000) mult = 100;
	else if (absIapp >= 500) mult = 50;
	else if (absIapp >= 100) mult = 10;
	else if (absIapp >= 50) mult = 5;
	else mult = 1;

	bSystem.setIapp(bSystem.sIapp + sign*mult);
}

std::string RemoveLeftDir(const std::string & str){size_t pos = str.find('/'); return (pos!=std::string::npos)? str.substr(pos+1) : std::string();}
double ParseRealNumber(const std::string &str, int i){const char * stp = &str[i]; return ParseRealNumber(stp);}

bool numeric_string_compare(const std::string& s1, const std::string& s2)
{
	for (unsigned int i = 0; i < s1.length(); i++)
	{
		if (s2.length() <= i) return true;
		if (IsNum(s1[i]))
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

struct HistoryView: UI::UIElemGroup, public UI::ButtonParent, public UI::InputParent
{
	struct HistoryButton: UI::Button
	{
		HistoryButton(float x, float y, float w, float h, int id, const std::string & text, ButtonParent * parent = 0): Button(x,y,w,h,id,text,parent)
		{
			enableSwitching(true);
		}
		virtual VectorX* getData() = 0;
		virtual VectorX* getOrLoadData(const std::string & varName) = 0;
	};
	struct HistoryButtonPointed: HistoryButton
	{
		VectorX* _data;
		HistoryButtonPointed(float x, float y, float w, float h, int id, const std::string & text, ButtonParent * parent = 0): HistoryButton(x,y,w,h,id,text,parent){_data=0;}
		virtual VectorX* getData() {return _data;}
		virtual VectorX* getOrLoadData(const std::string & varName) {return _data;}
	};

	struct HistoryButtonLoaded: HistoryButton
	{
		VectorX _data;

		HistoryButtonLoaded(float x, float y, float w, float h, int id, const std::string & text, ButtonParent * parent = 0): HistoryButton(x,y,w,h,id,text,parent){}
		virtual VectorX* getData(){return &_data;}
		virtual VectorX* getOrLoadData(const std::string & varName) //Loads them if not already loaded
		{
			if (_data.size() == 0) _data.load((to_str(SaveDir) + "/" + text + "/" + varName + ".txt").c_str());
			return &_data;
		}
	};

	typedef UI::UIElemGroup base;
	UI::MouseMultiPlot* _mmp;
	std::string _varName;
	std::vector<HistoryButton*> _buttons;
	UI::ScrollableArea * _scrollArea;
	VectorX * _currVar;

	HistoryView(VectorX* currVar, const char * varName): _varName(varName), _currVar(currVar)
	{
		_mmp = new UI::MouseMultiPlot(0.1f, y_upper - buttHeight - 0.03f, 0.8f, h_upper);
		_mmp->desc = varName;
		_mmp->fitData(currVar);
		_mmp->addXLines((float)xB, (float)xC);
		addElem(_mmp);

		HistoryButtonPointed* currButton = new HistoryButtonPointed(0.1f, 0.32f, buttWidth, buttHeight, (int)_buttons.size(), "Current", this);
		currButton->_data = currVar;
		_buttons.push_back(currButton);
		addElem(currButton);
		currButton->setSwitched(true);
		addElem(new UI::Button(0.1f + 1*buttDist, 0.32f, buttWidth, buttHeight, -1, "Add all", this));
		addElem(new UI::Button(0.1f + 2*buttDist, 0.32f, buttWidth, buttHeight, -2, "Clear all", this));
		addElem(new UI::Button(0.1f + 3*buttDist, 0.32f, buttWidth, buttHeight, -3, "Export sel", this));

		_scrollArea = addElem(new UI::ScrollableArea(0.1f, y_lower, 0.8f, 0.27f));
		std::vector <std::string> dirs = ReadDirectory("saves");
		for (unsigned int i = 0; i < dirs.size(); i++) addHistButton(dirs[i]);
		_scrollArea->resetScroll();
	}

	void addHistButton(const std::string & dirPath){
		int i = _scrollArea->numElems();
		HistoryButtonLoaded* button = new HistoryButtonLoaded(0.1f + (i%4)*0.20f, -0.06f*(i/4), buttWidth, buttHeight, (int)_buttons.size(), dirPath, this);
		button->_data.setXRange(_currVar->xStart, _currVar->xEnd);
		_buttons.push_back(button);
		_scrollArea->addElem(button);
	}

	void onButtonFn(UI::Button * bt)
	{
		if (!bt) return;

		int i = bt->id;
		if (i >=0)
		{
			if (bt->switched)
				_mmp->addData(_buttons[i]->getOrLoadData(_varName));
			else
				_mmp->removeData(_buttons[i]->getData());
		}
		else if (i==-1)	{ for (unsigned int i = 0; i < _buttons.size(); i++) _buttons[i]->setSwitched(true); }
		else if (i==-2)	{ for (unsigned int i = 0; i < _buttons.size(); i++) _buttons[i]->setSwitched(false); }
		else if (i==-3) focus(addElem(new UI::PromptBox("Save data as:", this)));
	}

	void onInputChange(UI::Input* in)
	{
		if (!in || in->text.length() == 0) return;
		std::string path = ExportDir SLASH + in->text;
		if (system((std::string(MK_DIR_CMD) + path).c_str()) !=0) {printf("Some error in mkdir encountered\n"); return;}
		for (unsigned int i = 0; i < _buttons.size(); i++)
			if (_buttons[i]->switched==1)
				_buttons[i]->getOrLoadData(_varName)->save((path + SLASH + _buttons[i]->text + ".txt").c_str());
		addElem(new UI::NotifyBox("Successfully exported"));
	}

	virtual void draw()
	{
		if (_mmp) for (unsigned int i = 0; i < _buttons.size(); i++)
		{
			if (_buttons[i]->mouseOver && _buttons[i]->switched == 1)
				_mmp->_highlightedData = _buttons[i]->getData();
			else if (_mmp->_highlightedData == _buttons[i]->getData())
				_buttons[i]->mouseOver = true;
		}
		base::draw();
	}
};

struct AllHistoryView: UI::Tabs, OnSaveEventHandler
{
	Solution * _sol;
	HistoryView * _hist;

	AllHistoryView(Solution *sol):UI::Tabs(0.001f, y_menu - buttHeight, 0.999f, buttHeight),_sol(sol),_hist(0)
	{
		const char* names[] = {"ce", "te", "phie", "Je"};
		setNumOfTabs(sizeof(names)/sizeof(const char*));
		for (int i = 0; i < numElems(); i++)
			setTabText(i, names[i]);
		bSystem.addOnSaveEH(this);
	}
	~AllHistoryView(){
		bSystem.removeOnSaveEH(this);
		if (_hist) delete _hist;
	}

	void changeVariable(const std::string &varName)
	{
		VectorX* currVar = 0;
		if (varName == "ce") currVar = &_sol->ce;
		else if (varName == "te") currVar = &_sol->te;
		else if (varName == "phie") currVar = &_sol->phie;
		else if (varName == "Je") currVar = &_sol->Je;
		else return;

		if (_hist) delete _hist;
		_hist = new HistoryView(currVar, varName.c_str());
	}
	virtual void onTabChanged()
	{
		changeVariable(selectedText());
	}

	virtual bool handleEvents(float mouseX, float mouseY) const {
		if (_hist && _hist->handleEvents(mouseX, mouseY)) return true;
		return UI::Tabs::handleEvents(mouseX, mouseY);
	}
	virtual bool canBeFocused(){if (_hist && _hist->canBeFocused()) return true; return UI::Tabs::canBeFocused();}
	virtual bool focused() const {return (_hist && _hist->focused()) || UI::Tabs::focused();}
	virtual void onSave(double time, const char * path) {if (_hist) _hist->addHistButton(RemoveLeftDir(path));}
	virtual void onLoad(double time, const char * path) {onSave(time, path);}
	virtual void draw()	{ UI::Tabs::draw(); if (_hist) _hist->draw();}
	virtual void onMouseMove(float x, float y){
		if (_hist) _hist->onMouseMove(x,y);
		if (!_hist || !_hist->handleEvents(x, y)) UI::Tabs::onMouseMove(x,y);
	}
	virtual bool onKeyDown  (int key){return (_hist && _hist->onKeyDown(key)) || UI::Tabs::onKeyDown(key);}
	virtual void onMouseDown(int butt, float x, float y){
		if (_hist && _hist->handleEvents(x, y)) _hist->onMouseDown(butt,x,y);
		else UI::Tabs::onMouseDown(butt,x,y);
	}
	virtual void onMouseUp  (int butt, float x, float y){UI::Tabs::onMouseUp(butt,x,y); if (_hist) _hist->onMouseUp(butt,x,y);}
};

struct BatteryView: UI::UIElem
{
	BatteryView()
	{

	}
	virtual void draw()
	{
		float ys = 0.88f, yd = 0.05f;
		for (unsigned int i = 0; i < bSystem._batteries.size(); i++)
		{
			float y = ys - i*yd;
			UI::Label(0.02f, y, to_str("B") + to_str(i) + to_str(":")).draw();
			UI::Label( 0.1f, y, to_str("Iapp: ") + to_str(bSystem._batteries[i]->sIapp)).draw();
			UI::Label( 0.3f, y, to_str("U: ") + to_str(bSystem._batteries[i]->voltage())).draw();
			UI::Label( 0.5f, y, to_str("SOC: ") + to_str(bSystem._batteries[i]->SOC())).draw();
		}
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
		cePlot.setRect(0.1f, y_upper, 0.8f, h_upper)->set(_sol->ce, 0.0, 1300.0, "Celectrolyte")->addXLines((float)xB,(float)xC);
		csPlot.setRect(0.1f, y_lower, 0.8f, h_lower);

		csR1Plot.setRect(0.1f, y_lower, 0.35f, h_lower)->set(_sol->csR1, 0, 1.01, "Csurf1")->setYMult(1.0/csmax1);
		csR3Plot.setRect(0.55f, y_lower, 0.35f, h_lower)->set(_sol->csR3, 0, 1.01, "Csurf3")->setYMult(1.0/csmax3);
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
			csPlot.set(*selElem, 1.01, str.c_str())->setYMult(selElemIndex < iB? 1.0/csmax1 : 1.0/csmax3)->draw();
		}
		else //Show csR1 and csR3
		{
			csR1Plot.draw();
			csR3Plot.draw();
		}
	}
	virtual bool handleEvents(float mouseX, float mouseY) const {return true;}
	virtual void onMouseUp(int butt, float x, float y) {
		cePlot.onMouseUp(butt,x,y); csPlot.onMouseUp(butt,x,y);
		csR1Plot.onMouseUp(butt,x,y); csR3Plot.onMouseUp(butt,x,y);
	}
	virtual void onMouseMove(float x, float y) {
		cePlot.onMouseMove(x,y); csPlot.onMouseMove(x,y);
		csR1Plot.onMouseMove(x,y); csR3Plot.onMouseMove(x,y);
	}
	virtual void onMouseDown(int butt, float x, float y) {
		cePlot.onMouseDown(butt,x,y); csPlot.onMouseDown(butt,x,y);
		csR1Plot.onMouseDown(butt,x,y); csR3Plot.onMouseDown(butt,x,y);
	}
};

struct SolutionWindow: UI::Window, OnSaveEventHandler, OnTimeEventHandler, UI::InputParent
{
	typedef UI::Window base;
	bool running;
	std::string currViewName;
	enum Buttons {Button_PlayPause, Button_Load, Button_Temp};

	typedef void (SolutionWindow::*switchFunPtr)();
	switchFunPtr switchFunc;

	SolutionWindow(): running(false) {switchFunc = NULL;}

	virtual void init (int win_w, int win_h, const char* title = "Solution window")
	{
		bSystem.addOnSaveEH(this);
		switchToConcentration();
		Window::init(win_w, win_h, title); //This will never return it runs the window
	}

	virtual void idle()
	{
		for (int i = 0; i < ItersToRender && running; i++)
				running = bSystem.step();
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
			ActSol().load(("saves/" + bt->text).c_str());
			switchFunc = &SolutionWindow::switchToConcentration; //Can't directly switch would kill the button
		}
		else if (bt->id == Button_PlayPause) running = !running;
	}

	void onInputChange(UI::Input * in)
	{
		/*if (!in) return;
		std::string oldVal = vector_to_str(sol._iAppCycleVal);
		if (!sol._iAppCycleVal.loadStr(in->text.c_str()))
		{
			addElem(new UI::NotifyBox("Invalid array fomat"));
			sol._iAppCycleVal.loadStr(oldVal.c_str());
		}
		in->setText(vector_to_str(sol._iAppCycleVal));
		sol.updateIApp();*/

		if (!TryParseNum(in->text.c_str(), bSystem.saveAfter))
			addElem(new UI::NotifyBox("Invalid number format"));
	}

	void switchToLoad()
	{
		currViewName = "Loading";
		clearElems();

		UI::ScrollableArea * scrollArea = addElem(new UI::ScrollableArea(0.1f, y_one, 0.8f, h_one));
		std::vector <std::string> dirs = ReadDirectory("saves");
		for (unsigned int i = 0; i < dirs.size(); i++)
		{
			std::string dirName = dirs[i];
			scrollArea->addElem(new UI::Button(0.1f + (i%4)*buttDist, -0.07f*(i/4), buttWidth, buttHeight, Button_Load, dirName, this));
		} //for
		scrollArea->resetScroll();
	}

	std::string getUFilepath()
	{
		return bSystem.dataPath(currBattery) + "/U.txt";
	}
	std::string getIFilepath()
	{
		return bSystem.dataPath(currBattery) + "/I.txt";
	}

	VectorX histU, histI;
	virtual void onSecondChanged(double time)
	{
		histU.load(getUFilepath().c_str());
		histI.load(getIFilepath().c_str());
	}

	void switchToVoltage()
	{
		currViewName = "Voltage - U";
		clearElems();

		bSystem.addOnTimeEH(this);

		histU.load(getUFilepath().c_str());
		addElem((new UI::MousePlot(0.1f, y_upper, 0.8f, h_upper))->set(histU, 2, 4, "U history"));
		addElem((new UI::MousePlot(0.1f, y_lower, 0.8f, h_upper))->set(histI, -20, 20, "I history"));

		//addElem((new UI::MousePlot(0.1f, y_lower, 0.35f, h_lower))->set(ActSol().eta1, "Eta1"));
		//addElem((new UI::MousePlot(0.55f, y_lower, 0.35f, h_lower))->set(ActSol().eta3, "Eta3"));
	}

	void switchToAging()
	{
		currViewName = "Aging";
		clearElems();
		static VectorX parasiticData;
		const int Nn = N - iC;
		parasiticData.setSizeAndX(Nn, xC, xD);
		for (int ii = 0; ii < parasiticData.size(); ii++)
			parasiticData[ii] = ActSol().parasiticPotential3(ii);
		addElem((new UI::MousePlot(0.1f,  y_upper, 0.35f, h_lower))->set(parasiticData, 1e-4, "Parasitic resitance"));
		addElem((new UI::MousePlot(0.55f, y_upper, 0.35f, h_lower))->set(ActSol().js3, -1e3, 0, "js3"));
		addElem((new UI::MousePlot(0.1f,  y_lower, 0.35f, h_lower))->set(ActSol().PFilm3, 1e-4, "PFilm3"));
		addElem((new UI::MousePlot(0.55f, y_lower, 0.35f, h_lower))->set(ActSol().Qs3, -1e-1, 1e-1, "Qs3"));
	}

	void switchToBatteries()
	{
		currViewName = "Batteries";
		clearElems();
		addElem(new BatteryView());
	}

	void switchToConcentration()
	{
		currViewName = "Concentrations";
		clearElems();

		addElem(new ConcentrationView(&ActSol()));
		addElem(new UI::Label(0.65f, 0.95f, "Save after:"));
		addElem(new UI::InputBox(0.77f, 0.93f, 0.15f, to_str(bSystem.saveAfter), this));
		//addElem(new UI::Button(0.8f,y_menu+0.01f,0.12f,0.04f, Button_PlayPause, "Start/Stop", this));
	}

	void switchToPotentials()
	{
		currViewName = "Potencial";
		clearElems();

		double rangePhie = 5e-1, rangePhis1 = 10, rangePhis3 = 1e-3;
		addElem((new UI::MousePlot(0.1f, y_upper, 0.8f, h_upper))->set(ActSol().phie, -rangePhie, rangePhie, "Phie")->addXLines((float)xB, (float)xC));
		addElem((new UI::MousePlot(0.1f, y_lower, 0.35f, h_lower))->set(ActSol().phis1, -rangePhis1, rangePhis1, "Phis1"));
		addElem((new UI::MousePlot(0.55f, y_lower, 0.35f, h_lower))->set(ActSol().phis3, -rangePhis3, rangePhis3, "Phis3"));
	}

	void switchToJs()
	{
		currViewName = "J and j flows";
		clearElems();

		Solution& sol = ActSol();
		double rangeJ = 5e-9;
		addElem((new UI::MousePlot(0.1f, y_upper, 0.35f, h_upper ))->set(sol.J1, -rangeJ, rangeJ, "J1"));
		addElem((new UI::MousePlot(0.55f, y_upper, 0.35f, h_upper))->set(sol.J3, -rangeJ, rangeJ, "J3"));

		double rangej = 2e-3;
		addElem((new UI::MousePlot(0.1f, y_lower, 0.35f, h_lower ))->set(sol.j1, -rangej, rangej, "j1"));
		addElem((new UI::MousePlot(0.55f, y_lower, 0.35f, h_lower))->set(sol.j3, -rangej, rangej, "j3"));
	}

	void switchToHistory(int index)
	{
		currViewName = "History";
		clearElems();
		addElem(new AllHistoryView(&ActSol()))->selectTab(index);
	}

	void refresh()
	{
		if (currViewName == "History") switchToHistory(0);
		else if (currViewName == "Aging") switchToAging();
		else if (currViewName == "Batteries") switchToBatteries();
		else if (currViewName == "Concentrations") switchToConcentration();
		else if (currViewName == "J and j flows") switchToJs();
		else if (currViewName == "Potencial") switchToPotentials();
		else if (currViewName == "Voltage - U") switchToVoltage();
	}

	virtual void draw()
	{
		Solution& sol = ActSol();
		glColor3f(0,0,0);
		UI::Label(0.01f, 0.97f, currViewName).draw();
		UI::Label(0.01f, 0.95f, to_str("Battery: ") + to_str(currBattery)).draw();
		UI::Label(0.25f, 0.97f, to_str("Time: ") + to_str(bSystem._t)).draw();
		UI::Label(0.45f, 0.97f, to_str("SOC: ") + to_str(sol.SOC()) + "(" + to_str(sol.FullSOC()) + ")").draw();
		//UI::Label(0.65f, 0.97f, to_str("Next save: ") + to_str(bSystem.nextSave()) ).draw();
		UI::Label(0.25f, 0.95f, to_str("IApp: ") + to_str(bSystem.sIapp) + to_str(guiCycleInUse? " cycle" : "") ).draw();
		UI::Label(0.45f, 0.95f, to_str("U: ") + to_str(sol.voltage())).draw();
		UI::Line(0, y_menu, 1.0f, 0.0f).draw();
		UI::Window::draw();
	}

	virtual bool onKeyDown(int key)
	{
		//addElem( new UI::NotifyBox(to_str("Key ") + to_str(key)) ); //To see key codes when key is pressed

		Solution& sol = ActSol();
		if (UI::Window::onKeyDown(key)) return true;
		if (key == 1101) ChangeIapp(1);
		else if (key == 1103) ChangeIapp(-1);
		else if (key== 1100) { ChangeCurrBattery(-1); refresh(); }
		else if (key== 1102) { ChangeCurrBattery( 1); refresh(); }
		else if (key == ' ') running = !running;
		else if (key == 'a') switchToAging();
		else if (key == 'b') switchToBatteries();
		else if (key == 'c') switchToConcentration();
		else if (key == 'd') sol.dump();
		else if (key == 'h') switchToHistory(0);
		else if (key == 'i') SwitchUseCycle();
		else if (key == 'j') switchToJs();
		else if (key == 'l') switchToLoad();
		else if (key == 'p') switchToPotentials();
		else if (key == 's') bSystem.save();
		else if (key == 'u') switchToVoltage();
		else if (key == 't') switchToHistory(1);
		else return false;
		return true;
	}

	virtual void clearElems() {ElemGroup::clearElems(); bSystem.removeOnTimeEH(this);}
	virtual void onSave(double time, const char * path) {addElem( new UI::NotifyBox(to_str("Made save in ") + to_str(time)) );}
	virtual void onLoad(double time, const char * path) {addElem( new UI::NotifyBox(to_str("Loaded to time ") + to_str(time)) );}
};

SolutionWindow mainWindow;

int main(int argc, char **argv)
{
//	Log("test %lf %d", 3.14f, 42);
	//feenableexcept(FE_ALL_EXCEPT & ~FE_INEXACT);  // Enable all floating point exceptions but FE_INEXACT
	// for systems with buggy graphics drivers (e.g. using i915 on Linux 4.4), use the following command instead
	//feenableexcept(FE_ALL_EXCEPT & ~FE_INEXACT & ~FE_INVALID);
	bSystem.parseParams(argc, argv);
	std::vector<double> bStates(BatteryInitialStates, BatteryInitialStates + sizeof(BatteryInitialStates) / sizeof(double) );
	std::vector<double> bAgingMults(BatteryAgingMultipliers, BatteryAgingMultipliers + sizeof(BatteryAgingMultipliers) / sizeof(double) );
	bSystem.init(NumOfBatteries, bStates, bAgingMults, N, DefaultIapp);
	SetCyclerActivity();

	glutInit(&argc, argv);	//Inicializuje glut
	mainWindow.init(800, 800, "Battery Simulator");
	return 0;
}
