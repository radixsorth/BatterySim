#ifndef __UI_H__
#define __UI_H__
#include <vector>
#include <string>
#include <sstream>
#include <GL/freeglut.h>
#include "vector.h"

template <class T> std::string to_str(T x){std::stringstream ss; ss << x; return ss.str();}
template <const char *> std::string to_str(const char * str){return std::string(str);}

namespace UI
{

struct UIElem
{
	virtual void draw()=0;
	virtual bool handleEvents(float mouseX, float mouseY) const {return false;}
	virtual void onMouseMove(float x, float y){}
	virtual void onKeyDown  (int key){}
	virtual void onMouseDown(int butt, float x, float y){}
	virtual void onMouseUp  (int butt, float x, float y){}
	virtual ~UIElem(){}
};

struct RectangleArea: virtual public UIElem
{
	float x,y,w,h;
	RectangleArea(float x, float y, float w, float h):x(x),y(y),w(w),h(h){}
	bool isCompletelyInside(const RectangleArea & parent)
	{
		return (x >= parent.x && x+w <= parent.x+parent.w && y >= parent.y && y+h <= parent.y+parent.h);
	}
	virtual bool handleEvents(float mouseX, float mouseY) const
	{
		return (mouseX >= x && mouseX < x+w && mouseY >= y && mouseY < y+h);
	}
};

struct Rectangle: RectangleArea
{

	float r,g,b;
	Rectangle(float x, float y, float w, float h):RectangleArea(x,y,w,h),r(0.5),g(0.5),b(0.5){}
	void setColor(float r, float g, float b){this->r=r; this->g=g, this->b=b;}
	virtual void draw();
};

struct Label: virtual public UIElem
{
	float x, y;
	float textSize;
	std::string text;

	Label(float x, float y, const std::string & text, float textSize = 1.0f)
	{
		this->x = x; this->y = y; this->text = text; this->textSize = textSize;
	}
	virtual void draw();
};

struct Plot: RectangleArea
{
	const Vector *xs, *ys;
	real minX, maxX, minY, maxY;
	float scaleY;
	bool autoScale;
	std::string desc;

	std::vector<float> xLines;

	Plot(float x, float y, float w, float h): RectangleArea(x,y,w,h),xs(NULL),ys(NULL),scaleY(1),autoScale(false){}
	Plot* setRect(float x, float y, float w, float h){this->x=x; this->y=y; this->w=w; this->h=h; return this;}
	Plot* set(const Vector & xs, const Vector & ys, real minX, real maxX, real minY, real maxY, const char* desc = "")
	{
		this->xs = &xs; this->ys = &ys;
		this->minX = minX; this->maxX = maxX; this->minY = minY; this->maxY = maxY;
		this->desc = desc;
		return this;
	}
	Plot* set(const Vector & xs, const Vector & ys, real maxX, real maxY, const char * desc = ""){
		return set(xs, ys, 0, maxX, 0, maxY, desc);
	}
	Plot* addXLines(float x){xLines.push_back(x); return this;}
	Plot* addXLines(float x1, float x2){xLines.push_back(x1); xLines.push_back(x2); return this;}
	void renderAxis(float dirX, float dirY, real min, real max); //(dirX,dirY) gives the desired direction of axis (should be unit vector)

	virtual void draw();
};

struct MousePlot: Plot
{
	int mouseOver;
	Label valLbl;

	MousePlot():Plot(0,0,0,0),mouseOver(-1),valLbl(0,0,""){}
	MousePlot(float x, float y, float w, float h):Plot(x, y, w, h), mouseOver(-1),valLbl(0,0,""){}
	MousePlot* findMouseOver(float x, float y)
	{
		mouseOver = -1;
		if (!handleEvents(x,y)) return this;
		if (xs==NULL || ys==NULL) return this;
		float xInPlot = x - this->x;
		const Vector &rxs = *xs;
		real diffX = (maxX-minX)/w;
		for (mouseOver = 0; mouseOver < rxs.size() - 1; mouseOver++)
		{
			if (rxs[mouseOver] > maxX) break;
			float x1 = (rxs[mouseOver+1]-minX)/diffX;
			if (xInPlot < x1) break;
		}
		valLbl = Label(x, y, to_str((*ys)[mouseOver]));
		return this;
	}

	virtual void onMouseMove(float x, float y){ findMouseOver(x,y); }
	virtual void onMouseDown(int butt, float x, float y)
	{
		if (!handleEvents(x,y)) return;
		if (butt == 4) scaleY *=2; //Mouse wheel down
		else if (butt == 3) scaleY /= 2; //Mouse wheel up
		else if (butt == 1) autoScale = !autoScale;
	}

