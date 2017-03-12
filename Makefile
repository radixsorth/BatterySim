CFLAGS = -Wall -O3  -fopenmp -lgomp -std=c++11

CCFG =  $(CFLAGS)
LIBS = -lglut -lGL -lGLU

all:
	g++ main.cpp solution.cpp integral.cpp diff.cpp ui.cpp  temp.cpp $(CCFG) $(LIBS) -o simulation

clean:
	@rm -rf simulation
