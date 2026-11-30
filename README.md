# SIC/XE Two-Pass Assembler (`241005542_SICXE`)

A command-line two-pass assembler for the **SIC/XE** architecture implemented in **C++**. It parses SIC/XE assembly source programs, builds the symbol and literal tables, resolves forward references, encodes Formats 1–4 instructions, handles directives, reports syntax/semantic errors with line numbers, and outputs standard `^`-delimited object records (`H`, `T`, `M`, `E`).

---

## 1. Environment, Compiler & Build Details

* **Language & Standard:** C++ (`C++17`)
* **Compiler & Version:** Microsoft (R) C/C++ Optimizing Compiler (`cl.exe`, MSVC v19.x / Visual Studio 2022)
* **Target Architecture:** Windows x64 (`x86_64`)
* **Runtime Prerequisites:** Windows 10/11 (x64); standard C++ runtime libraries only (no external assembler libraries used)
* **Runnable Executable Path:** [`src/sicxe_assembler.exe`](src/sicxe_assembler.exe)

---

## 2. How to Build & Run

### Build from Source (Developer PowerShell / Command Prompt)
From the repository root (`241005542_SICXE`), compile all production source files in `/src` into `src/sicxe_assembler.exe`:

```powershell
cl /EHsc /std:c++17 src\*.cpp /Fe:src\sicxe_assembler.exe
```

### Run from the CLI
Pass the path to a SIC/XE assembly source file as the first command-line argument:

```powershell
.\src\sicxe_assembler.exe <path/to/input.asm>
```

**Examples:**
```powershell
.\src\sicxe_assembler.exe test\actual\01_GOOD.asm
.\src\sicxe_assembler.exe test\actual\02_lowercase_and_comments.asm
.\src\sicxe_assembler.exe test\actual\03_pass1_errors.asm
.\src\sicxe_assembler.exe test\actual\04_pass2_errors.asm
```

---

## 3. Repository Structure

| Path | Description |
| :--- | :--- |
| [`/src`](src/) | Production C++ source files and headers (`main.cpp`, `pass2.cpp`, `pass2.h`, `optab.h`, `symtab.h`, `littab.h`) and compiled [`sicxe_assembler.exe`](src/sicxe_assembler.exe). |
| [`/test`](test/) | Developmental test programs created and executed iteratively while implementing and debugging features. |
| [`/test/actual`](test/actual/) | Final assessment test suite covering valid assembly, lowercase/comments, boundary cases, and Pass 1 / Pass 2 error diagnostics. |
| [`/screenshot`](screenshot/) | Four distinct CLI run screenshots showing the command, input file, and terminal output/diagnostics. |
| [`/conversation`](conversation/) | *(Optional)* Development conversation logs exported during implementation. |

---

## 4. Two-Pass Assembler Overview

### Pass 1 — Address Assignment & Symbol/Literal Collection
* Initializes `LOCCTR` from the `START` operand (or `0` if omitted) and parses labels, mnemonics, operands, and comments (`.` and `//`).
* Validates opcodes against `OPTAB`, assigns instruction lengths (Format 1 = 1 byte, Format 2 = 2 bytes, Format 3 = 3 bytes, Format 4 = 4 bytes), and tracks `BYTE`, `WORD`, `RESB`, and `RESW` storage sizes.
* Inserts labels into `SYMTAB` while checking for duplicate symbols.
* Collects character (`=C'...'`) and hexadecimal (`=X'...'`) literals in `LITTAB` without duplicating identical values, assigning addresses at `LTORG` and `END`.
* Computes total program length (`LOCCTR - startAddress`) and stores parsed lines for Pass 2.

