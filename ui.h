#ifndef __UI_H__
#define __UI_H__
#include <vector>
#include <string>
#include <sstream>
#include <GL/freeglut.h>
#include "vector.h"

template <class T> std::string to_str(T x){std::stringstream ss; ss << x; return ss.str();}
template <const char *> std::string to_str(const char * str){return std::string(str);}
inline std::string vector_to_str(const Vector & x){

	std::stringstream ss;
	ss << "[";
	for (int i = 0; i < x.size(); i++)
	{
		if (i > 0) ss << ", ";
		ss << x[i];
	}
	ss << "]";
	return ss.str();
}

namespace UI
{

struct UIElem
{
	virtual void draw()=0;
	virtual bool handleEvents(float mouseX, float mouseY) const {return false;}
	virtual void onMouseMove(float x, float y){}
	virtual bool onKeyDown  (int key){return false;}
	virtual void onMouseDown(int butt, float x, float y){}
	virtual void onMouseUp  (int butt, float x, float y){}
	virtual bool toDelete() {return false;}
	virtual bool canBeFocused() {return false;}
	virtual void setFocused(bool val){}
	virtual bool focused() const {return false;}
	virtual ~UIElem(){}
};

template<class T> struct ElemGroup: virtual public UIElem
{
	std::vector<T*> _elems;

	int numElems(){return (int) _elems.size();}
	template <class T_UIElem> T_UIElem* addElem(T_UIElem *el){_elems.push_back(el); return el;}
	int find(T * elem){for (int i = (int)_elems.size()-1; i>=0; i--) if (elem==_elems[i]) return i; }
	void removeElem(int index)
	{
		if (index >=0 && index < (int) _elems.size())
		{
			delete _elems[index];
			_elems.erase(_elems.begin() + index);
		}
	}
	void removeElem(T *elem){ removeElem(find(elem)); }
	virtual void clearElems(){for (int i = (int)_elems.size()-1; i>=0; i--) delete _elems[i]; _elems.clear();}

	void focus(T* elem)
	{
		T* focusedEl = focusedElem();
		if (elem == focusedEl) return;
		if (focusedEl) focusedEl->setFocused(false);
		if (elem) elem->setFocused(true);
	}

	T* focusedElem() const
	{
		for (int i = 0; i < (int)_elems.size(); i++) if (_elems[i]->focused()) return _elems[i];
		return NULL;
	}
	virtual bool focused() const {return focusedElem() != NULL;}

	virtual void onMouseDown(int butt, float x, float y){
		T* toFocus = 0;
		for (int i = (int)_elems.size()-1; i>=0; i--){
			if (_elems[i]->handleEvents(x, y))
			{
				_elems[i]->onMouseDown(butt, x, y);
				if (butt == 0 && _elems[i]->canBeFocused())
					toFocus = _elems[i];
				break;
			}
		}
		focus(toFocus);
	}
	virtual void onMouseUp(int butt, float x, float y){
		for (int i = (int)_elems.size()-1; i>=0; i--)
			_elems[i]->onMouseUp(butt, x, y);
	}
	virtual void onMouseMove(float x, float y){
		for (int i = (int)_elems.size()-1; i>=0; i--)
			_elems[i]->onMouseMove(x, y);
	}
	virtual bool onKeyDown  (int key){
		if (T* focusedEl = focusedElem())
			return focusedEl->onKeyDown(key);
		return false;
	}
	virtual void draw(){
		for (int i = (int)_elems.size()-1; i>=0; i--) if (_elems[i]->toDelete()) {
			delete _elems[i];
			_elems.erase(_elems.begin() + i);
		}
		for (int i = 0; i < (int)_elems.size(); i++) _elems[i]->draw();
	}
	virtual bool canBeFocused() {for (int i = 0; i < (int)_elems.size(); i++){ if (_elems[i]->canBeFocused()) return true;} return false;}
	virtual bool handleEvents(float mouseX, float mouseY) const {
		for (int i = 0; i < (int)_elems.size(); i++){
			if (_elems[i]->handleEvents(mouseX, mouseY))
				return true;
		}
		return false;
	}
};

typedef ElemGroup<UIElem> UIElemGroup;

struct RectangleArea: virtual public UIElem
{
	float x,y,w,h;
	RectangleArea(float x, float y, float w, float h):x(x),y(y),w(w),h(h){}
	void setPos(float x, float y){this->x = x; this->y = y;}
	bool isCompletelyInside(const RectangleArea & parent) const
	{
		return (x >= parent.x && x+w <= parent.x+parent.w && y >= parent.y && y+h <= parent.y+parent.h);
	}
	float normalizedX(float screenX) const {return (screenX - x)/w;}
	float normalizedY(float screenY) const {return (screenY - y)/h;}
	bool isInside(float x, float y) const {return x >= this->x && x <= this->x + w && y >= this->y && y <= this->y + h;}
	virtual bool handleEvents(float mouseX, float mouseY) const	{return isInside(mouseX, mouseY);}
};

struct Line: RectangleArea
{
	float r,g,b;
	Line(float x, float y, float w, float h):RectangleArea(x,y,w,h),r(0.f),g(0.f),b(0.f){}
	void setColor(float r, float g, float b){this->r=r; this->g=g, this->b=b;}
	void setColor(float gray){r=g=b=gray;}
	virtual void draw();
};

struct Rectangle: Line
{
	bool drawBorders;
	Rectangle(float x, float y, float w, float h):Line(x,y,w,h),drawBorders(false){r=g=b=0.5f;}
	virtual void draw();
};

struct Label: RectangleArea
{
	std::string text;
	float textSize;

