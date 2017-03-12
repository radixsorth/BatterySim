#include <string.h>
#include <algorithm>
#include "ui.h"

namespace UI
{

float BackgroundGrey = 0.9f;

void RenderText(float x, float y, const char*  text, char orientation = 'e', float scale = 1.0f)
{
	scale *= 0.00015;
	float width = glutStrokeLength(GLUT_STROKE_ROMAN, (const unsigned char*)text) * scale;
	float height = glutStrokeHeight(GLUT_STROKE_ROMAN) * scale;
	if (orientation == 'w') {x -= width + 0.01f; y-=0.5f*height;}
	else if (orientation == 'e') {x += 0.01f; y -= 0.5f*height;}
	else if (orientation == 's') {x -= 0.5f*width; y-= height + 0.01f;}
	else if (orientation == 'c') {x -= 0.5f*width; y-= 0.5f*height; }

	glPushMatrix();
	glTranslatef(x,y,0);
	glScalef(scale, scale, 0);
	glutStrokeString(GLUT_STROKE_ROMAN, (const unsigned char*)text);
	glPopMatrix();
}
void RenderText(float x, float y, const std::string&  text, char orientation = 'e', float scale = 1.0f){RenderText(x, y, text.c_str(), orientation, scale);}

void RenderQuad(float x, float y, float w, float h)
{
	glBegin(GL_TRIANGLE_STRIP);
	glVertex3f(x+w, y, 0);
	glVertex3f(x+w, y+h, 0);
	glVertex3f(x, y, 0);
	glVertex3f(x, y+h, 0);
	glEnd();
}

void RenderLine(float x, float y, float w, float h)
{
	glBegin(GL_LINES);
	glVertex3f(x, y, 0);
	glVertex3f(x+w, y+h, 0);
	glEnd();
}

void ResetView()
{
	glLoadIdentity();
	//Move window from <-1,1>x<-1,1> to <0,1>x<0,1>
	glTranslatef(-1,-1,0); //Coordinate change
	glScalef(2, 2, 1);     //Scale change
}

Window *GWindow = NULL;

void mousePress(int button, int state, int x, int y){
	if (!GWindow) return;
	float mx = (1.0f*x)/glutGet(GLUT_WINDOW_WIDTH);
	float my = 1.0f - (1.0f*y)/glutGet(GLUT_WINDOW_HEIGHT);
	if (state == GLUT_UP) GWindow->onMouseUp(button, mx, my);
	else GWindow->onMouseDown(button, mx, my);
}
void mouseMove(int x, int y){
	float mx = (1.0f*x)/glutGet(GLUT_WINDOW_WIDTH);
	float my = 1.0f - (1.0f*y)/glutGet(GLUT_WINDOW_HEIGHT);
	if (GWindow) GWindow->onMouseMove(mx, my);
}
void keyboardS(int key, int x, int y){ if (GWindow) GWindow->onKeyDown(key+1000);}
void keyboard(unsigned char key, int x, int y){ if (GWindow) GWindow->onKeyDown((int)key);}
void renderF(){if (GWindow) GWindow->completeRender();}
void idleF(){if (GWindow) GWindow->idle();}

void Window::init(int win_w, int win_h, const char* title)
{
	GWindow = this;
	w = win_w; h = win_h;
	glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);	//Chceme pouzivat RGBA model dva video buffery a hloubkovy buffer (to je pro 3D veci)
	glutInitWindowPosition(100,100);	//Nastavi pozici okna
	glutInitWindowSize(win_w, win_h);		//Nastavi velikost okna
	glutCreateWindow(title);	//Nastavi nazev okna
	glutIdleFunc(idleF);			//Nastavi funkci, ktera se pousti, kdyz se neni co delat
	glutPassiveMotionFunc(mouseMove);
	glutMotionFunc(mouseMove);
	glutMouseFunc(mousePress);
	glutKeyboardFunc(keyboard);
	glutSpecialFunc(keyboardS);
	glutDisplayFunc(renderF);
	glutMainLoop();
}

void Window::completeRender(){
	glClearColor(BackgroundGrey, BackgroundGrey, BackgroundGrey, 1);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);	//Vymaze obrazovku
	ResetView();
	glColor3f(0,0,0);
	draw();
	glutSwapBuffers();
}

void Line::draw()
{
	glColor3f(r, g, b);
	RenderLine(x,y,w,h);
}

