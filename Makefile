defaults: integral

CFLAGS = -Wall -O3  -fopenmp -lgomp

CCFG =  $(CFLAGS)
LIBS = 

integral: integral.cpp
	g++ integral.cpp diff.cpp render.cpp $(CCFG) -lglut -lGL -lGLU -o simulation

clean:
	@rm -rf simulation