	Label(float x, float y, const std::string & text, float textSize = 1.0f):RectangleArea(x,y,0,0),text(text),textSize(textSize)
	{
		calcSize();
	}
	void calcSize();
	virtual void draw();
};

struct NotifyBox: Rectangle
{
	time_t _endTime;
	Label _textLbl;

	NotifyBox(const std::string &text, int timeToShow = 2, float x = 0.3f, float y = 0.95f, float w = 0.4f, float h = 0.05f);
	virtual bool toDelete();
	virtual void draw()
	{
		Rectangle::draw();
		_textLbl.draw();
	}
};

struct Input;
struct InputParent
{
	virtual void onInputChange(Input* in)=0;
	virtual ~InputParent(){}
};

struct Input: public Label
{
	bool _focused;
	int _position; //position of the cursor
	InputParent * _parent;

	Input(float x, float y, const std::string & text = "", InputParent * parent = NULL):Label(x,y,text,1.0f),_focused(false),_position(0),_parent(parent){}
	virtual bool onKeyDown  (int key){
		//printf("key - %d\n", key); fflush(stdout);
		bool ret = true;
		if (key >= 20 && key <= 126)
		{
			char chrKey = char(key);
			text.insert(_position, &chrKey, 1);
			_position++;
		}
		else if (key == 8)	 {if (text.size () > 0 && _position > 0) { _position--; text.erase(text.begin() + _position);}} //Backspace
		else if (key == 127) {if (text.size () > 0 && _position < (int)text.size()) text.erase(text.begin() + _position);} //Delete
		else if (key == 13 && _parent) _parent->onInputChange(this); //Enter
		else if (key == 1100 && _position > 0) _position--; //Left
		else if (key == 1102 &&_position < (int)text.size()) _position++; //Right
		else ret = false;
		calcSize();
		return ret;
	}
	int posToCursorPos(float x, float y){int pos = (int)((x - this->x)/w * text.size()); clamp(pos, 0, (int)text.size()); return pos;}
	void setText(const std::string & str){text = str; clamp(_position, 0, (int)text.size());}
	virtual void draw();
	virtual void onMouseDown(int butt, float x, float y){if (butt==0) _position = posToCursorPos(x, y);}
	virtual bool canBeFocused() {return true;}
	virtual void setFocused(bool val){_focused = val;}
	virtual bool focused() const {return _focused;}
};

struct InputBox: Input, Rectangle
{
	InputBox(float x, float y, float w, const std::string & text = "", InputParent * parent = NULL):Input(x+0.005f,y+0.005f,text,parent),Rectangle(x,y,w,0.1f){
		setColor(1); drawBorders = true; calcSize(); Rectangle::h = Input::h + 0.001f;
	}
	virtual void draw() {Rectangle::draw(); Input::draw();}
	virtual bool handleEvents(float mouseX, float mouseY) const {return Rectangle::handleEvents(mouseX, mouseY);}
	virtual void onMouseMove(float x, float y){Input::onMouseMove(x,y);}
	virtual bool onKeyDown  (int key){return Input::onKeyDown(key);}
	virtual void onMouseDown(int butt, float x, float y){Input::onMouseDown(butt, x, y);}
	virtual void onMouseUp  (int butt, float x, float y){Input::onMouseUp(butt, x, y);}
};

struct Button;
struct ButtonParent
{
	virtual void onButtonFn(Button* bt)=0;
	virtual ~ButtonParent(){}
};

struct Button: Rectangle
{
	int id;
	std::string text;
	float padding; //If padding == -1 text will be centered
	bool mouseOver;
	int switched;
	ButtonParent * parent;