### Pass 2 — Forward Reference Resolution & Object Code Generation
* Resolves forward references for symbols and literals using the completed `SYMTAB` and `LITTAB`.
* Tracks active base registers via `BASE` and `NOBASE` directives.
* Encodes Format 1, Format 2 (registers, `SHIFTL`/`SHIFTR` counts `1..16`, `SVC` `0..15`), Format 3 (`nixbpe` flags, immediate `#`, indirect `@`, indexed `,X`, PC-relative `[-2048, 2047]`, and Base-relative `[0, 4095]`), and Format 4 (`+` extended 20-bit addressing).
* Generates `^`-delimited object records:
  * **`H` (Header):** 6-char padded program name, 6-digit hex start address, 6-digit hex program length.
  * **`T` (Text):** 6-digit hex start address, 2-digit hex byte count (capped at 30 bytes / `0x1E`, splitting on gaps or size limits), and encoded object groups.
  * **`M` (Modification):** 6-digit hex relative byte offset (`(addr + 1) - startAddress`) and `05` half-byte length for relocatable Format 4 instructions.
  * **`E` (End):** 6-digit hex execution entry address.
* Suppresses object record output whenever Pass 1 or Pass 2 detects errors, reporting clear `[Line N]` diagnostics instead.

---

## 5. Test Suite & Evidence

### Final Assessment Tests ([`/test/actual`](test/actual/))
| Test File | Coverage & Expected Behavior |
| :--- | :--- |
| [`test/actual/01_GOOD.asm`](test/actual/01_GOOD.asm) | Full valid SIC/XE program testing Formats 1–4, forward `BASE`/`NOBASE`, literals (`=C'EOF'`, `=X'05'`), `LTORG`, `BYTE`/`WORD`/`RESB`/`RESW`, 30-byte `T` record splitting, relative `M` records, and `E` record generation. |
| [`test/actual/02_lowercase_and_comments.asm`](test/actual/02_lowercase_and_comments.asm) | Case-insensitive mnemonics/registers, `.` and `//` comments, forward `BASE` resolution, and valid object record output. |
| [`test/actual/03_pass1_errors.asm`](test/actual/03_pass1_errors.asm) | Pass 1 error handling: duplicate symbol detection, invalid opcode, missing/non-numeric `RESW`/`RESB` counts, and malformed `BYTE` constants with object code suppression. |
| [`test/actual/04_pass2_errors.asm`](test/actual/04_pass2_errors.asm) | Pass 2 error handling: invalid registers, out-of-range `SHIFTL`/`SVC` operands, undefined symbols, out-of-range immediates/displacements, invalid `WORD` values, and missing `END` symbol with object code suppression. |

### Developmental Tests ([`/test`](test/))
* Includes incremental test files used during development to verify `OPTAB` lookup, `LOCCTR` tracking, PC/Base displacement boundaries, literal pools, and record formatting.

---

## 6. CLI Run Screenshots ([`/screenshot`](screenshot/))

* **Run 1 — Valid SIC/XE Assembly (`01_GOOD.asm`):** [`screenshot/run1.png`](screenshot/run1.png)
* **Run 2 — Lowercase & Comment Handling (`02_lowercase_and_comments.asm`):** [`screenshot/run2.png`](screenshot/run2.png)
* **Run 3 — Pass 1 Error Diagnostics (`03_pass1_errors.asm`):** [`screenshot/run3.png`](screenshot/run3.png)
* **Run 4 — Pass 2 Error Diagnostics (`04_pass2_errors.asm`):** [`screenshot/run4.png`](screenshot/run4.png)

---

## 7. Key Development Increments

* `chore`: Initialized private repository structure (`/src`, `/test`, `/test/actual`, `/screenshot`) and baseline project documentation.
* `feat`: Implemented Pass 1 line parsing, `OPTAB` lookup, `LOCCTR` calculation, `SYMTAB` insertion, and literal pool (`LITTAB`) tracking.
* `feat`: Implemented Pass 2 instruction encoding for Formats 1–4, PC-relative and Base-relative addressing, and `H`/`T`/`M`/`E` record generation.
* `fix`: Added CLI `argv[1]` file input support, forward-referenced `BASE` resolution, strict operand/range diagnostics, and object code suppression on errors.