
#include "pass2.h"
#include <iostream>
#include <iomanip> // hex
#include <sstream> 

using namespace std;

struct operandinfo {
    bool isImmediate = false; // # flag (n=0, i=1)
    bool isIndirect = false;  // @ flag (n=1, i=0)
    bool isIndexed = false;   // ,X flag (x=1)
    string cleanSymbol = "";
};

// helper function converts integers to 2 character HEX string
string tohex(int value, int width = 2) {
    stringstream ss;
    ss << std::uppercase << hex << setfill('0') << setw(width) << value;
    return ss.str();
}

// helper function that maps register names to their SIC/XE numbers
int getRegCode(string reg) {

    if (reg == "A" || reg == "a") return 0;
    if (reg == "X" || reg == "x") return 1;
    if (reg == "L" || reg == "l") return 2;
    if (reg == "B" || reg == "b") return 3;
    if (reg == "S" || reg == "s") return 4;
    if (reg == "T" || reg == "t") return 5;
    if (reg == "F" || reg == "f") return 6;
    if (reg == "PC" || reg == "pc" || reg == "Pc" || reg == "pC") return 8;
    if (reg == "SW" || reg == "sw" || reg == "Sw" || reg == "sW") return 9;

    return -1;
}

int getoperandaddress(string operand) {
    // Check for empty operand
    if (operand.empty()) {
        return -1;
    }

    // Check for literal
    if (operand[0] == '=') {
        if (hasliteral(operand)) {
            return getliteraladdress(operand);
        }
        return -1;
    }

    // Check if it is a symbol in SYMTAB
    if (hassymbol(operand)) {
        return getsymboladdress(operand);
    }

    // Try to parse as a number
    try {
        bool isHex = false;
        for (size_t i = 0; i < operand.length(); i++) {
            if (operand[i] >= 'A' && operand[i] <= 'F') {
                isHex = true;
                break;
            }
        }

        if (isHex) {
            return stoi(operand, nullptr, 16);
        }
        else {
            return stoi(operand);
        }
    }
    catch (...) {
        return -1;
    }
}

// Helper to save the accumulated bytes into a T record and clear the buffer
void flusht(ObjectFile& obj, vector<string>& currentgroups, int& currenttextaddress) {
    if (currentgroups.empty()) {
        return;
    }

    int totalbytes = 0;
    for (size_t i = 0; i < currentgroups.size(); i++) {
        totalbytes += (int)currentgroups[i].length() / 2;
    }

    // Build the T record with carets between groups
    string trecord = "T^" + tohex(currenttextaddress, 6) + "^" + tohex(totalbytes, 2) + "^";

    for (size_t i = 0; i < currentgroups.size(); i++) {
        trecord += currentgroups[i];
        if (i < currentgroups.size() - 1) {
            trecord += "^"; // Add caret between groups
        }
    }

    obj.text.push_back(trecord);
    currenttextaddress += totalbytes;
    currentgroups.clear();
}

void addGroup(ObjectFile& obj, vector<string>& groups, int& addr, string newgroup) {
    int currentbytes = 0;
    for (size_t i = 0; i < groups.size(); i++) {
        currentbytes += (int)groups[i].length() / 2;
    }
    int newbytes = (int)newgroup.length() / 2;

    if (currentbytes + newbytes > 30) {
        flusht(obj, groups, addr);
    }
    groups.push_back(newgroup);
}

operandinfo parseoperand(string operand) {
    operandinfo info;
    info.cleanSymbol = operand;

    // Check for Immediate (#)
    if (info.cleanSymbol.length() > 0 && info.cleanSymbol[0] == '#') {
        info.isImmediate = true;
        info.cleanSymbol = info.cleanSymbol.substr(1); // Remove the '#'
    }
    // Check for Indirect (@)
    else if (info.cleanSymbol.length() > 0 && info.cleanSymbol[0] == '@') {
        info.isIndirect = true;
        info.cleanSymbol = info.cleanSymbol.substr(1); // Remove the '@'
    }

    // Check for Indexed (,X)
    if (info.cleanSymbol.length() >= 2 &&
        info.cleanSymbol.substr(info.cleanSymbol.length() - 2) == ",X") {
        info.isIndexed = true;

        // Remove the ",X" from the end
        info.cleanSymbol = info.cleanSymbol.substr(0, info.cleanSymbol.length() - 2);
    }

    return info;
}

