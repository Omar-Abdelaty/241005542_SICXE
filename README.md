 SIC/XE Two-Pass Assembler (`241005542_SICXE`)

A command-line two-pass assembler for the SIC/XE architecture implemented in C++. It parses SIC/XE assembly source programs, builds the symbol and literal tables, resolves forward references, encodes Formats 1–4 instructions, handles directives, reports syntax/semantic errors with line numbers, and outputs standard `^`-delimited object records (`H`, `T`, `M`, `E`).

 1. Environment, Compiler & Build Details

* Language & Standard: C++ (`ISO C++14 Standard` / default MSVC standard)
* Compiler & Version: Microsoft (R) C/C++ Optimizing Compiler Version `19.44.35230` for `x86`
* Target Architecture: Windows 32-bit (`x86`, runs natively on Windows x86/x64)
* Runtime Prerequisites: Windows 10/11; Microsoft Visual C++ Runtime (standard C++ libraries only; no external assembler libraries used)
* Runnable Executable Path: [`src/sicxe_assembler.exe`](src/sicxe_assembler.exe)

 2. How to Build & Run

 Build from Source (Developer PowerShell / Command Prompt)

From the repository root (`241005542_SICXE`), compile all production source files in `/src` into `src/sicxe_assembler.exe`:

```powershell
cl /EHsc /std:c++14 src\*.cpp /Fe:src\sicxe_assembler.exe
```

 Run from the CLI

Pass the path to a SIC/XE assembly source file as the first command-line argument:

```powershell
.\src\sicxe_assembler.exe <path/to/input.asm>
```

Examples:

```powershell
.\src\sicxe_assembler.exe test\actual\01_GOOD.asm
.\src\sicxe_assembler.exe test\actual\02_WEIRD.asm
.\src\sicxe_assembler.exe "test\actual\03_PASS1_ERRORS.asm"
.\src\sicxe_assembler.exe "test\actual\04_PASS2_ERRORS.asm"
```

 3. Repository Structure

| Path | Description |
| :--- | :--- |
| [`/src`](src/) | Production C++ source files and headers (`main.cpp`, `pass2.cpp`, `pass2.h`, `optab.h`, `symtab.h`, `littab.h`) and compiled [`sicxe_assembler.exe`](src/sicxe_assembler.exe). |
| [`/test`](test/) | Developmental test files created and executed iteratively while implementing and debugging features. |
| [`/test/actual`](test/actual/) | Final assessment test suite (`GOOD1`, `GOOD2`, `PASS1 ERRORS`, `PASS2 ERRORS`, `WEIRD`) covering valid assembly, edge cases, and Pass 1 / Pass 2 error diagnostics. |
| [`/screenshot`](screenshot/) | Four distinct screenshots showing the input file and terminal output/diagnostics. |
| [`/conversation`](conversation/) | Development conversation logs exported during implementation. |

 4. Two-Pass Assembler Overview

 Pass 1 — Address Assignment & Symbol/Literal Collection

* Initializes `LOCCTR` from the `START` operand (or `0` if omitted) and parses labels, mnemonics, operands, and comments (`.` and `//`).
* Validates opcodes against `OPTAB`, assigns instruction lengths (Format 1 = 1 byte, Format 2 = 2 bytes, Format 3 = 3 bytes, Format 4 = 4 bytes), and tracks `BYTE`, `WORD`, `RESB`, and `RESW` storage sizes.
* Inserts labels into `SYMTAB` while checking for duplicate symbols.
* Collects character (`=C'...'`) and hexadecimal (`=X'...'`) literals in `LITTAB` without duplicating identical values, assigning addresses at `LTORG` and `END`.
* Computes total program length (`LOCCTR - startAddress`) and stores parsed lines for Pass 2.

 Pass 2 — Forward Reference Resolution & Object Code Generation