	Button(float x, float y, float w, float h, int id, const std::string & text, ButtonParent * parent = 0):
		Rectangle(x, y, w, h), id(id), text(text), padding(-1.0f), mouseOver(false), switched(-1), parent(parent){drawBorders = true;}
	virtual ~Button(){}
	void enableSwitching(bool enable){switched = enable? 0 : -1;}
	void setSwitched(bool val){int oldSw = switched; switched = val? 1 : 0; if (switched!=oldSw && parent) parent->onButtonFn(this);}
	void click()
	{
		if (switched>=0) switched = 1-switched;
		if (parent) parent->onButtonFn(this);
	}
	virtual void onMouseDown(int butt, float x, float y)
	{
		if (butt !=0 || !handleEvents(x,y)) return;
		click();
	}
	virtual void onMouseMove(float x, float y){ mouseOver = handleEvents(x,y); }
	virtual void draw();
};

struct PromptBox: NotifyBox, UIElemGroup, ButtonParent, InputParent
{
	bool _toDelete;
	InputParent* _parent;
	InputBox* _input;

	PromptBox(const std::string &text, InputParent* parent, float x = 0.3f, float y = 0.85f, float w = 0.4f, float h = 0.15f):NotifyBox(text, -1, x, y, w, h), _parent(parent)
	{
		_toDelete = false;
		float xe = x + 0.05*w, th = _textLbl.h;
		_input = addElem(new InputBox(xe, y+0.5f*h - 0.5f*th, 0.9f*w, "", this));
		addElem(new Button(xe, y+0.1f*h, w*0.3, 1.2f*th, 0, "Ok", this));
		addElem(new Button(xe + 0.4*w, y+0.1f*h, w*0.3, 1.2f*th, 1, "Cancel", this));
		focus(_input);
	}
	virtual void onButtonFn(Button* bt){
		if (_parent) _parent->onInputChange(bt->id == 0? _input : 0); _toDelete = true;
	}
	virtual void onInputChange(Input *in){if (_parent) _parent->onInputChange(in); _toDelete = true;}
	virtual bool toDelete(){return _toDelete;}
	virtual void draw() {NotifyBox::draw(); UIElemGroup::draw();}
	virtual bool handleEvents(float mouseX, float mouseY) const { return NotifyBox::handleEvents(mouseX, mouseY);}
};

struct Plot: RectangleArea
{
	const VectorX *ys;
	real  minX, maxX, minY, maxY;
	std::string desc;

	std::vector<float> xLines;

