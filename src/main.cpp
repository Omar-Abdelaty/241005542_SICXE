#include<iostream>
#include<string>
#include<fstream>
#include<vector>
#include<algorithm>
#include<cctype>
#include"optab.h"
#include"symtab.h"
#include"littab.h"
#include"pass2.h"

using namespace std;

// helper function allocates unallocated literals from LITTAB and records for Pass 2
void allocateliterals(vector<ParsedLine>& programlines, int& locctr, bool printDetails) {
	for (auto& entry : LITTAB) {
		if (entry.second == 0) {
			entry.second = locctr;
			string lit = entry.first;
			int size = 0;

			if (lit[1] == 'C') {
				size = (int)lit.length() - 4; // e.g., =C'EOF' -> 3 bytes
			}
			else if (lit[1] == 'X') {
				size = ((int)lit.length() - 4) / 2; // e.g., =X'F1' -> 1 byte
			}

			// Add a line so Pass 2 writes the literal's hex bytes into the object file
			ParsedLine litLine;
			litLine.label = "";
			litLine.opcode = "LITERAL";
			litLine.operand = lit;
			litLine.address = locctr;
			programlines.push_back(litLine);

			if (printDetails) {
				cout << "  Allocated literal " << lit << " at 0x" << hex << entry.second << dec << endl;
			}

			locctr += size;
		}
	}
}



void parseline(const string& line, string& label, string& opcode, string& operand) {
	label = opcode = operand = "";

	size_t pos = 0;

	//label:
	// length check first
	if (line.length() > 0 && line[0] != ' ' && line[0] != '\t') {
		size_t spacepos = line.find_first_of(" \t");
		if (spacepos == string::npos) {
			label = line;
			return;
		}
		else {
			label = line.substr(0, spacepos);
			pos = spacepos;
		}
	}

	//opcode:
	//skip spaces
	/*start of field*/ pos = line.find_first_not_of(" \t", pos);
	if (pos == string::npos) {
		return;
	}

	/*end of field*/ size_t spacepos = line.find_first_of(" \t", pos);
	if (spacepos == string::npos) {
		opcode = line.substr(pos);
		return;
	}
	else {
		opcode = line.substr(pos, spacepos - pos);
		pos = spacepos;
	}

	//operand
	pos = line.find_first_not_of(" \t", pos);
	if (pos == string::npos) {
		return;
	}

	bool inquotes = false;
	bool comma = false; // comma tracker

	size_t i = pos;
	while (i < line.length()) {
		char c = line[i];

		if (c == '\'') {
			inquotes = !inquotes; //toggle
		}

		// If not in quotes and we hit a space:
		if (inquotes == false && (c == ' ' || c == '\t')) {
			// If the last char was a comma, ignore the space and keep going
			if (comma == true) {
				i++;
				continue;
			}

			else {
				break;
			}
		}

		operand = operand + c;

		// Update the comma tracker
		if (c == ',') {
			comma = true;
		}
		else {
			comma = false;
		}

		i++;
	}
}

