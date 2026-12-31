////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _SEVENZIP_ARCHIVE_H_
#define _SEVENZIP_ARCHIVE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    An archive: what is in it, extracting and adding. A .zip file is read and written by the Zip library of TightOS. Everything else is
        handled by the command line of 7-Zip, 7z.bxe, which is started for each step.

    The steps can take long: they run in the thread of a FileJob, so they ask nothing and report what goes wrong to that.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Forms/Forms.h"
#include "Common/FileTools/FileJob.h"
#include "Common/FileTools/FilePaths.h"

#define ARCHIVE_PASSWORD_SIZE	128
#define ARCHIVE_ERROR_SIZE		512

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//How a new archive is made.
typedef struct _tag_Add_Options {
	int iLevel;			//0 (not compressed) to 9 (smallest), -1 for the usual.
	char sPassword[ARCHIVE_PASSWORD_SIZE];	//Only for .7z, "" for none.
} ADDOPTIONS;

//A file or directory in an archive.
typedef struct _tag_Archive_Item {
	char *sPath;			//Like "Docs\Notes.txt".
	bool bDirectory;
	ui64 uSize;
	SYSFILETIME Modified;	//uMonth is 0 if there is none.
} ARCHIVEITEM;

class Archive {
public:
	Archive(void);
	~Archive(void);

	static bool IsZip(const char *sPath);
	static bool IsArchive(const char *sPath);	//By the end of its name.

	//Reads what is in it. False with ErrorText(), and NeedsPassword() when another password could help.
	bool Open(const char *sPath, const char *sPassword);
	void Close(void);

	const char *Path(void) const { return this->sPath; }	//"" if none is open.
	uint Count(void) const { return this->uCount; }
	const ARCHIVEITEM *Get(uint uIndex) const { return &this->pItems[uIndex]; }
	ui64 TotalSize(void) const;
	bool NeedsPassword(void) const { return this->bPassword; }
	const char *Password(void) const { return this->sPassword; }
	const char *ErrorText(void) const { return this->sError; }

	//Whether this item is one of pOnly, or in one of them. All are with NULL.
	static bool IsChosen(const char *sItem, const PathList *pOnly);

	//Extracts into sDirectory, which is made if it is not there. pOnly: items of the archive, NULL for all. With bReplace files that
	//	are there are replaced, otherwise skipped.
	bool Extract(const char *sDirectory, const PathList *pOnly, bool bReplace, FileJob *pJob);
	bool Test(FileJob *pJob);

	//Puts files and directories into an archive. A .7z file that is there gets them added, a .zip file is made again.
	static bool Add(const char *sArchive, const PathList *pSources, const ADDOPTIONS *pOptions, FileJob *pJob, char *sError);

private:
	Archive(const Archive &);
	Archive &operator=(const Archive &);

	ARCHIVEITEM *NewItem(const char *sPath);
	bool OpenZip(void);
	bool Open7z(void);
	bool ExtractZip(const char *sDirectory, const PathList *pOnly, bool bReplace, bool bTest, FileJob *pJob);

	char sPath[APPLICATION_MAX_PATH];
	char sPassword[ARCHIVE_PASSWORD_SIZE];
	char sError[ARCHIVE_ERROR_SIZE];
	bool bPassword;
	ARCHIVEITEM *pItems;
	uint uCount;
	uint uRoom;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