* Resolves forward references for symbols and literals using the completed `SYMTAB` and `LITTAB`.
* Tracks active base registers via `BASE` and `NOBASE` directives.
* Encodes Format 1, Format 2 (registers, `SHIFTL`/`SHIFTR` counts `1..16`, `SVC` `0..15`), Format 3 (`nixbpe` flags, immediate ``, indirect `@`, indexed `,X`, PC-relative `[-2048, 2047]`, and Base-relative `[0, 4095]`), and Format 4 (`+` extended 20-bit addressing).
* Generates `^`-delimited object records:
  * `H` (Header): 6-char padded program name, 6-digit hex start address, 6-digit hex program length.
  * `T` (Text): 6-digit hex start address, 2-digit hex byte count (capped at 30 bytes / `0x1E`, splitting on gaps or size limits), and encoded object groups.
  * `M` (Modification): 6-digit hex relative byte offset (`(addr + 1) - startAddress`) and `05` half-byte length for relocatable Format 4 instructions.
  * `E` (End): 6-digit hex execution entry address.
* Suppresses object record output whenever Pass 1 or Pass 2 detects errors, reporting clear `[Line N]` diagnostics instead.

 5. Test Suite & Evidence

 Final Assessment Tests ([`/test/actual`](test/actual/))

| Test File | Coverage & Expected Behavior |
| :--- | :--- |
| [`test/actual/GOOD1.asm`](test/actual/GOOD1.asm) | Full valid SIC/XE program testing Formats 1–4, forward `BASE`/`NOBASE`, literals (`=C'EOF'`, `=X'05'`), `LTORG`, `BYTE`/`WORD`/`RESB`/`RESW`, 30-byte `T` record splitting, relative `M` records, and `E` record generation. |
| [`test/actual/GOOD2.asm`](test/actual/GOOD2.asm) | Valid SIC/XE assembly testing lowercase/mixed-case mnemonics and registers, `.` and `//` comments, forward `BASE` resolution, and clean object record output. |
| [`test/actual/PASS1 ERRORS.asm`](test/actual/PASS1%20ERRORS.asm) | Pass 1 error handling: duplicate symbol detection, invalid opcode, missing/non-numeric `RESW`/`RESB` counts, and malformed `BYTE` constants with object code suppression. |
| [`test/actual/PASS2 ERRORS.asm`](test/actual/PASS2%20ERRORS.asm) | Pass 2 error handling: invalid registers, out-of-range `SHIFTL`/`SVC` operands, undefined symbols, out-of-range immediates/displacements, invalid `WORD` values, and missing `END` symbol with object code suppression. |
| [`test/actual/WEIRD.asm`](test/actual/WEIRD.asm) | Edge-case and boundary testing (formatting variations, comments, whitespace/carriage returns, and boundary displacement/literal handling). |

 Developmental Tests ([`/test`](test/))

* Includes incremental test files used during development to verify `OPTAB` lookup, `LOCCTR` tracking, PC/Base displacement boundaries, literal pools, and record formatting.

 6. CLI Run Screenshots ([`/screenshot`](screenshot/))

* Run 1 — Valid SIC/XE Assembly (`GOOD1`): [`screenshot/run1.png`](screenshot/run1.png)
* Run 2 — Lowercase & Comment Handling (`GOOD2`): [`screenshot/run2.png`](screenshot/run2.png)
* Run 3 — Pass 1 Error Diagnostics (`PASS1 ERRORS`): [`screenshot/run3.png`](screenshot/run3.png)
* Run 4 — Pass 2 Error Diagnostics (`PASS2 ERRORS`): [`screenshot/run4.png`](screenshot/run4.png)

 7. Key Development Commits

* [`ce18ca4`](../../commit/ce18ca41c4759247f9505ec940cd5b2f1fffbae9) — Repository and project structure setup
* [`3575580`](../../commit/3575580bc080faa38988e13d1bc1da23ca35b158) — Pass 1 parsing, `OPTAB`, `LOCCTR`, and `SYMTAB` implementation
* [`9477196`](../../commit/9477196d7f0d6141520db8a10c2a712b9d0cfb03) — Literal table (`LITTAB`) and storage/base directive support
* [`51ff5c7`](../../commit/51ff5c704f07deeb901f97689f45c8cbf581e82a) — Pass 2 instruction encoding (Formats 1–4) and addressing modes
* [`1e40297`](../../commit/1e40297b36565e1a2f6215ac63dfce9a93f015d8) — Object record generation (`H`, `T`, `M`, `E`) and error handling
* [`8f3e15c`](../../commit/8f3e15c55e1af7a1730b3f390f4097521f3b9128) — CLI file input support, edge-case fixes, and test suite verification