int main(int argc, char* argv[]) {

	if (argc < 2) {
		cout << "Usage: sicxe_assembler.exe <path/to/input.asm>" << endl;
		return 1;
	}

	string inputPath = argv[1];

	//run optab
	initializeOPTAB();

	//RESET
	SYMTAB.clear();
	LITTAB.clear();

	ifstream inputFile(inputPath);

	if (!inputFile.is_open()) {
		cout << "Error: Could not open " << inputPath << endl;
		return 1;
	}

	int locctr = 0;
	string currentline;

	int baseaddress = -1;

	string endentry = "";

	vector<ParsedLine> programlines;

	int startaddress = 0;
	string programname = "";

	bool error = false;
	int linenumber = 0;

	int firstexe = -1;

	// read file
	while (getline(inputFile, currentline)) {
		linenumber++;

			if (currentline.empty()) {
				continue;
			}
			if (currentline[0] == '.') {
				continue;
			}
			if (currentline.length() >= 2 && currentline[0] == '/' && currentline[1] == '/') {
				continue;
			}

			string label, opcode, operand;
			parseline(currentline, label, opcode, operand);

			for (size_t k = 0; k < opcode.length(); k++) {
				opcode[k] = toupper(opcode[k]);
			}

			// START
			if (opcode == "START") {
				if (operand.empty()) {
					locctr = 0;
				}
				else {
					try {
						locctr = stoi(operand, nullptr, 16);
					}
					catch (...) {
						cout << "Error [Line " << linenumber << "]: START operand [" << operand << "] is not a valid hex address" << endl;
						error = true;
						return 1;
					}
				}

				startaddress = locctr;
				programname = label;

				// Duplicate symbol
				if (!label.empty()) {
					bool inserted = insertsymbol(label, locctr);
					if (!inserted) {
						cout << "Error [Line " << linenumber << "]: Duplicate symbol [" << label << "] (already defined)" << endl;
						error = true;
					}
				}

				cout << "LOCCTR initialized to: 0x" << hex << locctr << dec << endl;
				continue;
			}

			ParsedLine currentparsedline;
			currentparsedline.label = label;
			currentparsedline.opcode = opcode;
			currentparsedline.operand = operand;
			currentparsedline.address = locctr;
			currentparsedline.linenumber = linenumber;

			programlines.push_back(currentparsedline);

			//add literals to LITTAB
			if (!operand.empty() && operand[0] == '=') {
				if (!hasliteral(operand)) {
					insertliteral(operand, 0);
				}
			}

			//checks for label to insert
			if (!label.empty()) {
				bool inserted = insertsymbol(label, locctr);
				if (!inserted) {
					cout << "Error: Duplicate symbol [" << label << "] at 0x" << hex << locctr << dec << endl;
					error = true;
				}
			}

			bool isxe = false; // format 4 flag
			string searchopcode = opcode;

			//check for format 4
			if (!searchopcode.empty() && searchopcode[0] == '+') {
				isxe = true;
				searchopcode = searchopcode.substr(1);
			}

			int instsize = 0; //instruction size in bytes
			if (OPTAB.find(searchopcode) != OPTAB.end()) {
				int baseformat = OPTAB[searchopcode].format;

				if (isxe && baseformat == 3) {
					instsize = 4;
				}
				else {
					instsize = baseformat;
				}
			}

			//LOCCTR counter
			if (instsize > 0) {
				if (firstexe == -1) {
					firstexe = locctr;
				}
				cout << "ADDR: 0x" << hex << locctr << dec << " | Opcode: [" << opcode << "]" << " | Length: " << instsize << " Byte(s)" << endl;
				locctr = locctr + instsize;
			}

			// directives

			// WORD
			else if (opcode == "WORD") {
				instsize = 3;
				cout << "ADDR: 0x" << hex << locctr << dec << " | WORD | Length: 3 Bytes" << endl;
				locctr = locctr + instsize;
			}

			// RESW
			else if (opcode == "RESW") {
				if (operand.empty()) {
					cout << "Error [Line " << linenumber << "]: RESW missing required count" << endl;
					error = true;
					break;
				}
				int count = 0;
				try {
					count = stoi(operand);
				}
				catch (...) {
					cout << "Error [Line " << linenumber << "]: RESW count [" << operand << "] is not a valid integer" << endl;
					error = true;
					break;
				}
				instsize = 3 * count;
				locctr = locctr + instsize;
			}

			// RESB
			else if (opcode == "RESB") {
				if (operand.empty()) {
					cout << "Error [Line " << linenumber << "]: RESB missing required count" << endl;
					error = true;
					break;
				}
				int count = 0;
				try {
					count = stoi(operand);
				}
				catch (...) {
					cout << "Error [Line " << linenumber << "]: RESB count [" << operand << "] is not a valid integer" << endl;
					error = true;
					break;
				}
				instsize = count;
				locctr = locctr + instsize;
			}

			// BYTE
			else if (opcode == "BYTE") {
				if (operand.length() < 4 || operand[1] != '\'' || operand[operand.length() - 1] != '\'') {
					cout << "Error [Line " << linenumber << "]: Malformed BYTE operand [" << operand << "] (expected C'...' or X'...')" << endl;
					error = true;
					break;
				}

				if (operand[0] == 'C') {
					instsize = (int)operand.length() - 3;
				}
				else if (operand[0] == 'X') {
					int hexDigits = (int)operand.length() - 3;
					if (hexDigits % 2 != 0) {
						cout << "Error [Line " << linenumber << "]: BYTE X operand [" << operand << "] has odd number of hex digits" << endl;					error = true;
						break;
					}
					instsize = hexDigits / 2;
				}
				else {
					cout << "Error [Line " << linenumber << "]: BYTE operand [" << operand << "] has invalid prefix (expected C or X)" << endl;				error = true;
					break;
				}

				cout << "ADDR: 0x" << hex << locctr << dec << " | BYTE | Length: " << instsize << " Bytes" << endl;
				locctr = locctr + instsize;
			}

			else if (opcode == "END") {
				allocateliterals(programlines, locctr, false);

				// END may specify an entry point operand
				if (!operand.empty()) {
					// i will pass it to Pass 2
					endentry = operand;
				}

				cout << "Reached END directive, Pass 1 Complete." << endl;
				break;
			}

			// LTORG
			else if (opcode == "LTORG") {
				cout << "LTORG found, Allocating literals..." << endl;
				allocateliterals(programlines, locctr, true);
			}


			// BASE (resolved in Pass 2 so forward symbol references work)
			else if (opcode == "BASE") {
				if (operand.empty()) {
					cout << "Error [Line " << linenumber << "]: BASE missing symbol operand" << endl;
					error = true;
				}
			}

			// NOBASE
			else if (opcode == "NOBASE") {
				baseaddress = -1;
			}

			else {
				cout << "Error [Line " << linenumber << "]: [" << opcode << "] is an invalid OPCODE or Directive" << endl;
				error = true;
			}

			if (locctr > 0xFFFFF) {
				cout << "Error [Line " << linenumber << "]: Location counter overflow (exceeded 0xFFFFF)" << endl;
				error = true;
				break;
			}
		}// end of pass 1

		// find length of program
		int programlength = locctr - startaddress;

		//cout << "DEBUG: Starting Pass 2..." << endl;

		// start pass 2
		ObjectFile finalobj = runpass2(programlines, startaddress, programlength, programname, baseaddress, endentry, firstexe);

		//cout << "DEBUG: Pass 2 returned!" << endl;

		if (error || finalobj.error) {
			cout << "\nAssembly failed: object code suppressed due to errors." << endl;
			inputFile.close();
			return 1;
		}

		//temp print function for testing
		cout << "\n    OBJECT CODE    " << endl;
		cout << endl;
		cout << finalobj.header << endl;

		sort(finalobj.modification.begin(), finalobj.modification.end());

		for (size_t i = 0; i < finalobj.text.size(); i++) {
			cout << finalobj.text[i] << endl;
		}

		for (size_t i = 0; i < finalobj.modification.size(); i++) {
			cout << finalobj.modification[i] << endl;
		}

		cout << finalobj.end << endl;

		inputFile.close(); //close file
		return 0;
	}