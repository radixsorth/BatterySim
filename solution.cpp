#define SOLUTION_CPP
#include <string>
#include <sstream>
#include <fstream>
#include <stdlib.h>
#include <algorithm>
#include <iostream>
#include <ctime>
#include <sstream>
#include <stdarg.h>
#include <dirent.h>
#include <string.h>
#include "solution.h"

template <class T> std::string to_str(const T& x)
{
	std::stringstream ss;
	ss << x;
	return ss.str();
}

void ClearFolder(const char* path)
{
	DIR *theFolder = opendir(path);
	struct dirent *next_file;
	char filepath[256];

	while ( (next_file = readdir(theFolder)) != NULL )
	{
		if (0==strcmp(next_file->d_name, ".") || 0==strcmp(next_file->d_name, ".."))
			continue;
		sprintf(filepath, "%s/%s", path, next_file->d_name);
		remove(filepath);
	}
	closedir(theFolder);
}

std::string GetTimeString()
{
	std::time_t t = std::time(0);   // get time now
	struct tm * now = localtime( & t );
	std::stringstream res;
	res << (now->tm_year + 1900) << '-'
		 << (now->tm_mon + 1) << '-'
		 <<  now->tm_mday << " "
		 << now->tm_hour << ":" << now->tm_min << ":" << now->tm_sec << " "
		 << "(" << to_str(sol.t) << ")";
	return res.str();
}

static bool SkipWord(const char * & str, const char * word)
{
	const char * aux=str;
	while(*aux!=0 && *word!=0 && *aux==*word) {aux++; word++;}
	if (*word!=0) return false;
	str = aux;
	return true;
}

void Log(const char* str, ...)
{
	std::stringstream res;
	res << GetTimeString() << " ";

	va_list args;
	va_start(args, str);
	while (*str != '\0') {
		if (SkipWord(str, "%d")) {
			int i = va_arg(args, int);
			res << i;
		} else if (SkipWord(str, "%c")) {
			// note automatic conversion to integral type
			int c = va_arg(args, int);
			std::cout << static_cast<char>(c) << '\n';
		} else if (SkipWord(str, "%f") || SkipWord(str, "%e")) {
			float f = va_arg(args, double);
			res << f;
		} else if (SkipWord(str, "%lf") || SkipWord(str, "%le")) {
			double d = va_arg(args, double);
			res << d;
		}else {
			res << *str;
			++str;
		}
	}
	va_end(args);

	std::ofstream file("res/log.txt", std::ofstream::out | std::ofstream::app);
	if (file.is_open()) file << res.str() << std::endl;
	file.close();
	std::cout << res.str() << std::endl;
}

Solution sol(N);
double Iapp = 0;
int ChargingPhase = StartChargingPhase;

double c_el(int i){return std::max(1.0, sol.ce.get(i));}
double t_el(int i){return sol.T;} //Integral solver isn't able to comply with T(x) so pretend that it is constant
double SOC(){return sol.SOC();}
double Voltage(){return sol.voltage();}
void SetSolverParams(double time_delta, double damping, int diff_steps_to_potential)
{
	sol.dt = time_delta;
	sol.Vlada_damping = damping;
	sol.DiffStepsToPotential = diff_steps_to_potential;
}

double partLinearFunc(double* xs, double* ys, int n, double x)
{
	if (x <= xs[0])
		return ys[0];

	int i = 0;
	while (i < n && x > xs[i]) i++;

	if (i >= n)
		return ys[n-1];

	double dy = ys[i] - ys[i-1];
	double dx = xs[i] - xs[i-1];
	double l = (x - xs[i - 1]);
	double res = ys[i - 1] + dy*l/dx;
	//printf("%lf %lf\n", x, res);
	return res;
}

double U(int i, bool debug)
{
	if (IsPositiveEl(i))
	{
		int ii = i; //Local S1 index is same as the global one
		double theta=sol.csR1[ii]/csmax1;
		if (!usePiecewiseLinearU1)
		{
			double res = (-4.875 + 5.839*theta - 1.507*theta*theta*theta + 0.531 * theta*theta*theta*theta*theta)/(theta - 1.005);  	// Dao
			return res;
		}
		else
		{
			double xs[] = {0.0, 0.05, 0.25, 0.3, 0.6, 0.9, 1};
			double ys[] = {4.0, 3.45, 3.44, 3.4, 3.4, 3.3, 2.4};

			int n = sizeof(xs)/sizeof(double);
			return partLinearFunc(xs, ys, n, theta);
		}
	}
	else if (IsNegativeEl(i))
	{
		int ii = i - iC;  //Must first calculate local S3 index!
		double theta=sol.csR3[ii]/csmax3;
		if (debug) printf("U(%d): theta %e cs %e csmax3 %e\n",i, theta, sol.csR3[ii], csmax3);
		return 0.15 - 0.10*theta + 0.00778/theta;   // Dao
	}
	return 0;
}

/*void Solution::loadIAppCycle(const char * filename)
{
	std::ifstream infile(filename);
	if (!infile.is_open()) return;
	_iAppCycleTime.clear();
	_iAppCycleVal.clear();
	for (std::string line; std::getline(infile, line);)
	{
		if (line.empty()) continue;
		if (line.size() > 1 && line[0] == '#') continue;
		std::istringstream iss(line);
		double time, value;
		if (!(iss >> value >> time)) continue;
		_iAppCycleTime.push(time);
		_iAppCycleVal.push(value);
	}
	_IappRemainingTime = 0;
}*/

