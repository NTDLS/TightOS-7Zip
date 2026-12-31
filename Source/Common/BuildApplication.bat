@ECHO OFF
REM Passes an application on to TediOS, which builds it. TediOS is where TEDIOS_SYSTEM says, or else in the directory TediOS-System next to this one.
SETLOCAL
IF NOT DEFINED TEDIOS_SYSTEM SET TEDIOS_SYSTEM=%~dp0..\..\..\TediOS-System
IF NOT EXIST "%TEDIOS_SYSTEM%\Source\Common\BuildApplication.bat" (
	ECHO TediOS is not in %TEDIOS_SYSTEM%. Set TEDIOS_SYSTEM to its directory.
	EXIT /B 1
)
CALL "%TEDIOS_SYSTEM%\Source\Common\BuildApplication.bat" %*
