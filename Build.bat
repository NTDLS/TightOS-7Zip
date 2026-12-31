@ECHO OFF
REM Builds 7-Zip and its setup, Setup\Output\7Zip-Setup.bxe. TediOS is where TEDIOS_SYSTEM says, or else in the directory
REM TediOS-System next to this one: build that first.
REM   Build.bat          Compiles only what has changed.
REM   Build.bat debug    The Debug build instead of Release. It goes to Obj\Debug\FileSystem.
REM   Build.bat clean    Compiles everything in here again. Also after debug: Build.bat debug clean
SETLOCAL
IF NOT DEFINED TEDIOS_SYSTEM SET TEDIOS_SYSTEM=%~dp0..\TediOS-System
IF NOT EXIST "%TEDIOS_SYSTEM%\Source\Common\BuildRepositories.bat" (
	ECHO TediOS is not in %TEDIOS_SYSTEM%. Set TEDIOS_SYSTEM to its directory.
	EXIT /B 1
)
CALL "%TEDIOS_SYSTEM%\Source\Common\BuildRepositories.bat" %* "%~dp0."
EXIT /B %ERRORLEVEL%
