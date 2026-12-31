# TediOS: 7-Zip

7-Zip for TediOS: the command line `7z` of the LZMA SDK, and an application with forms for `.7z` and `.zip`. It is installed with a setup.

This needs the repository `TediOS-System` next to it, or wherever the environment variable `TEDIOS_SYSTEM` says.

- `Build.bat` builds what is in here, and `Setup\Output\7Zip-Setup.bxe`. Build `TediOS-System` first.
- `Source\Apps\7Zip.vdsln` is the Visual Dev solution, with a project for `7Zip` and one for `7z`.

The documentation is in `FileSystem\Documentation`.

`Source\Common\SevenZip\Original` has the C and C++ code of the [LZMA SDK](https://www.7-zip.org/sdk.html) 26.06 by Igor Pavlov, which is in the
public domain. It is unchanged except where it says `TEDIOS_DRIVE_PATHS`, so that paths like `C:\Docs` work. `Port` has the few headers that it
expects and TediOS does not have.