void Label::draw(){	RenderText(x, y, text.c_str(), 'e', textSize);}
void Rectangle::draw()
{
	glColor3f(r, g, b);
	RenderQuad(x, y, w, h);

	if (drawBorders)
	{
		glColor3f(0,0,0);
		glBegin(GL_LINES);
		glVertex3f(x, y, 0);
		glVertex3f(x+w, y, 0);

		glVertex3f(x+w, y, 0);
		glVertex3f(x+w, y+h, 0);

		glVertex3f(x+w, y+h, 0);
		glVertex3f(x, y+h, 0);

		glVertex3f(x, y+h, 0);
		glVertex3f(x, y, 0);
		glEnd();
	}
}
void Button::draw()
{
	if (mouseOver) setColor(0.75f,0.75f,0.75f);
	else if (switched==1) setColor(0.65f, 0.65f, 0.65f);
	else setColor(0.85f,0.85f,0.85f);
	Rectangle::draw();
	glColor3f(0,0,0);
	RenderText(x, y+0.5f*h, text.c_str(), 'e');
}

void Plot::renderAxis(float dirX, float dirY, real min, real max) //(dirX,dirY) gives the desired direction of axis (should be unit vector)
{
	dirX *= w; dirY *= h;
	const float axisPointSize = 0.01f;
	//The axis itself
	glBegin(GL_LINES);
	glVertex3f(x,y,0);
	glVertex3f(x+dirX,y+dirY,0);
	glEnd();

	//Labels on the axis
	const int num = 11;
	for (int i = 0; i < num; i++)
	{
		float perc = i/(float)(num-1.0f);
		glBegin(GL_LINES);
		glVertex3f(x + perc*dirX - dirY*axisPointSize, y + perc*dirY + dirX*axisPointSize, 0);
		glVertex3f(x + perc*dirX + dirY*axisPointSize, y + perc*dirY - dirX*axisPointSize, 0);
		glEnd();
		double val = (min + (max-min)*perc);
		RenderText(x + perc*dirX, y + perc*dirY, to_str(val), (dirX > dirY)? 's' : 'w', 0.5f);
	}
}

void Plot::findMinMaxY(real &minY, real &maxY)
{
	minY = this->minY, maxY = this->maxY;
	if (autoScale)
	{
		minY = ys->vec_min(); maxY = ys->vec_max();
		real part = maxY !=0? 0.1*maxY : 1;
		minY -= part;
		maxY += part;
		if (this->minY == 0) {minY = 0; maxY += part;}
	}
	else
	{
		real mid = 0.5*(this->minY + this->maxY);
		minY = (this->minY != 0)? mid - (mid-this->minY)*scaleY : 0;
		maxY = mid + (this->maxY-mid)*scaleY;
	}
}

void Plot::drawDataSet(const VectorX & data)
{
	real minY, maxY, diffY, cw = colWidth();
	findMinMaxY(minY, maxY);
	diffY = (maxY-minY)/h;

	glBegin(GL_LINES);
	for (int i = 1; i < data.N(); i++)
	{
		float x1 = x + (i-1)*cw, y1 = y + (data[i-1]-minY)/diffY;
		float x2 = x + i*cw, y2 = y + (data[i]-minY)/diffY;

		if (!isInside(x1,y1) || !isInside(x2,y2)) continue;
		glVertex3f(x1, y1, 0);
		glVertex3f(x2, y2, 0);
	}
	glEnd();
}

void Plot::draw()
{
	if (!ys) throw "Plot doesn't have any data";

	real minX = ys->xStart, maxX = ys->xEnd;
	real minY, maxY;
	findMinMaxY(minY, maxY);
	if (minX==maxX) maxX = minX + 1;
	real diffX = (maxX-minX)/w, diffY = (maxY-minY)/h;
	if (diffX == 0 || diffY == 0) throw "Plot range can't be 0";

	glColor3f(1,1,1);
	RenderQuad(x, y, w, h);

	glColor3f(0,0,0);
	if (!desc.empty()) RenderText(x, y + h - 0.01, desc, 'e');
	renderAxis(1, 0, minX, maxX);
	renderAxis(0, 1, minY, maxY);

	glBegin(GL_LINES);
	for (unsigned int i = 0; i < xLines.size(); i++)
	{
		float lineX = x +(xLines[i] - minX)/diffX;
		glVertex3f(lineX, y, 0);
		glVertex3f(lineX, y + h, 0);
	}
	glEnd();

	glColor3f(1,0,0);
	drawDataSet(*ys);
}

void MouseMultiPlot::removeData(Vector * toRemove){
	_data.erase(std::remove(_data.begin(), _data.end(), toRemove));
}

void ScrollableArea::onMouseMove(float x, float y)
{
	base::onMouseMove(x, y + yOffset());
	if (GWindow->mouseButtons[0])
	{
		if (!_scrollBack.handleEvents(x,y)) return;
		float procY = (y - this->y - _scrollAct.h/2)/(h - _scrollAct.h);
		clamp(procY, 0.0f, 1.0f);
		setYPos(procY*(_contentHeigh-h));
	}
}

} //namespace UI
