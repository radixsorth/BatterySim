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
#include "paramFunctions.h"

template <class T> std::string to_str(const T& x)
{
	std::stringstream ss;
	ss << x;
	return ss.str();
}

void ClearFolder(const char* path)
{
	DIR *theFolder = opendir(path);
	if (!theFolder) return;

	struct dirent *next_file;
	char filepath[512];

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
		 << "(" << to_str(bSystem._t) << ")";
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

BatterySystem bSystem;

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
	static Vector params(1);
	params[0] = sIapp;

	SaveLoad(params, path+"/params.txt", save);
	DataVector::dataSaveLoad(dirPath, save);

	N = ce.N();
	sIapp = params[0];
}

void Solution::load(const char * path)
{
	dataSaveLoad(path, false);
	ce_aux.copy(ce);
	te_aux.copy(te);
	T = te.vec_avg();
	copyCStoCSR();
}

static void AddLine(const std::string& str, double a, double b)
{
	AddLine(str.c_str(), a, b);
}

double AvgPartVec(const Vector& vec, int start, int stop)
{
	double res = 0;
	for (int i = start; i < stop; i++)
		res += vec[i];
	return res/(stop - start);
}

void Solution::getAnodeInnerAndOuterCharges(double& inner, double& outer)
{
	const double dr = R3s/N_solid;
	const double halfVolumeRadius = 0.79370052598; // 1 / (2^(1/3)) - radius to divide sphere volume to two equal halfs
	const int halfVolumeIndex = halfVolumeRadius * N_solid;
	inner = outer = 0;
	for (unsigned int i = 0; i < cs3.size(); i++)
	{
		VectorX& vec = cs3[i];
		for (int j = 0; j < halfVolumeIndex; j++)
		{
			double actR = j*dr;
			double rDiff = pow(actR + dr, 3) - pow(actR, 3);
			double volume2 = 4.0/3.0*M_PI*rDiff;
			inner += vec[j]*volume2;
		}

		for (int j = halfVolumeIndex; j < vec.size() - 1; j++)
		{
			double actR = j*dr;
			double rDiff = pow(actR + dr, 3) - pow(actR, 3);
			double volume2 = 4.0/3.0*M_PI*rDiff;
			outer += vec[j]*volume2;
		}
	}

	double sphereVolume = 4.0/3.0*M_PI*pow(R3s, 3);
	double volume = (1.0 - eps3 - eps3f) * (xD - xC) * current_collector_area / sphereVolume;
	inner *=  AhPerMol*volume/cs3.size();
	outer *=  AhPerMol*volume/cs3.size();
}

void Solution::saveScalars(const char* path, double t)
{
	std::string dirPath(path);
	std::string createCmd = to_str(MK_DIR_CMD) + dirPath;
	if (system(createCmd.c_str()) !=0) printf("Some error in 'mkdir' for '%s' encountered\n", dirPath.c_str());
	int floorTime = (double) ((int) t);
	double liIonsE = 0;
	liIonsE += eps1*AvgPartVec(ce, 0, iB) * (xB - xA);
	liIonsE += AvgPartVec(ce, iB, iC) * (xC - xB);
	liIonsE += eps3*AvgPartVec(ce, iC, ce.size()) * (xD - xC);
	liIonsE *= current_collector_area;
	double liIons1 = numLiIons1(), liIons3 = numLiIons3(), liIonsS = liIons1 + liIons3, liIons = liIons1 + liIons3 + liIonsE;
	double innerCharge, outerCharge;
	getAnodeInnerAndOuterCharges(innerCharge, outerCharge);

	AddLine(dirPath + "/U.txt", floorTime, voltage());
	AddLine(dirPath + "/I.txt", floorTime, sIapp*current_collector_area);
	AddLine(dirPath + "/iapp.txt", floorTime, sIapp);
	AddLine(dirPath + "/SOC.txt", floorTime, SOC());
	AddLine(dirPath + "/liIons1.txt", floorTime, liIons1);
	AddLine(dirPath + "/liIons3.txt", floorTime, liIons3);
	AddLine(dirPath + "/liIonsE.txt", floorTime, liIonsE);
	AddLine(dirPath + "/liIonsS.txt", floorTime, liIonsS);
	AddLine(dirPath + "/innerCharge.txt", floorTime, innerCharge);
	AddLine(dirPath + "/outerCharge.txt", floorTime, outerCharge);
	AddLine(dirPath + "/liIons.txt", floorTime, liIons);
	AddLine(dirPath + "/PFilmAvg.txt", floorTime, PFilm3.vec_avg());
	AddLine(dirPath + "/JR1.txt", floorTime, J1.get(-1));
	AddLine(dirPath + "/JR3.txt", floorTime, J3.get(-1));
    AddLine(dirPath + "/Temp.txt", floorTime, T);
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

void BatterySystem::parseParams(int argc, char **argv)
{
	for (int i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-')
		{
			if (argv[i][1] == 's') saveAfter = atoi(argv[i+1]);
			else {printf("Unknow parameter %s\n", argv[i]); continue;}
			i++;
		}
		//else load(argv[i]);
	}
}

void BatterySystem::clearOldData(int numOfBatteries)
{
	for (int i = 0; i < numOfBatteries; i++)
	{
		std::string dirPath = to_str(AuxDir) + "/b" + to_str(i);
		ClearFolder(dirPath.c_str());
	}
	ClearFolder(AuxDir);
}

std::string BatterySystem::dataPath(int batteryIndex) const
{
	return to_str(AuxDir) + "/b" + to_str(batteryIndex);
}

void BatterySystem::onSecondChanged()
{
	AddLine(AuxDir "/U_hist.txt", (int) _t, voltage());
	AddLine(AuxDir "/I_hist.txt", (int) _t, sIapp*current_collector_area);

	for (unsigned int i = 0; i < _batteries.size(); i++)
		_batteries[i]->saveScalars(dataPath(i).c_str(), _t);
	for (unsigned int i = 0; i < _onTimeEH.size(); i++)
		_onTimeEH[i]->onSecondChanged(_t);
}
