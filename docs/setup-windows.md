# Windows Build Setup

## 1. Install required tools

Open PowerShell as Administrator, then run:

```powershell
winget install Kitware.CMake
winget install LLVM.LLVM
```

Alternative compiler choice:

```powershell
winget install MSYS2.MSYS2
```

## 2. Reopen terminal and verify

Important:
- After installing with winget, reopen VS Code or at least reopen terminal.
- If `cmake` is still not found, use the absolute path:
	`C:\Program Files\CMake\bin\cmake.exe`

```powershell
cmake --version
clang++ --version
```

If using MSYS2 MinGW shell:

```bash
g++ --version
```

## 3. Build and run

```powershell
cmake -S . -B build
cmake --build build --config Debug
./build/Debug/mycpu_la.exe --help
./build/Debug/mycpu_la.exe --max-cycles=10 --stats
./build/Debug/mycpu_la.exe --selftest
```

## 4. Run smoke tests

```powershell
powershell -ExecutionPolicy Bypass -File tests/scripts/run_all.ps1
```