	Plot(float x, float y, float w, float h): RectangleArea(x,y,w,h),ys(NULL),minX(0),maxX(1),minY(0),maxY(1){}
	Plot* setRect(float x, float y, float w, float h){this->x=x; this->y=y; this->w=w; this->h=h; return this;}
	Plot* set(const VectorX & ys, real minY, real maxY, const char* desc = "")
	{
		this->ys = &ys;
		this->minX = ys.xStart;
		this->maxX = ys.xEnd;
		this->minY = minY;
		this->maxY = maxY;
		this->desc = desc;
		return this;
	}
	Plot* set(const VectorX & ys, real maxY, const char * desc = ""){ return set(ys, 0, maxY, desc);}
	Plot* set(const VectorX & ys, const char * desc = ""){ set(ys, 0, 1, desc); fitData(&ys); return this; }
	Plot* setMinMax(real minY, real maxY){this->minY = minY; this->maxY = maxY; return this;}
	Plot* addXLines(float x){xLines.push_back(x); return this;}
	Plot* addXLines(float x1, float x2){xLines.push_back(x1); xLines.push_back(x2); return this;}
	void fitData(const VectorX * data)
	{
		if (!data) return;
		real dMin = data->vec_min(), dMax = data->vec_max();
		if (dMin >= 1e100) dMin = 0;
		if (dMax <= -1e100) dMax = 1;
		setMinMax(dMin - 0.2*fabs(dMin), dMax + 0.2*fabs(dMax) + 1e-12);
	}
	void fitData(){fitData(ys);}
	void renderAxis(float dirX, float dirY, real min, real max); //(dirX,dirY) gives the desired direction of axis (should be unit vector)
	float colWidth(const VectorX * data){return data && data->size() > 1? w/(data->size()-1) : w;}
	void drawDataSet(const VectorX & data);
	virtual void draw();
};

struct MousePlot: Plot
{
	int mouseOver;
	Label valLbl;
	bool _dragging;
	float _lastY;

	MousePlot():Plot(0,0,0,0),mouseOver(-1),valLbl(0,0,""),_dragging(false){}
	MousePlot(float x, float y, float w, float h):Plot(x, y, w, h), mouseOver(-1),valLbl(0,0,""),_dragging(false){}
	MousePlot* findMouseOver(float x, float y)
	{
		mouseOver = -1;
		if (!handleEvents(x,y)) return this;
		if (ys==NULL) return this;
		float xInPlot = x - this->x;
		mouseOver = (int)( xInPlot/(w+1e-6) * ys->size() );
		return this;
	}

	void scale(float yMid, float scaleFactor) //yMid is in plot coords (0-1)
	{
		clamp(yMid, 0.0f, 1.0f);
		float yVal =  minY + yMid*(maxY - minY);
		minY = yVal - (yVal - minY)*scaleFactor;
		maxY = yVal - (yVal - maxY)*scaleFactor;
	}

	virtual void onMouseMove(float x, float y){
		if (_dragging)
		{
			float rangeChange = 2.0f*(maxY - minY)*(_lastY-y);
			maxY += rangeChange;
			minY += rangeChange;
			_lastY = y;
		}
		findMouseOver(x, y);
		valLbl.setPos(x + 0.01, y);
	}
	virtual void onMouseUp  (int butt, float x, float y){ if (butt == 0) _dragging = false; }
	virtual void onMouseDown(int butt, float x, float y)
	{
		if (!handleEvents(x,y)) return;
		if (butt == 0) {_dragging = true; _lastY = y;} //Left
		else if (butt == 1) fitData(); //Middle
		else if (butt == 3) scale(normalizedY(y), 2.0f/3.0f); //Mouse wheel up
		else if (butt == 4) scale(normalizedY(y), 3.0f/2.0f); //Mouse wheel down
	}

	virtual void updateLblText()
	{
		if (ys && mouseOver > -1)
		{
			valLbl.text =	to_str("x:") + to_str(ys->x(mouseOver)) + to_str("\n") +
							to_str("y:") + to_str((*ys)[mouseOver]);
		}
	}

	virtual void draw()
	{
		Plot::draw();
		if (mouseOver < 0) return;

		updateLblText();
		glColor3f(0,0,0);
		valLbl.draw();

		glColor3f(0.4f,0.4f,0.4f);
		float cw = colWidth(ys);
		glBegin(GL_LINES);
			float x1 = mouseOver*cw;
			float x2 = (mouseOver+1)*cw;
			glVertex3f(x + x1, y, 0);
			glVertex3f(x + x1, y + h, 0);

			glVertex3f(x + x2, y, 0);
			glVertex3f(x + x2, y + h, 0);

			glVertex3f(x + x1, y + h, 0);
			glVertex3f(x + x2, y + h, 0);
		glEnd();
	}
};

struct MouseMultiPlot: public MousePlot
{
	std::vector<VectorX*> _data;
	VectorX* _highlightedData;

