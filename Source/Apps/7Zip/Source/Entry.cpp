////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _SEVENZIP_ENTRY_CPP_
#define _SEVENZIP_ENTRY_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    7-Zip: displays what is in an archive, extracts and makes them. The context menus start it with what to do, see Setup/7Zip.setup.

        7ZIP [archive]                          The form.
        7ZIP /extract [how] <archives...>       Extracts them next to themselves. How:
                                                    /into <directory>   There instead.
                                                    /folder             Each into a directory with its name.
                                                    /ask                Asks for the directory.
        7ZIP /add 7z|zip [how] <files...>       Makes an archive of them, next to the first. How:
                                                    /into <directory>   There instead.
                                                    /now                Does not ask for the name.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Commands.h"
#include "Common/Forms/FileDialog.h"
#include "Common/FileTools/Shortcut.h"
#include "ArchiveForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//"7ZIP /extract": returns the exit code.
static int ExtractFiles(const PathList *pArchives, const char *sInto, bool bFolder, bool bAsk)
{
	char sAsked[APPLICATION_MAX_PATH] = "";
	if(bAsk)
	{
		DirectoryDialog *pDialog = new DirectoryDialog();
		char sStart[APPLICATION_MAX_PATH];
		FilePaths::ParentOf(pArchives->Get(0), sStart);
		pDialog->SetDirectory(sStart);
		const bool bChosen = pDialog->ShowDialog(NULL) == DIALOG_OK;
		snprintf(sAsked, sizeof(sAsked), "%s", bChosen ? pDialog->FileName() : "");
		delete pDialog;
		if(!bChosen)
		{
			return 0;
		}
		sInto = sAsked;
	}
	int iResult = 0;
	Archive *pArchive = new Archive();
	for(uint uArchive = 0; uArchive < pArchives->Count(); uArchive++)
	{
		const char *sPath = pArchives->Get(uArchive);
		char sDirectory[APPLICATION_MAX_PATH];
		if(sInto)
		{
			snprintf(sDirectory, sizeof(sDirectory), "%s", sInto);
		}
		else{
			FilePaths::ParentOf(sPath, sDirectory);
		}
		if(bFolder)
		{
			char sName[FILE_MAX_NAME];
			char sBase[APPLICATION_MAX_PATH];
			snprintf(sName, sizeof(sName), "%s", FilePaths::NameOf(sPath));
			const int iDot = LastIndexOf(sName, '.');
			if(iDot > 0)
			{
				sName[iDot] = '\0';
			}
			snprintf(sBase, sizeof(sBase), "%s", sDirectory);
			FilePaths::Join(sDirectory, sBase, sName);
		}
		if(!Commands::Open(pArchive, sPath, NULL) || !Commands::Extract(pArchive, sDirectory, NULL, "", NULL))
		{
			iResult = 1;
		}
	}
	delete pArchive;
	return iResult;
}

//"7ZIP /add".
static int AddToArchive(const PathList *pSources, const char *sExtension, const char *sInto, bool bNow)
{
	char sDirectory[APPLICATION_MAX_PATH];
	char sArchive[APPLICATION_MAX_PATH];
	if(sInto)
	{
		snprintf(sDirectory, sizeof(sDirectory), "%s", sInto);
	}
	else{
		FilePaths::ParentOf(pSources->Get(0), sDirectory);
	}
	Commands::NewName(sDirectory, pSources, sExtension, sArchive);
	ADDOPTIONS Options;
	Options.iLevel = -1;
	Options.sPassword[0] = '\0';
	if(!bNow && !Commands::AskOptions(sArchive, &Options, NULL))
	{
		return 0;
	}
	return Commands::Add(sArchive, pSources, &Options, NULL) ? 0 : 1;
}

extern "C" int ApplicationMain(void)
{
	const char *sRest = GetArguments();
	PathList Files;
	char sCommand[16] = "";
	char sExtension[8] = ".7z";
	char sInto[APPLICATION_MAX_PATH] = "";
	bool bFolder = false;
	bool bAsk = false;
	bool bNow = false;
	char *sWord;
	while((sWord = TakeArgument(&sRest)) != NULL)
	{
		if(strcmpi(sWord, "/extract") == 0 || strcmpi(sWord, "/add") == 0)
		{
			snprintf(sCommand, sizeof(sCommand), "%s", sWord);
		}
		else if(strcmpi(sCommand, "/add") == 0 && !Files.Count() && (strcmpi(sWord, "7z") == 0 || strcmpi(sWord, "zip") == 0))
		{
			snprintf(sExtension, sizeof(sExtension), ".%s", (strcmpi(sWord, "zip") == 0) ? "zip" : "7z");
		}
		else if(strcmpi(sWord, "/into") == 0)
		{
			free(sWord);
			sWord = TakeArgument(&sRest);
			snprintf(sInto, sizeof(sInto), "%s", sWord ? sWord : "");
		}
		else if(strcmpi(sWord, "/folder") == 0)
		{
			bFolder = true;
		}
		else if(strcmpi(sWord, "/ask") == 0)
		{
			bAsk = true;
		}
		else if(strcmpi(sWord, "/now") == 0)
		{
			bNow = true;
		}
		else{
			(void)Files.Add(sWord);
		}
		free(sWord);
	}

	if(!Application::Initialize())
	{
		return 1;	//Not on a desktop.
	}
	if(sCommand[0])
	{
		if(!Files.Count())
		{
			return 1;
		}
		return (strcmpi(sCommand, "/add") == 0) ? AddToArchive(&Files, sExtension, sInto[0] ? sInto : NULL, bNow)
			: ExtractFiles(&Files, sInto[0] ? sInto : NULL, bFolder, bAsk);
	}
	ArchiveForm *pForm = new ArchiveForm();
	if(Files.Count())
	{
		pForm->Load(Files.Get(0));
	}
	const int iResult = Application::Run(pForm);
	delete pForm;
	char sTemporary[APPLICATION_MAX_PATH];
	TemporaryDirectory(sTemporary);
	(void)FileSystem::DeleteTree(sTemporary);	//What another application has open stays.
	return iResult;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