ObjectFile runpass2(vector<ParsedLine>& programLines, int startAddress, int programLength, string programName, int baseaddress, string endentry, int firstexe) {
    ObjectFile obj;

    // Header record
    string paddedname = programName;
    if (paddedname.length() > 6) {
        paddedname = paddedname.substr(0, 6);
    }
    while (paddedname.length() < 6) {
        paddedname += " ";
    }
    obj.header = "H^" + paddedname + "^" + tohex(startAddress, 6) + "^" + tohex(programLength, 6);

    // T record bytes are accumulated in this string
    vector<string> currentgroups;
    int currenttextaddress = startAddress;
    int currentbase = -1;

    // loops through everyline in pass 1
    for (size_t i = 0; i < programLines.size(); i++) {
        string opcode = programLines[i].opcode;
        string operand = programLines[i].operand;
        int address = programLines[i].address;
        int linenum = programLines[i].linenumber;

        // track BASE and NOBASE during pass 2 (SYMTAB is complete here)
        if (opcode == "BASE") {
            flusht(obj, currentgroups, currenttextaddress);
            if (hassymbol(operand)) {
                currentbase = getsymboladdress(operand);
            }
            else {
                cout << "Error [Line " << linenum << "]: BASE symbol [" << operand << "] not found in SYMTAB" << endl;
                obj.error = true;
                currentbase = -1;
            }
            continue;
        }

        if (opcode == "NOBASE") {
            flusht(obj, currentgroups, currenttextaddress);
            currentbase = -1;
            continue;
        }

        // FLUSH if this line creates a gap in memory
        if (opcode == "RESW" || opcode == "RESB" || opcode == "LTORG" || opcode == "END") {
            flusht(obj, currentgroups, currenttextaddress);
            continue;
        }

        // FLUSH if the address jumps
        int currentbytes = 0;
        for (size_t g = 0; g < currentgroups.size(); g++) {
            currentbytes += (int)currentgroups[g].length() / 2;
        }

        if (currentgroups.empty()) {
            currenttextaddress = address;
        }
        else if (address != currenttextaddress + currentbytes) {
            flusht(obj, currentgroups, currenttextaddress);
            currenttextaddress = address;
        }

        // Check if it is a directive or literal
        if (opcode == "WORD" || opcode == "BYTE" || opcode == "LITERAL") {

            // LITERAL (=C'...' or =X'...')
            if (opcode == "LITERAL") {
                if (operand.length() >= 5 && operand[0] == '=' && operand[1] == 'C') {
                    string chars = operand.substr(3, operand.length() - 4);
                    string bytes = "";
                    for (size_t j = 0; j < chars.length(); j++) {
                        bytes += tohex((unsigned char)chars[j], 2);
                    }
                    addGroup(obj, currentgroups, currenttextaddress, bytes);
                }
                else if (operand.length() >= 5 && operand[0] == '=' && operand[1] == 'X') {
                    string hexChars = operand.substr(3, operand.length() - 4);
                    addGroup(obj, currentgroups, currenttextaddress, hexChars);
                }
                else {
                    cout << "Error: Malformed literal in pass 2 [" << operand << "]" << endl;
                    obj.error = true;
                }
            }

            // WORD (3 bytes or relocatable symbol)
            else if (opcode == "WORD") {
                if (operand.empty()) {
                    cout << "Error [Line " << linenum << "]: WORD requires a value" << endl;
                    obj.error = true;
                    continue;
                }

                if (hassymbol(operand)) {
                    int symAddr = getsymboladdress(operand);
                    addGroup(obj, currentgroups, currenttextaddress, tohex(symAddr & 0xFFFFFF, 6));
                    int mOffset = address - startAddress;
                    obj.modification.push_back("M^" + tohex(mOffset, 6) + "^06");
                }
                else {
                    int value = 0;
                    try {
                        size_t idx = 0;
                        value = stoi(operand, &idx);
                        if (idx != operand.length()) {
                            throw invalid_argument("invalid characters");
                        }
                    }
                    catch (...) {
                        cout << "Error [Line " << linenum << "]: WORD operand [" << operand << "] must be a valid number or symbol" << endl;
                        obj.error = true;
                        continue;
                    }

                    if (value < -8388608 || value > 16777215) {
                        cout << "Error [Line " << linenum << "]: WORD value out of 24-bit range" << endl;
                        obj.error = true;
                        continue;
                    }

                    // Mask to 24 bits before formatting
                    addGroup(obj, currentgroups, currenttextaddress, tohex(value & 0xFFFFFF, 6));
                }
            }

            // BYTE (Character or Hex string)
            else if (opcode == "BYTE") {

                if (operand.length() < 4) {
                    cout << "Error: Malformed BYTE in pass 2 [" << operand << "]" << endl;
                    obj.error = true;
                }

                // Check if it is a character string 
                else if (operand[0] == 'C') {
                    // Extract the characters inside the quotes 
                    string chars = operand.substr(2, operand.length() - 3);
                    string bytes = "";
                    for (size_t j = 0; j < chars.length(); j++) {
                        // Cast the character to an int to get its ASCII value, then to hex
                        bytes += tohex((int)chars[j], 2);
                    }
                    addGroup(obj, currentgroups, currenttextaddress, bytes);
                }

                // Check if it is a hex string
                else if (operand[0] == 'X') {

                    // Extract the hex characters inside the quotes
                    string hexChars = operand.substr(2, operand.length() - 3);
                    addGroup(obj, currentgroups, currenttextaddress, hexChars);
                }
            }
        }

        else {
            // It's an instruction from the OPTAB
            string searchopcode = opcode;
            bool isformat4 = false;

            if (!searchopcode.empty() && searchopcode[0] == '+') {
                isformat4 = true;
                searchopcode = searchopcode.substr(1);
            }

            if (OPTAB.find(searchopcode) != OPTAB.end()) {
                int format = OPTAB[searchopcode].format;
                if (isformat4) format = 4;

                // format 1
                if (format == 1) {
                    // just the opcode
                    addGroup(obj, currentgroups, currenttextaddress, tohex(OPTAB[searchopcode].hexCode));
                }

                // format 2
                else if (format == 2) {
                    int opcodehex = OPTAB[searchopcode].hexCode;
                    int r1 = 0;
                    int r2 = 0;

                    // SHIFTL & SHIFTR (count 1..16 -> r2 = count - 1)
                    if (searchopcode == "SHIFTL" || searchopcode == "SHIFTR") {
                        size_t comma = operand.find(',');
                        if (comma == string::npos) {
                            cout << "Error [Line " << linenum << "]: " << searchopcode << " requires register and shift count" << endl;
                            obj.error = true;
                            continue;
                        }
                        string reg = operand.substr(0, comma);
                        string countStr = operand.substr(comma + 1);

                        r1 = getRegCode(reg);
                        if (r1 == -1) {
                            cout << "Error [Line " << linenum << "]: Invalid register [" << reg << "] in " << searchopcode << endl;
                            obj.error = true;
                            r1 = 0;
                        }

                        int count = 0;
                        try {
                            size_t idx = 0;
                            count = stoi(countStr, &idx);
                            if (idx != countStr.length()) {
                                throw invalid_argument("invalid characters");
                            }
                        }
                        catch (...) {
                            cout << "Error [Line " << linenum << "]: Invalid shift count [" << countStr << "] in " << searchopcode << endl;
                            obj.error = true;
                            count = 1;
                        }

                        if (count < 1 || count > 16) {
                            cout << "Error [Line " << linenum << "]: Shift count out of range (1..16) in " << searchopcode << endl;
                            obj.error = true;
                            count = 1;
                        }
                        r2 = count - 1;
                    }

                    // SVC (service number 0..15)
                    else if (searchopcode == "SVC") {
                        int svcNum = 0;
                        try {
                            size_t idx = 0;
                            svcNum = stoi(operand, &idx);
                            if (idx != operand.length()) {
                                throw invalid_argument("invalid characters");
                            }
                        }
                        catch (...) {
                            cout << "Error [Line " << linenum << "]: Invalid SVC number [" << operand << "]" << endl;
                            obj.error = true;
                            svcNum = 0;
                        }

                        if (svcNum < 0 || svcNum > 15) {
                            cout << "Error [Line " << linenum << "]: SVC number out of range (0..15)" << endl;
                            obj.error = true;
                            svcNum = 0;
                        }
                        r1 = svcNum;
                        r2 = 0;
                    }

                    // CLEAR & TIXR
                    else if (searchopcode == "CLEAR" || searchopcode == "TIXR") {
                        r1 = getRegCode(operand);

                        if (r1 == -1) {
                            cout << "Error [Line " << linenum << "]: Invalid register [" << operand << "] in " << searchopcode << endl;
                            obj.error = true;
                            r1 = 0;
                        }

                        r2 = 0;
                    }

                    // Two registers
                    else {
                        size_t comma = operand.find(',');
                        if (comma == string::npos) {
                            cout << "Error [Line " << linenum << "]: " << searchopcode << " requires two registers" << endl;
                            obj.error = true;
                            continue;
                        }
                        string reg1 = operand.substr(0, comma);
                        string reg2 = operand.substr(comma + 1);

                        r1 = getRegCode(reg1);
                        r2 = getRegCode(reg2);

                        if (r1 == -1 || r2 == -1) {
                            cout << "Error [Line " << linenum << "]: Invalid register in [" << operand << "]" << endl;
                            obj.error = true;
                            if (r1 == -1) r1 = 0;
                            if (r2 == -1) r2 = 0;
                        }
                    }

                    // Combine opcode, r1, and r2 into 2 bytes (4 hex characters)
                    int fullByte = (opcodehex << 8) | (r1 << 4) | r2;
                    addGroup(obj, currentgroups, currenttextaddress, tohex(fullByte, 4));
                }

                // format 3 and 4
                else if (format == 3 || format == 4) {

                    // SPECIAL CASE: RSUB takes no operand
                    if (searchopcode == "RSUB") {
                        int n = 1;
                        int i = 1;
                        int byte1 = OPTAB[searchopcode].hexCode | (n << 1) | i;

                        if (format == 4) {
                            // +RSUB
                            int byte2 = (1 << 4);
                            int format4Instruction = (byte1 << 24) | (byte2 << 16) | 0;
                            addGroup(obj, currentgroups, currenttextaddress, tohex(format4Instruction, 8));                            // No M record
                        }
                        else {
                            // Regular RSUB
                            int byte2 = 0;
                            int format3instruction = (byte1 << 16) | (byte2 << 8) | 0;
                            addGroup(obj, currentgroups, currenttextaddress, tohex(format3instruction, 6));
                        }

                        continue;
                    }

                    // parse operands for flag and clean symbols
                    operandinfo info = parseoperand(operand);

                    // n, i, x bits
                    int n = 1;
                    int i = 1;

                    if (info.isImmediate == true) {
                        n = 0;
                        i = 1;
                    }
                    else if (info.isIndirect == true) {
                        n = 1;
                        i = 0;
                    }

                    int x = 0;
                    if (info.isIndexed == true) {
                        x = 1;
                    }

                    // get target address
                    int TA = getoperandaddress(info.cleanSymbol);

                    if (TA == -1) {
                        cout << "Error [Line " << linenum << "]: Undefined symbol or literal [" << info.cleanSymbol << "]" << endl;
                        obj.error = true;
                    }

                    bool isSymOrLit = hassymbol(info.cleanSymbol) || hasliteral(info.cleanSymbol);

                    if (format == 4) {
                        // Format 4: e=1, b=0, p=0. 20-bit address.
                        int e = 1;
                        int b = 0;
                        int p = 0;

                        int byte1 = OPTAB[searchopcode].hexCode | (n << 1) | i;
                        int byte2 = (x << 7) | (b << 6) | (p << 5) | (e << 4);

                        // The displacement is the full 20-bit address.
                        int displacement = 0;
                        if (TA != -1) {
                            displacement = TA & 0xFFFFF;
                        }

                        int format4Instruction = (byte1 << 24) | (byte2 << 16) | displacement;
                        addGroup(obj, currentgroups, currenttextaddress, tohex(format4Instruction, 8));

                        if (TA != -1 && isSymOrLit) {
                            int mOffset = (address + 1) - startAddress;
                            obj.modification.push_back("M^" + tohex(mOffset, 6) + "^05");
                        }
                    }
                    else {
                        // Format 3: e=0, 12-bit displacement
                        int e = 0;
                        int b = 0;
                        int p = 0;
                        int disp = 0;

                        if (info.isImmediate) {
                            p = 0;
                            b = 0;

                            if (TA == -1) {
                                disp = 0; // Prevent garbage encoding
                            }
                            else if (TA > 0xFFF || TA < 0) {
                                cout << "Error [Line " << linenum << "]: Immediate value [" << operand << "] out of 12-bit range for Format 3" << endl;
                                obj.error = true;
                                disp = 0;
                            }
                            else {
                                disp = TA & 0xFFF;
                            }
                        }

                        else {
                            int pc = address + 3;
                            int pcDisp = TA - pc;

                            if (pcDisp >= -2048 && pcDisp <= 2047) {
                                p = 1;
                                disp = pcDisp & 0xFFF;
                            }
                            else {
                                int baseDisp = TA - currentbase;
                                if (currentbase != -1 && baseDisp >= 0 && baseDisp <= 4095) {
                                    b = 1;
                                    p = 0;
                                    disp = baseDisp & 0xFFF;
                                }
                                else {
                                    cout << "Error [Line " << linenum << "]: Displacement too large for PC or Base relative!" << endl;
                                    obj.error = true;
                                }
                            }
                        }

                        // Combine the first 2 bytes
                        int byte1 = OPTAB[searchopcode].hexCode | (n << 1) | i;
                        int byte2 = (x << 7) | (b << 6) | (p << 5) | (e << 4);

                        int format3instruction = (byte1 << 16) | (byte2 << 8) | disp;
                        addGroup(obj, currentgroups, currenttextaddress, tohex(format3instruction, 6));
                    }
                }
            }
            else {
                cout << "Error [Line " << linenum << "]: Displacement too large for PC or Base relative!" << endl;
                obj.error = true;
            }
        }
    }

    // Flush any remaining bytes at the very end
    flusht(obj, currentgroups, currenttextaddress);

    // end record
    int entryAddress = (firstexe != -1) ? firstexe : startAddress;
    if (!endentry.empty()) {
        int parsedEntry = getoperandaddress(endentry);
        if (parsedEntry != -1) {
            entryAddress = parsedEntry;
        }
        else {
            cout << "Error [Line " << (programLines.empty() ? 0 : programLines.back().linenumber) << "]: END symbol [" << endentry << "] not found in SYMTAB" << endl;
            obj.error = true;
        }
    }
    obj.end = "E^" + tohex(entryAddress, 6);

    return obj;
}