	MouseMultiPlot(float x, float y, float w, float h):MousePlot(x, y, w, h),_highlightedData(0){}
	MouseMultiPlot* addData(VectorX* newData){_data.push_back(newData); return this;}
	MouseMultiPlot* addData(VectorX& newData){return addData(&newData);}
	void removeData(Vector * toRemove);

	virtual void onMouseMove(float x, float y){
		MousePlot::onMouseMove(x,y);

		if (!isInside(x,y)) return;
		float xInPlot = (x - this->x)/(w + 1e-6f), yInPlot = (y - this->y)/(h + 1e-6f);
		mouseOver = (int) ( xInPlot * _data[0]->size() );

		float yVal = minY + (maxY-minY)*yInPlot;

		float minDiff = 1e10;
		for (unsigned int i = 0; i < _data.size(); i++)
		{
			if (!_data[i]) continue;
			float diff = fabs(yVal - (float)_data[i]->getLinearValue(xInPlot));
			if (diff < minDiff)
			{
				_highlightedData = _data[i];
				minDiff = diff;
			}
		}
		valLbl.setPos(x,y);
	}
	virtual void draw()
	{
		static const float colors[] = {0,1,0,	0,0,1,	0.5f,0.5f,0,	0,1,1,	1,0,1,	1,0.5f,0,	0,0.5f,1,	0.5f,0,1};
		int numColors = sizeof(colors)/sizeof(float)/3;
		ys = _highlightedData? _highlightedData : (_data.size() > 0)? _data[0] : 0;

		MousePlot::draw();
		for (unsigned int i = 0; i < _data.size(); i++)
		{
			if (!_data[i]) continue;

			int colI = (i % numColors * 3);
			glColor3f(colors[colI], colors[colI+1], colors[colI+2]);
			glLineWidth(_highlightedData == _data[i]?  2.0f : 1.0f);
			drawDataSet(*_data[i]);
		}
		glLineWidth(1.0f);
	}
};

struct Tabs: public RectangleArea, ElemGroup<Button>, ButtonParent
{
	typedef ElemGroup<Button> base;
	int _selected;

	Tabs(float x, float y, float w, float h):RectangleArea(x,y,w,h),_selected(-1){}
	Tabs* setNumOfTabs(int numOfTabs){
		float buttW = w / numOfTabs;
		clearElems();
		_elems.resize(numOfTabs);
		for (int i = 0; i < numOfTabs; i++)
		{
			_elems[i] = new Button(x+buttW*i, y, buttW, h, i, "", this);
			_elems[i]->enableSwitching(true);
		}
		return this;
	}
	void selectTab(int index)
	{
		if (index == _selected || index >= (int)_elems.size()) return;
		if (_selected > -1) _elems[_selected]->switched = 0;
		_selected = index;
		if (_selected > -1) _elems[_selected]->switched = 1;
		onTabChanged();
	}
	void setTabText(int index, const std::string & text)
	{
		if (index >= 0 && index < (int)_elems.size())
			_elems[index]->text = text;
	}
	virtual void onTabChanged(){}
	virtual void onButtonFn(Button* bt){selectTab(bt->id);}
	int selected(){return _selected;}
	const std::string& selectedText()
	{
		static std::string nullStr("");
		return (_selected >= 0 && _selected < (int)_elems.size()) ? _elems[_selected]->text : nullStr;
	}
	virtual void draw() { base::draw(); }
	virtual bool handleEvents(float mouseX, float mouseY) const { return RectangleArea::handleEvents(mouseX, mouseY); }
	virtual void onMouseMove(float x, float y) { base::onMouseMove(x, y); }
	virtual bool onKeyDown(int key) { return base::onKeyDown(key);}
	virtual void onMouseDown(int butt, float x, float y) { base::onMouseDown(butt, x, y); }
	virtual void onMouseUp(int butt, float x, float y) { base::onMouseUp(butt, x, y); }
};

struct ScrollableArea: ElemGroup<RectangleArea>, RectangleArea
{
	typedef ElemGroup<RectangleArea> base;
	float _yPos, _scrollSpeed;
	Rectangle _scrollBack, _scrollAct;
	float _baseLine, _contentHeigh;

