#include <stdio.h>
#include <string.h>
#include <GL/glut.h>
#include "solution.h"
using namespace std;

struct GUI
{
	int actState;
	float mouseX, mouseY;
	float actScaleX, actScaleY;
	bool running;
	
	GUI(){actState = 0; mouseX = mouseY = 0; actScaleX = actScaleY = 1; running = true;}
	
	float letterWidth (){return 10.0f / glutGet(GLUT_WINDOW_WIDTH) / actScaleX;}
	float letterHeight(){return 15.0f / glutGet(GLUT_WINDOW_HEIGHT)/ actScaleY;}
};

GUI Gui;


void mouseMotion(int x, int y)
{
   Gui.mouseX = (1.0f*x)/glutGet(GLUT_WINDOW_WIDTH);
   Gui.mouseY = (1.0f*y)/glutGet(GLUT_WINDOW_HEIGHT);
}

void keyboardFunc(unsigned char key, int x, int y)
{
	if (key == ' ') Gui.running = !Gui.running;
	if (key == 'c') Gui.actState = 0;
	if (key == 'p') Gui.actState = 1;
}

void renderText(float x, float y, const char*  text, char orientation = 'w')
{	
    size_t len = strlen(text);
	if (orientation == 'w') x -= len*Gui.letterWidth() + 0.01f;
	else if (orientation == 's') {x -= 0.5f*len*Gui.letterWidth();  y-= Gui.letterHeight() +0.01f;}
    glRasterPos2f(x, y);
	for (size_t i = 0; i < len; i++) {
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_10, text[i]);
    }
}
void renderNumber(float x, float y, double val, char orientation = 'w')
{
	static char buff[100];
	sprintf(buff, " %3e", val);
	renderText(x, y, buff, orientation);
}

const float axisPointSize = 0.02f;
void renderXAxis(real minX, real maxX)
{
    //The axis itself
    glBegin(GL_LINES);
    glVertex3f(0,0,0);
    glVertex3f(1,0,0);
    glEnd();
    //Labels on the axis
    const int num = 11;
    for (int i = 0; i < num; i++)
    {
        float x = i/(float)(num-1.0f);
        glBegin(GL_LINES);
        glVertex3f(x, axisPointSize,0);
        glVertex3f(x,-axisPointSize,0);
        glEnd();
        double val = (minX + (maxX-minX)*x);
        renderNumber(x, 0, val, 's');
    }
}

void renderYAxis(real minY, real maxY)
{
    //The axis itself
    glBegin(GL_LINES);
    glVertex3f(0,0,0);
    glVertex3f(0,1,0);
    glEnd();
    //Labels on the axis
    const int num = 11;
    for (int i = 0; i < num; i++)
    {
        float y = i/(float)(num-1.0f);
        glBegin(GL_LINES);
        glVertex3f(-axisPointSize, y, 0);
        glVertex3f( axisPointSize, y, 0);
        glEnd();
        double val = (minY + (maxY-minY)*y);
        renderNumber(0, y - 0.01f, val);
    }
}

void createSubFigure(float x, float y, float w, float h)
{
    glLoadIdentity();
    //Move window from <-1,1>x<-1,1> to <0,1>x<0,1>
    glTranslatef(-1,-1,0); //Coordinate change
    glScalef(2, 2, 1);     //Scale change
    //Now transform so that the <0,1>x<0,1> window starts in (x,y) and has size w*h
	glTranslatef(x, y, 0);
    glScalef(w, h, 1.0f);
	Gui.actScaleX = 2*w;
	Gui.actScaleY = 2*h;
}

void renderQuadOutline(float x, float y, float w, float h)
{
	glBegin(GL_LINES);
	glVertex3f(x, y, 0); glVertex3f(x+w, y, 0);
	glVertex3f(x+w, y, 0); glVertex3f(x+w, y+h, 0);
	glVertex3f(x+w, y+h, 0); glVertex3f(x, y+h, 0);
	glVertex3f(x, y+h, 0); glVertex3f(x, y, 0);
	glEnd();
}

