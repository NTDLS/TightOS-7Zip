////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    See Commands.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Commands.h"
#include "AddFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//The password, not displayed.
class PasswordForm : public Form {
public:
	PasswordForm(const char *sName)
	{
		char sText[FILE_MAX_NAME + 32];
		snprintf(sText, sizeof(sText), "The password of %s:", sName);
		this->SetText("7-Zip");
		this->SetBorderStyle(FORMBORDER_FIXED);
		this->SetClientSize(360, 110);
		this->SetCanMinimize(false);
		this->SetCanMaximize(false);
		this->SetShowInTaskbar(false);
		this->Prompt.SetText(sText);
		this->Prompt.SetLocation(12, 12);
		this->Add(&this->Prompt);
		this->Value.SetBounds(12, 36, 336, 22);
		this->Value.SetPasswordChar('*');
		this->Add(&this->Value);
		this->Ok.SetText("OK");
		this->Ok.SetLocation(184, 72);
		this->Add(&this->Ok);
		this->Cancel.SetText("Cancel");
		this->Cancel.SetLocation(272, 72);
		this->Add(&this->Cancel);
		this->SetAcceptButton(&this->Ok);
		this->SetCancelButton(&this->Cancel);
		this->Ok.Click.Add(this, &PasswordForm::OnOk);
		this->Cancel.Click.Add(this, &PasswordForm::OnCancel);
		this->bOk = false;
	}

	const char *Password(void) { return this->Value.Text(); }
	bool Accepted(void) { return this->bOk; }

private:
	void OnOk(Component *pSender)
	{
		this->bOk = true;
		this->Close();
	}

	void OnCancel(Component *pSender)
	{
		this->Close();
	}

	Label Prompt;
	TextBox Value;
	Button Ok;
	Button Cancel;
	bool bOk;
};

