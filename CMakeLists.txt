project(BatterySim)
cmake_minimum_required(VERSION 2.8)
set(all_sources diff.cpp integral.cpp main_gui.cpp params.h solution.cpp temp.cpp ui.cpp ui.h vector.h)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

include_directories( ${OPENGL_INCLUDE_DIRS}  ${GLUT_INCLUDE_DIRS} )


set(CMAKE_C_COMPILER "g++")
set(CMAKE_CXX_COMPILER "g++")
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -fopenmp -std=c++11 -pthread -g" )

add_executable(${PROJECT_NAME} ${all_sources})
target_link_libraries(${PROJECT_NAME} ${OPENGL_LIBRARIES} ${GLUT_LIBRARY})
