#pragma once
#include <string>
#include <map>

// one row struct for optab table
struct opcodeinfo {
    int hexCode;
    int format;
};

extern std::map<string, opcodeinfo> OPTAB;


void initializeOPTAB();