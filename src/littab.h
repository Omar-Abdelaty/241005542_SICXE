#pragma once
#include <string>
#include <map>

// LITTAB map that maps the literal to its address
extern std::map<string, int> LITTAB;

bool hasliteral(const string& literal);
void insertliteral(const string& literal, int address);
int getliteraladdress(const string& literal);