bool Commands::Open(Archive *pArchive, const char *sPath, Form *pOwner)
{
	char sArchive[APPLICATION_MAX_PATH];
	char sPassword[ARCHIVE_PASSWORD_SIZE] = "";
	snprintf(sArchive, sizeof(sArchive), "%s", sPath);
	while(!pArchive->Open(sArchive, sPassword))
	{
		if(!pArchive->NeedsPassword())
		{
			char sText[APPLICATION_MAX_PATH + ARCHIVE_ERROR_SIZE + 32];
			snprintf(sText, sizeof(sText), "%s can not be opened.\n%s", sArchive, pArchive->ErrorText());
			MessageBox::Show(pOwner, sText, "7-Zip", MB_OK, ICON_ERROR);
			return false;
		}
		PasswordForm *pForm = new PasswordForm(FilePaths::NameOf(sArchive));
		(void)pForm->ShowDialog(pOwner);
		const bool bAccepted = pForm->Accepted();
		snprintf(sPassword, sizeof(sPassword), "%s", bAccepted ? pForm->Password() : "");
		delete pForm;
		if(!bAccepted)
		{
			return false;
		}
	}
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct _tag_Archive_Work {
	Archive *pArchive;
	const char *sDirectory;
	const PathList *pOnly;
	const PathList *pSources;
	const char *sNew;
	const ADDOPTIONS *pOptions;
	bool bReplace;
} ARCHIVEWORK;

static void Report(FileJob *pJob, const char *sError)
{
	if(sError[0] && !pJob->Canceled())
	{
		pJob->Fail(sError);
	}
}

static void ExtractWork(FileJob *pJob, void *pArgument)
{
	ARCHIVEWORK *pWork = (ARCHIVEWORK *)pArgument;
	pJob->SetWhat("Extracting");
	if(!pWork->pArchive->Extract(pWork->sDirectory, pWork->pOnly, pWork->bReplace, pJob))
	{
		Report(pJob, pWork->pArchive->ErrorText());
	}
}

static void TestWork(FileJob *pJob, void *pArgument)
{
	ARCHIVEWORK *pWork = (ARCHIVEWORK *)pArgument;
	pJob->SetWhat("Testing");
	if(!pWork->pArchive->Test(pJob))
	{
		Report(pJob, pWork->pArchive->ErrorText());
	}
}

static void AddWork(FileJob *pJob, void *pArgument)
{
	ARCHIVEWORK *pWork = (ARCHIVEWORK *)pArgument;
	char sError[ARCHIVE_ERROR_SIZE];
	pJob->SetWhat("Adding");
	if(!Archive::Add(pWork->sNew, pWork->pSources, pWork->pOptions, pJob, sError))
	{
		Report(pJob, sError);
	}
}

//sItem without the directory sIn of the archive.
static const char *Below(const char *sItem, const char *sIn)
{
	const uint uLength = strlen(sIn);
	return (uLength && strnicmp(sItem, sIn, uLength) == 0 && sItem[uLength] == '\\') ? sItem + uLength + 1 : sItem;
}

//Asks once for all files that are there, not for each. False when canceled.
static bool AskReplace(Archive *pArchive, const char *sDirectory, const PathList *pOnly, const char *sIn, Form *pOwner, bool *pReplace)
{
	char sTarget[APPLICATION_MAX_PATH];
	char sText[APPLICATION_MAX_PATH + 128] = "";
	uint uExisting = 0;
	for(uint uItem = 0; uItem < pArchive->Count(); uItem++)
	{
		const ARCHIVEITEM *pItem = pArchive->Get(uItem);
		if(pItem->bDirectory || !Archive::IsChosen(pItem->sPath, pOnly))
		{
			continue;
		}
		FilePaths::Join(sTarget, sDirectory, Below(pItem->sPath, sIn));
		if(FilePaths::Exists(sTarget) && !FilePaths::IsDirectory(sTarget) && uExisting++ == 0)
		{
			snprintf(sText, sizeof(sText), "\"%s\" already exists. Replace it? No skips it.", pItem->sPath);
		}
	}
	*pReplace = true;
	if(!uExisting)
	{
		return true;
	}
	if(uExisting > 1)
	{
		snprintf(sText, sizeof(sText), "%u of the files already exist. Replace them? No skips them.", uExisting);
	}
	const int iAnswer = MessageBox::Show(pOwner, sText, "7-Zip", MB_YESNOCANCEL, ICON_QUESTION);
	*pReplace = (iAnswer == DIALOG_YES);
	return iAnswer == DIALOG_YES || iAnswer == DIALOG_NO;
}

bool Commands::Extract(Archive *pArchive, const char *sDirectory, const PathList *pOnly, const char *sIn, Form *pOwner)
{
	bool bReplace;
	if(!AskReplace(pArchive, sDirectory, pOnly, sIn, pOwner, &bReplace))
	{
		return false;
	}
	ARCHIVEWORK Work;
	memset(&Work, 0, sizeof(Work));
	Work.pArchive = pArchive;
	Work.pOnly = pOnly;
	Work.bReplace = bReplace;

	//From a directory of the archive: to a temporary one first, then what is in that directory goes where it was asked for.
	const bool bDeep = pOnly && sIn[0];
	char sTemporary[APPLICATION_MAX_PATH];
	char sBeside[APPLICATION_MAX_PATH];
	Work.sDirectory = sDirectory;
	if(bDeep)
	{
		if(!FilePaths::IsDirectory(sDirectory))
		{
			(void)FileSystem::CreateDirectory(sDirectory);
		}
		FilePaths::Join(sBeside, sDirectory, "7-Zip");
		if(!FileSystem::MakeTemporary(sBeside, sTemporary))
		{
			MessageBox::Show(pOwner, "The path is too long.", "7-Zip", MB_OK, ICON_ERROR);
			return false;
		}
		Work.sDirectory = sTemporary;
		Work.bReplace = true;
	}
	bool bCanceled = false;
	bool bDone = FileJob::Run(pOwner, "Extract", ExtractWork, &Work, &bCanceled);
	if(bDeep)
	{
		if(bDone)
		{
			for(uint uPath = 0; uPath < pOnly->Count() && bDone; uPath++)
			{
				char sFrom[APPLICATION_MAX_PATH];
				char sTo[APPLICATION_MAX_PATH];
				FilePaths::Join(sFrom, sTemporary, pOnly->Get(uPath));
				FilePaths::Join(sTo, sDirectory, Below(pOnly->Get(uPath), sIn));
				if(FilePaths::IsDirectory(sFrom))
				{
					bDone = bReplace || !FilePaths::Exists(sTo) ? FileSystem::CopyTree(sFrom, sTo) : true;
				}
				else if(bReplace || !FilePaths::Exists(sTo))
				{
					bDone = FileSystem::CopyFile(sFrom, sTo);
				}
			}
			if(!bDone)
			{
				MessageBox::Show(pOwner, FileSystem::LastErrorText(), "7-Zip", MB_OK, ICON_ERROR);
			}
		}
		(void)FileSystem::DeleteTree(sTemporary);
	}
	return bDone && !bCanceled;
}

bool Commands::Test(Archive *pArchive, Form *pOwner)
{
	ARCHIVEWORK Work;
	memset(&Work, 0, sizeof(Work));
	Work.pArchive = pArchive;
	bool bCanceled = false;
	const bool bDone = FileJob::Run(pOwner, "Test", TestWork, &Work, &bCanceled);
	return bDone && !bCanceled;
}

bool Commands::Add(const char *sArchive, const PathList *pSources, const ADDOPTIONS *pOptions, Form *pOwner)
{
	ARCHIVEWORK Work;
	memset(&Work, 0, sizeof(Work));
	Work.sNew = sArchive;
	Work.pSources = pSources;
	Work.pOptions = pOptions;
	bool bCanceled = false;
	const bool bDone = FileJob::Run(pOwner, "Add to archive", AddWork, &Work, &bCanceled);
	return bDone && !bCanceled;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void Commands::NewName(const char *sDirectory, const PathList *pSources, const char *sExtension, char *sOut)
{
	//Named after the file or directory, or after the directory that several are in. A number if there is one already.
	const char *sFirst = pSources->Get(0);
	const bool bOne = pSources->Count() == 1;
	char sParent[APPLICATION_MAX_PATH];
	char sBase[FILE_MAX_NAME];
	char sName[FILE_MAX_NAME];
	FilePaths::ParentOf(sFirst, sParent);
	snprintf(sBase, sizeof(sBase) - 16, "%s", FilePaths::NameOf(bOne ? sFirst : sParent));
	const int iDot = LastIndexOf(sBase, '.');
	if(bOne && iDot > 0 && !FilePaths::IsDirectory(sFirst))
	{
		sBase[iDot] = '\0';
	}
	if(!sBase[0])
	{
		strcpy(sBase, "Files");	//In the root directory.
	}
	snprintf(sName, sizeof(sName), "%s%s", sBase, sExtension);
	FilePaths::Join(sOut, sDirectory, sName);
	for(int iNumber = 2; FilePaths::Exists(sOut) && iNumber < 100; iNumber++)
	{
		snprintf(sName, sizeof(sName), "%s (%d)%s", sBase, iNumber, sExtension);
		FilePaths::Join(sOut, sDirectory, sName);
	}
}

//The name, the format, how hard to compress and the password of a new archive.
class AddForm : public AddFormDesign {
public:
	//sPath: the suggestion, with its directory.
	AddForm(const char *sPath)
	{
		static const char *const sLevels[] = { "Store", "Fastest", "Fast", "Normal", "Maximum", "Ultra" };
		this->SetBorderStyle(FORMBORDER_FIXED);
		this->SetCanMinimize(false);
		this->SetCanMaximize(false);
		this->SetAcceptButton(&this->Ok);
		this->SetCancelButton(&this->Cancel);
		FilePaths::ParentOf(sPath, this->sDirectory);
		this->sResult[0] = '\0';
		this->ArchiveName.SetText(FilePaths::NameOf(sPath));
		this->Password.SetPasswordChar('*');
		(void)this->Format.Add("7z");
		(void)this->Format.Add("zip");
		for(uint uLevel = 0; uLevel < sizeof(sLevels) / sizeof(sLevels[0]); uLevel++)
		{
			(void)this->Level.Add(sLevels[uLevel]);
		}
		this->Format.SetSelectedIndex(FilePaths::HasExtension(sPath, ".zip") ? 1 : 0);
		this->Level.SetSelectedIndex(3);	//Normal.
		this->Password.SetEnabled(this->Format.SelectedIndex() == 0);
		this->Format.SelectedIndexChanged.Add(this, &AddForm::OnFormat);
	}

	//False when canceled.
	bool Result(char *sOut, ADDOPTIONS *pOptions)
	{
		static const int iLevels[] = { 0, 1, 3, 5, 7, 9 };
		if(!this->sResult[0])
		{
			return false;
		}
		snprintf(sOut, APPLICATION_MAX_PATH, "%s", this->sResult);
		pOptions->iLevel = iLevels[this->Level.SelectedIndex()];
		snprintf(pOptions->sPassword, sizeof(pOptions->sPassword), "%s", (this->Format.SelectedIndex() == 0) ? this->Password.Text() : "");
		return true;
	}

protected:
	virtual void OnOk(Component *pSender)
	{
		const char *sName = this->ArchiveName.Text();
		char sPath[APPLICATION_MAX_PATH];
		if(!FilePaths::HasExtension(sName, ".7z") && !FilePaths::HasExtension(sName, ".zip"))
		{
			MessageBox::Show(this, "The name has to end in .7z or .zip.", "7-Zip", MB_OK, ICON_WARNING);
			return;
		}
		FilePaths::Join(sPath, this->sDirectory, sName);
		if(FilePaths::IsDirectory(sPath))
		{
			MessageBox::Show(this, "There is a directory with that name.", "7-Zip", MB_OK, ICON_WARNING);
			return;
		}
		if(FilePaths::Exists(sPath))
		{
			char sQuestion[FILE_MAX_NAME + 64];
			snprintf(sQuestion, sizeof(sQuestion), "\"%s\" already exists. Replace it?", sName);
			if(MessageBox::Show(this, sQuestion, "7-Zip", MB_YESNO, ICON_QUESTION) != DIALOG_YES)
			{
				return;
			}
			(void)FileSystem::DeleteFile(sPath);
		}
		snprintf(this->sResult, sizeof(this->sResult), "%s", sPath);
		this->Close();
	}

	virtual void OnCancel(Component *pSender)
	{
		this->Close();
	}

private:
	//The name gets the extension of the format. Only .7z can have a password.
	void OnFormat(Component *pSender)
	{
		const bool bZip = this->Format.SelectedIndex() == 1;
		char sName[FILE_MAX_NAME];
		snprintf(sName, sizeof(sName) - 4, "%s", this->ArchiveName.Text());
		const int iDot = LastIndexOf(sName, '.');
		if(iDot > 0 && (strcmpi(sName + iDot, ".7z") == 0 || strcmpi(sName + iDot, ".zip") == 0))
		{
			sName[iDot] = '\0';
		}
		strcat(sName, bZip ? ".zip" : ".7z");
		this->ArchiveName.SetText(sName);
		this->Password.SetEnabled(!bZip);
	}

	char sDirectory[APPLICATION_MAX_PATH];
	char sResult[APPLICATION_MAX_PATH];
};

bool Commands::AskOptions(char *sOut, ADDOPTIONS *pOptions, Form *pOwner)
{
	AddForm *pForm = new AddForm(sOut);
	(void)pForm->ShowDialog(pOwner);
	const bool bOk = pForm->Result(sOut, pOptions);
	delete pForm;
	return bOk;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
