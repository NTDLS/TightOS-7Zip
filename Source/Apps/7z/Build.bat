@ECHO OFF
REM 7z, the command line of 7-Zip. See 7z.vdproj: the files of the LZMA SDK are its links.
CALL "%~dp0..\..\Common\BuildApplication.bat" "%~dp07z.vdproj" %*
