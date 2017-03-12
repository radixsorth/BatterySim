SOURCES = solution.cpp integral.cpp diff.cpp temp.cpp
CFLAGS = -Wall -g  -fopenmp -lgomp -std=c++11 -Wno-strict-overflow
LIBS = -lglut -lGL -lGLU

all: gui console

gui:
	g++ main_gui.cpp  ui.cpp $(SOURCES) $(CFLAGS) $(LIBS) -o battery_sim_gui
console:
	g++ main_console.cpp $(SOURCES) $(CFLAGS) -o battery_sim_console
clean:
	@rm -rf battery_sim_console battery_sim_gui
