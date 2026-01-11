@echo off
if not exist "bin" mkdir bin
echo Compiling...
g++ -o bin/CompressorTool.exe src/main.cpp -I include -lgdi32 -lcomdlg32 -lcomctl32 -luxtheme -static -O2
if %errorlevel% neq 0 (
    echo Compilation Failed!
    pause
    exit /b %errorlevel%
)
echo Compilation Successful!
echo Running...
start bin/CompressorTool.exe