void renderPlot(const Vector & xs, const Vector & ys, real minX, real maxX, real minY, real maxY)
{
	glColor3f(0,0,0);
	renderXAxis(minX, maxX);
	renderYAxis(minY, maxY);

	real diffX = maxX-minX, diffY = maxY-minY;
	glColor3f(1,0,0);
	glBegin(GL_LINES);
	for (int i = 1; i < xs.N(); i++)
	{
		float x1 = (xs[i-1]-minX)/diffX, y1 = (ys[i-1]-minY)/diffY;
		float x2 = (xs[i]-minX)/diffX, y2 = (ys[i]-minY)/diffY;
		glVertex3f(x1, y1, 0);
		glVertex3f(x2, y2, 0);
		//printf("%f	%f	-- 	%f	%f\n", x1, y1, x2, y2);
	}
	glEnd();
}
void renderPlot(const Vector & xs, const Vector & ys, real maxX, real maxY){renderPlot(xs, ys, 0, maxX, 0, maxY);}

void renderScene(void)	//Draw result to window, pure OpenGL
{
	glClearColor(0.95, 0.95, 0.95, 1);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);	//Vymaze obrazovku
	glLoadIdentity();					//Vymaze predchozi transformace
	Gui.actScaleX = Gui.actScaleY = 1;
	
	glRasterPos2f(0,0);
	glColor3f(0,0,0);
	static char buff[100];
	sprintf(buff, "Simulation time: %lf", sol.t);
	renderText(-0.0, 0.95, buff);
	
	real invN = 1.0/(sol.ce.N()-1);
	int selElemIndex = (Gui.mouseX-0.1f-0.5*invN)/0.8f * sol.ce.N();
	const Vector * selElem = NULL;
	
	if (Gui.actState == 0) //Show electrolyte concentration profile
	{
		createSubFigure(0.1f, 0.55f, 0.8f, 0.4f);
		renderPlot(sol.xsL, sol.ce, L, 1300);
		
		//Draw lines between positive el., separator, and negative el.
		glBegin(GL_LINES);
		glColor3f(0,1,0);
		glVertex3f(iB*invN, 0,	0);
		glVertex3f(iB*invN,	1,	0);
		glVertex3f(iC*invN, 0,	0);
		glVertex3f(iC*invN,	1,	0);
		glEnd();
	
		if (selElemIndex >= 0  && selElemIndex < iB) selElem = &sol.cs1[selElemIndex];
		if (selElemIndex >= iC && selElemIndex < N ) selElem = &sol.cs3[selElemIndex-iC] ;
	}
	else if (Gui.actState == 1) //Show J1 and J3
	{
		real range = 2e-9;
		createSubFigure(0.1f, 0.55f, 0.35f, 0.4f);
		renderPlot(sol.xs1, sol.J1, xA, xB, -range, range);
		createSubFigure(0.55f, 0.55f, 0.35f, 0.4f);
		renderPlot(sol.xs3, sol.J3, xC, xD, -range, range);
	}
        
	if (selElem) //Show selected solid phase element
	{
		glColor3f(0.4f,0.4f,0.4f);
		renderQuadOutline(selElemIndex*invN, 0, invN, 1);
		createSubFigure(0.1f, 0.1f, 0.8f, 0.4f);
		renderPlot(sol.xsSolid, *selElem, selElemIndex<iB? R1s : R3s, csmax1);
	}
	else //Show j1 and j3
	{
		real scale = 2e-3;
		createSubFigure(0.1f, 0.1f, 0.35f, 0.4f);
		renderPlot(sol.xs1, sol.j1, xA, xB, -scale, scale);
		createSubFigure(0.55f, 0.1f, 0.35f, 0.4f);
		renderPlot(sol.xs3, sol.j3, xC, xD, -scale, scale);
	}
	
	glutSwapBuffers();	//Put everything on screen
}

void stepFunc() //Main program cycle
{
	if (Gui.running)
		for (int i = 0; i < 5; i++) sol.step();
	glutPostRedisplay();	//Redraw
}

int main(int argc, char **argv)
{	
	glutInit(&argc, argv);	//Inicializuje glut
	glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);	//Chceme pouzivat RGBA model dva video buffery a hloubkovy buffer (to je pro 3D veci)
	glutInitWindowPosition(100,100);	//Nastavi pozici okna
	int winSize = 500;
	glutInitWindowSize(winSize,winSize);		//Nastavi velikost okna
	glutCreateWindow("Battery simulator");	//Nastavi nazev okna
	glutIdleFunc(stepFunc);			//Nastavi funkci, ktera se pousti, kdyz se neni co delat
	glutPassiveMotionFunc(mouseMotion);
	glutKeyboardFunc(keyboardFunc);
	glutDisplayFunc(renderScene);	//Nastavi fuknci, ktera se bude starat o vykreslovani
	glutMainLoop();
	return 0;
} 
