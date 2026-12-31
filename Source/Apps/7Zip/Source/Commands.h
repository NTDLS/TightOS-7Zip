////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _SEVENZIP_COMMANDS_H_
#define _SEVENZIP_COMMANDS_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    What the form and the context menus do with archives: the questions come first, then a FileJob does the work.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Archive.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace Commands {
	//Opens it, and asks for a password when it needs one. False after a message.
	bool Open(Archive *pArchive, const char *sPath, Form *pOwner);

	//Extracts pOnly, items of the directory sIn of the archive, or everything with NULL, into sDirectory. The items land there
	//	without the directories of sIn. Asks before it replaces files. False if it failed, after a message, or was canceled.
	bool Extract(Archive *pArchive, const char *sDirectory, const PathList *pOnly, const char *sIn, Form *pOwner);
	bool Test(Archive *pArchive, Form *pOwner);
	bool Add(const char *sArchive, const PathList *pSources, const ADDOPTIONS *pOptions, Form *pOwner);

	//The name of a new archive for these, in sDirectory, with sExtension: one that is not there yet.
	void NewName(const char *sDirectory, const PathList *pSources, const char *sExtension, char *sOut);
	//Asks for the name of a new archive, with sOut as the suggestion, and for how it is made. False when canceled.
	bool AskOptions(char *sOut, ADDOPTIONS *pOptions, Form *pOwner);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