	virtual void draw()
	{
		Plot::draw();
		if (mouseOver < 0) return;

		glColor3f(0,0,0);
		valLbl.text = to_str((*ys)[mouseOver]);
		valLbl.draw();
		glColor3f(0.4f,0.4f,0.4f);
		const Vector &rxs = *xs;
		real diffX = (maxX-minX)/w;
		glBegin(GL_LINES);
			float x1 = (rxs[mouseOver]-minX)/diffX;
			float x2 = (mouseOver + 1 < rxs.size())? (rxs[mouseOver+1]-minX)/diffX : x1 + 1.0/diffX;
			glVertex3f(x + x1, y, 0);
			glVertex3f(x + x1, y + h, 0);

			glVertex3f(x + x2, y, 0);
			glVertex3f(x + x2, y + h, 0);

			glVertex3f(x + x1, y + h, 0);
			glVertex3f(x + x2, y + h, 0);
		glEnd();
	}
};

struct Button;
struct ButtonParent
{
	virtual void onButtonFn(Button* bt){}
};

struct Button: Rectangle
{
	int id;
	std::string text;
	bool mouseOver;
	ButtonParent * parent;

	Button(float x, float y, float w, float h, int id, const std::string & text, ButtonParent * parent = 0):
		Rectangle(x, y, w, h), id(id), text(text), mouseOver(false), parent(parent){}
	virtual void onMouseDown(int butt, float x, float y)
	{
		if (!handleEvents(x,y)) return;
		if (butt == 0 && parent) parent->onButtonFn(this);
	}
	virtual void onMouseMove(float x, float y){ mouseOver = handleEvents(x,y); }
	virtual void draw();
};

struct ConfirmWindow: Rectangle
{
	float x,y,w,h;

};

template<class T> struct ElemGroup: virtual public UIElem
{
	std::vector<T*> _elems;

	template <class T_UIElem> T_UIElem* addElem(T_UIElem *el){_elems.push_back(el); return el;}
	void clearElems(){for (int i = (int)_elems.size()-1; i>=0; i--) delete _elems[i]; _elems.clear();}

	virtual void onMouseDown(int butt, float x, float y){
		for (int i = (int)_elems.size()-1; i>=0; i--) _elems[i]->onMouseDown(butt, x, y);
	}
	virtual void onMouseUp(int butt, float x, float y){for (int i = (int)_elems.size()-1; i>=0; i--) _elems[i]->onMouseUp(butt, x, y);}
	virtual void onMouseMove(float x, float y){
		for (int i = (int)_elems.size()-1; i>=0; i--)
			_elems[i]->onMouseMove(x, y);
	}
	virtual void draw(){for (int i = (int)_elems.size()-1; i>=0; i--) _elems[i]->draw();}
};

struct ScrollableArea: ElemGroup<RectangleArea>, RectangleArea
{
	float _yPos, _scrollSpeed;
	Rectangle _scrollBack, _scrollAct;
	float _baseLine, _contentHeigh;

	ScrollableArea(float x, float y, float w, float h):RectangleArea(x,y,w,h),_yPos(0),_scrollSpeed(0.01f),
		_scrollBack(x+w-0.02f, y, 0.02f, h), _scrollAct(x+w-0.02f, y, 0.02f, 0.1)
	{
		_scrollAct.setColor(0,0,0);
	}

	void setYPos(float val){_yPos = val; clamp(_yPos, 0.0f, _contentHeigh - h);}
	void resetScroll(){calcContentHeight(); setYPos(_contentHeigh - h);}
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
		_contentHeigh = maxY-minY + 0.01f;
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
		float procY = _contentHeigh>h? _yPos/(_contentHeigh - h) : 0;
		_scrollAct.y = y + procY*(h-_scrollAct.h);
		_scrollBack.draw();
		_scrollAct.draw();
	}
	virtual void onMouseDown(int butt, float x, float y)
	{
		if (!handleEvents(x,y)) return;
		onMouseMove(x,y);
		ElemGroup::onMouseDown(butt, x, y + yOffset());
		if (butt == 4) changeYPos(-_scrollSpeed); //Mouse wheel down
		else if (butt == 3) changeYPos(_scrollSpeed); //Mouse wheel up
	}
	virtual void onMouseUp(int butt, float x, float y){ElemGroup::onMouseUp(butt, x, y + yOffset());}
	virtual void onMouseMove(float x, float y);
};

struct Window: ElemGroup<UIElem>, ButtonParent
{
	bool mouseButtons[5];
	int w,h;
	float mouseX, mouseY;
	std::vector<UIElem*> _elems;

	Window(){w=h=0;mouseX=mouseY=0;}
	~Window(){clearElems();}
	virtual void init (int win_w, int win_h, const char* title = "Simple window");
	virtual bool handleEvents(float mouseX, float mouseY) const {return true;}
	virtual void onMouseDown(int butt, float x, float y){
		mouseButtons[butt] = true;
		ElemGroup::onMouseDown(butt, x, y);
	}
	virtual void onMouseUp(int butt, float x, float y){
		mouseButtons[butt] = false;
		ElemGroup::onMouseUp(butt, x, y);
	}
	virtual void onMouseMove(float x, float y){
		mouseX = x; mouseY = y;
		ElemGroup::onMouseMove(x, y);
	}
	void completeRender();
	virtual void idle(){}
};

}// end of UI namespace

#endif // __UI_H__