void SaveLoad(Vector & vec, std::string path, bool save)
{
	if (save) vec.save(path.c_str(),0, vec.size()-1);
	else vec.load(path.c_str(), NULL, NULL);
}
void SaveLoad(VectorX & vec, std::string path, bool save)
{
	if (save) vec.save(path.c_str());
	else vec.load(path.c_str());
}

void DataVector::dataSaveLoad(const char * dirPath, bool save)
{
	std::string path = dirPath;
	SaveLoad(ce, path+"/ce.txt", save);
	SaveLoad(te, path+"/te.txt", save);
	//Save J1,J2,J3,Q1,Q3,j1,j3,phis1,phis3,phie1,phie2, phie3, phie, eta1, eta3;
	SaveLoad(Je, path + "/Je.txt", save);
	SaveLoad(J1, path + "/J1.txt", save);
	SaveLoad(J2, path + "/J2.txt", save);
	SaveLoad(J3, path + "/J3.txt", save);
	SaveLoad(Q1, path + "/Q1.txt", save);
	SaveLoad(Q3, path + "/Q3.txt", save);
	SaveLoad(j1, path + "/j_1.txt", save);
	SaveLoad(j3, path + "/j_3.txt", save);
	SaveLoad(phis1, path + "/phis1.txt", save);
	SaveLoad(phis3, path + "/phis3.txt", save);
	SaveLoad(phie1, path + "/phie1.txt", save);
	SaveLoad(phie2, path + "/phie2.txt", save);
	SaveLoad(phie3, path + "/phie3.txt", save);
	SaveLoad(phie, path + "/phie.txt", save);
	SaveLoad(eta1, path + "/eta1.txt", save);
	SaveLoad(eta3, path + "/eta3.txt", save);
	SaveLoad(PFilm3, path + "/PFilm3.txt", save);
	SaveLoad(js3, path + "/Js3.txt", save);

	for (unsigned int i = 0; i < cs1.size(); i++)
		SaveLoad(cs1[i], path + "/cs1_" + to_str(i) + ".txt", save);
	for (unsigned int i = 0; i < cs3.size(); i++)
		SaveLoad(cs3[i], path + "/cs3_" + to_str(i) + ".txt", save);
}

void Solution::dataSaveLoad(const char * dirPath, bool save)
{
	std::string path = dirPath;
	if (save && system((std::string(MK_DIR_CMD) + path).c_str()) !=0) {printf("Some error in mkdir encountered\n"); return;}
	static Vector params(5);
	params[0] = t; params[1] = Iapp; params[3] = ChargingPhase; params[4] = _useIappCycle? 1 : 0;

	SaveLoad(params, path+"/params.txt", save);

	DataVector::dataSaveLoad(dirPath, save);
	if (save) CopyFile(AuxUHistoryFilePath, (path + "/u_hist.txt").c_str());
	else CopyFile((path + "/u_hist.txt").c_str(), AuxUHistoryFilePath);

	N = ce.N();
	t = params[0]; Iapp = params[1]; ChargingPhase = params[3]; _useIappCycle = params[4] > 0.5f? true : false;
	lastSave = (int) t;
	if (!save) SetCurrentIapp(t);
}

void Solution::save()
{
	std::string path = to_str(SaveDir) + SLASH "time_" + to_str(t);
	dataSaveLoad(path.c_str(), true);
	AddLine(ExportDir "/teInTime.txt", t, te[0], te.get(-1), te.vec_avg());

	for (unsigned int i = 0; i < _onSaveEH.size(); i++) _onSaveEH[i]->onSave(t, path.c_str());
}

void Solution::load(const char * path)
{
	dataSaveLoad(path, false);
	lastSave = (int) t;
	ce_aux.copy(ce);
	te_aux.copy(te);
	T = te.vec_avg();
	copyCStoCSR();
	for (unsigned int i = 0; i < _onSaveEH.size(); i++) _onSaveEH[i]->onLoad(t, path);
}

void Solution::saveScalars()
{
	int floorTime = (double) ((int) t);
	if (system(MK_DIR_CMD AuxDir) !=0) printf("Some error in 'mkdir res' encountered\n");

	double liIons1 = numLiIons1(), liIons3 = numLiIons3(), liIonsE = ce.vec_sum(), liIons = liIons1 + liIons3 + liIonsE;

	AddLine(AuxUHistoryFilePath, floorTime, voltage());
	AddLine(AuxDir "/SOC.txt", floorTime, SOC());
	AddLine(AuxDir "/liIons1.txt", floorTime, liIons1);
	AddLine(AuxDir "/liIons3.txt", floorTime, liIons3);
	AddLine(AuxDir "/liIonsE.txt", floorTime, liIonsE);
	AddLine(AuxDir "/liIons.txt", floorTime, liIons);
	AddLine(AuxDir "/PFilmSum.txt", floorTime, PFilm3.vec_sum());
	AddLine(AuxDir "/PFilmAvg.txt", floorTime, PFilm3.vec_avg());
	AddLine(AuxDir "/JR1.txt", floorTime, J1.get(-1));
	AddLine(AuxDir "/JR3.txt", floorTime, J3.get(-1));
}

void Solution::dump()
{
	backUp[(actBackUP + 0) % 3].clone(*this);

	this->clone(backUp[(actBackUP + 2) % 3]);
	dataSaveLoad("saves/dumpLast", true);
	this->clone(backUp[(actBackUP + 1) % 3]);
	dataSaveLoad("saves/dump2", true);

	this->clone(backUp[(actBackUP + 0) % 3]);
}

void Solution::parseParams(int argc, char **argv)
{
	for (int i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			if (argv[i][1] == 's') saveAfter = atoi(argv[i+1]);
			else {printf("Unknow parameter %s\n", argv[i]); continue;}
			i++;
		}
		else load(argv[i]);
	}
}
