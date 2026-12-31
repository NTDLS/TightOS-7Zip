# TightOS: 7-Zip

Port of 7-Zip for the [TightOS](https://github.com/NTDLS/TightOS-System), operating system.

It includes command line `7z`, and a UI application for `.7z` and `.zip`.

## Builing

This needs the repository `TightOS-System` next to it, or wherever the environment variable `TIGHTOS_SYSTEM` says.

- `Build.bat` builds what is in here, and `Setup\Output\7Zip-Setup.bxe`. Build `TightOS-System` first.
- `Source\Apps\7Zip.vdsln` is the Visual Dev solution, with a project for `7Zip` and one for `7z`.

The documentation is in `FileSystem\Documentation`.

`Source\Common\SevenZip\Original` has the C and C++ code of the [LZMA SDK](https://www.7-zip.org/sdk.html) 26.06 by Igor Pavlov, which is in the
public domain. It is unchanged except where it says `TIGHTOS_DRIVE_PATHS`, so that paths like `C:\Docs` work. `Port` has the few headers that it
expects and TightOS does not have.