	ScrollableArea(float x, float y, float w, float h):RectangleArea(x,y,w,h),_yPos(0),_scrollSpeed(0.05f),
		_scrollBack(x+w-0.02f, y, 0.02f, h), _scrollAct(x+w-0.02f, y, 0.02f, 0.1f)
	{
		_scrollBack.setColor(0.8f,0.8f,0.8f);
		_scrollAct.setColor(0.4f,0.4f,0.4f);
	}

	void setYPos(float val){_yPos = val; clamp(_yPos, 0.0f, _contentHeigh - h);}
	void resetScroll(){calcContentHeight(); setYPos(0);}
	void changeYPos(float diff){setYPos(_yPos + diff);}

	void calcContentHeight()
	{
		float minY=0, maxY=0;
		for (int i = (int)_elems.size()-1; i>=0; i--)
		{
			float origMin = _elems[i]->y, origMax = origMin + _elems[i]->h;
			if (minY > origMin) minY = origMin;
			if (maxY < origMax) maxY = origMax;
		}
		_contentHeigh = maxY-minY;
		_baseLine = minY;
	}
	float yOffset(){return _yPos + _baseLine - y;}

	virtual void draw()
	{
		calcContentHeight();
		for (int i = (int)_elems.size()-1; i>=0; i--)
		{
			_elems[i]->y -= yOffset();
			if (_elems[i]->isCompletelyInside(*this)) _elems[i]->draw();
			_elems[i]->y += yOffset();
		}

		_scrollAct.h = h*(h/_contentHeigh); //h*%of the content that h covers
		clamp(_scrollAct.h,0.01f, h);
		float procY = _contentHeigh>h? _yPos/(_contentHeigh - h + 0.01f) : 0;
		_scrollAct.y = y + procY*(h-_scrollAct.h);
		_scrollBack.draw();
		_scrollAct.draw();
	}
	virtual void onMouseMove(float x, float y);
	virtual void onMouseUp(int butt, float x, float y){base::onMouseUp(butt, x, y + yOffset());}
	virtual void onMouseDown(int butt, float x, float y)
	{
		if (!handleEvents(x,y)) return;
		this->onMouseMove(x,y);
		base::onMouseDown(butt, x, y + yOffset());
		if (butt == 4) changeYPos(-_scrollSpeed); //Mouse wheel down
		else if (butt == 3) changeYPos(_scrollSpeed); //Mouse wheel up
	}
	virtual bool onKeyDown(int key) { return base::onKeyDown(key); }
	virtual bool handleEvents(float mouseX, float mouseY) const { return RectangleArea::handleEvents(mouseX, mouseY); }
};

struct Window: ElemGroup<UIElem>, ButtonParent
{
	typedef ElemGroup<UIElem> base;
	bool mouseButtons[5];
	int w,h;
	float mouseX, mouseY;

	Window(){w=h=0;mouseX=mouseY=0;}
	~Window(){clearElems();}
	virtual void init (int win_w, int win_h, const char* title = "Simple window");
	virtual bool handleEvents(float mouseX, float mouseY) const {return true;}
	virtual void onMouseDown(int butt, float x, float y){
		mouseButtons[butt] = true;
		base::onMouseDown(butt, x, y);
	}
	virtual void onMouseUp(int butt, float x, float y){
		mouseButtons[butt] = false;
		base::onMouseUp(butt, x, y);
	}
	virtual void onMouseMove(float x, float y){
		mouseX = x; mouseY = y;
		base::onMouseMove(x, y);
	}
	void completeRender();
	virtual void idle(){}
};

}// end of UI namespace

#endif // __UI_H__
