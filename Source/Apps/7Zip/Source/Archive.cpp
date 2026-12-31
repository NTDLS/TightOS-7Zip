////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    See Archive.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Zip/ZipReader.h"
#include "Common/Zip/ZipWriter.h"
#include "Archive.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Running 7z.bxe.

//What it prints, one line at a time. A percentage that it overwrites in place is a line too.
typedef void (*LINE)(void *pUser, const char *sLine);

//Next to this application, or in the directory above it, where a build of TightOS has it.
static bool Find7z(char *sOut)
{
	char sDirectory[APPLICATION_MAX_PATH];
	char sParent[APPLICATION_MAX_PATH];
	FilePaths::ParentOf(GetApplicationPath(), sDirectory);
	FilePaths::Join(sOut, sDirectory, "7z.bxe");
	if(FilePaths::Exists(sOut))
	{
		return true;
	}
	FilePaths::ParentOf(sDirectory, sParent);
	FilePaths::Join(sOut, sParent, "7z.bxe");
	return FilePaths::Exists(sOut);
}

//Whether sPart is somewhere in sText.
static bool Contains(const char *sText, const char *sPart)
{
	const uint uLength = strlen(sPart);
	for(; *sText; sText++)
	{
		if(strncmp(sText, sPart, uLength) == 0)
		{
			return true;
		}
	}
	return false;
}

//Runs it with these words. False if it did not start or ended with an error, with the lines that say why in sError, or when the job was
//	canceled. sDirectory is its current directory.
static bool Run7z(const PathList *pWords, const char *sDirectory, FileJob *pJob, LINE pLine, void *pUser, char *sError)
{
	char sApplication[APPLICATION_MAX_PATH];
	sError[0] = '\0';
	if(!Find7z(sApplication))
	{
		snprintf(sError, ARCHIVE_ERROR_SIZE, "7z.bxe is missing. Install 7-Zip again.");
		return false;
	}
	char *sArguments = JoinArguments(pWords->Count(), pWords->All());
	if(!sArguments)
	{
		snprintf(sError, ARCHIVE_ERROR_SIZE, "There is not enough memory.");
		return false;
	}
	PipedProcess *pProcess = new PipedProcess();
	const uint uStarted = pProcess->Start(sApplication, sArguments, NULL, 0, sDirectory);
	free(sArguments);
	if(uStarted != PROCESS_EXITED)
	{
		snprintf(sError, ARCHIVE_ERROR_SIZE, "7z.bxe %s.", StartErrorText(uStarted));
		delete pProcess;
		return false;
	}

	char sBuffer[4096];
	char sLine[APPLICATION_MAX_PATH + 64];
	uint uLength = 0;
	bool bErrors = false;	//The lines from "ERROR" on are kept.
	bool bCanceled = false;
	while(!bCanceled)
	{
		const uint uRead = pProcess->Read(sBuffer, sizeof(sBuffer), 100);
		if(uRead == 0 || uRead == PIPE_ERROR)
		{
			break;
		}
		bCanceled = pJob && pJob->Canceled();
		if(uRead == PIPE_TIMEOUT)
		{
			continue;
		}
		for(uint uByte = 0; uByte < uRead; uByte++)
		{
			const char c = sBuffer[uByte];
			if(c != '\n' && c != '\r' && c != '\b')
			{
				if(uLength < sizeof(sLine) - 1)
				{
					sLine[uLength++] = c;
				}
				continue;
			}
			//An empty line ends a block of the list, so it is passed on. A '\r' or '\b' only goes back.
			if(uLength == 0 && c != '\n')
			{
				continue;
			}
			sLine[uLength] = '\0';
			uLength = 0;
			bErrors = bErrors || strncmp(sLine, "ERROR", 5) == 0 || Contains(sLine, "Wrong password");
			if(bErrors && sLine[0] && strlen(sError) + strlen(sLine) + 2 < ARCHIVE_ERROR_SIZE)
			{
				strcat(sError, sLine);
				strcat(sError, "\n");
			}
			if(pLine)
			{
				pLine(pUser, sLine);
			}
		}
	}
	int iExit = -1;
	uint uResult = PROCESS_EXITED;
	if(!bCanceled)
	{
		uResult = pProcess->Close(&iExit);
	}
	delete pProcess;	//Terminates it if it still runs.
	if(bCanceled)
	{
		return false;
	}
	//1 is a warning, like a file that another application has open: what could be done is done.
	if(uResult != PROCESS_EXITED || iExit > 1 || iExit < 0)
	{
		if(!sError[0])
		{
			snprintf(sError, ARCHIVE_ERROR_SIZE, "7-Zip ended with error %d.", iExit);
		}
		return false;
	}
	return true;
}

//The percentage at the start of a line like " 45% 3 - name", or -1.
static int PercentOf(const char *sLine)
{
	while(*sLine == ' ')
	{
		sLine++;
	}
	int iValue = 0;
	const char *sStart = sLine;
	while(*sLine >= '0' && *sLine <= '9')
	{
		iValue = iValue * 10 + (*sLine++ - '0');
	}
	return (sLine != sStart && *sLine == '%' && iValue <= 100) ? iValue : -1;
}

typedef struct _tag_Progress_7z {
	FileJob *pJob;
	const char *sName;
} PROGRESS7Z;

static void OnProgress7z(void *pUser, const char *sLine)
{
	PROGRESS7Z *pProgress = (PROGRESS7Z *)pUser;
	const int iPercent = PercentOf(sLine);
	if(iPercent >= 0 && pProgress->pJob)
	{
		(void)pProgress->pJob->Progress(pProgress->sName, (ui64)iPercent, 100);
	}
}

//"-p" and the password. With nothing after it, 7z does not stop to ask for one.
static bool AddPassword(PathList *pWords, const char *sPassword)
{
	char sWord[ARCHIVE_PASSWORD_SIZE + 4];
	snprintf(sWord, sizeof(sWord), "-p%s", sPassword);
	return pWords->Add(sWord);
}

static void Turn(char *sPath, char cFrom, char cTo)
{
	for(; *sPath; sPath++)
	{
		if(*sPath == cFrom)
		{
			*sPath = cTo;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Archive::Archive(void)
{
	this->pItems = NULL;
	this->uCount = 0;
	this->uRoom = 0;
	this->Close();
}

Archive::~Archive(void)
{
	this->Close();
}

void Archive::Close(void)
{
	for(uint uItem = 0; uItem < this->uCount; uItem++)
	{
		free(this->pItems[uItem].sPath);
	}
	free(this->pItems);
	this->pItems = NULL;
	this->uCount = 0;
	this->uRoom = 0;
	this->sPath[0] = '\0';
	this->sPassword[0] = '\0';
	this->sError[0] = '\0';
	this->bPassword = false;
}

bool Archive::IsZip(const char *sPath)
{
	return FilePaths::HasExtension(sPath, ".zip");
}

bool Archive::IsArchive(const char *sPath)
{
	return IsZip(sPath) || FilePaths::HasExtension(sPath, ".7z") || FilePaths::HasExtension(sPath, ".xz")
		|| FilePaths::HasExtension(sPath, ".lzma") || FilePaths::HasExtension(sPath, ".001");
}

ARCHIVEITEM *Archive::NewItem(const char *sItem)
{
	if(this->uCount == this->uRoom)
	{
		const uint uMore = this->uRoom ? this->uRoom * 2 : 128;
		ARCHIVEITEM *pMore = (ARCHIVEITEM *)realloc(this->pItems, uMore * sizeof(ARCHIVEITEM));
		if(!pMore)
		{
			return NULL;
		}
		this->pItems = pMore;
		this->uRoom = uMore;
	}
	ARCHIVEITEM *pItem = &this->pItems[this->uCount];
	memset(pItem, 0, sizeof(ARCHIVEITEM));
	pItem->sPath = DuplicateText(sItem);
	if(!pItem->sPath)
	{
		return NULL;
	}
	this->uCount++;
	return pItem;
}

ui64 Archive::TotalSize(void) const
{
	ui64 uTotal = 0;
	for(uint uItem = 0; uItem < this->uCount; uItem++)
	{
		uTotal += this->pItems[uItem].uSize;
	}
	return uTotal;
}

bool Archive::Open(const char *sArchive, const char *sWith)
{
	char sCopy[APPLICATION_MAX_PATH];
	char sSecret[ARCHIVE_PASSWORD_SIZE];
	snprintf(sCopy, sizeof(sCopy), "%s", sArchive);
	snprintf(sSecret, sizeof(sSecret), "%s", sWith);
	this->Close();
	snprintf(this->sPath, sizeof(this->sPath), "%s", sCopy);
	snprintf(this->sPassword, sizeof(this->sPassword), "%s", sSecret);
	const bool bRead = IsZip(this->sPath) ? this->OpenZip() : this->Open7z();
	if(!bRead)
	{
		this->sPath[0] = '\0';
	}
	return bRead;
}

bool Archive::OpenZip(void)
{
	ZipReader Zip;
	ZIPENTRY Entry;
	if(Zip.Open(this->sPath) != ZIP_OK)
	{
		snprintf(this->sError, sizeof(this->sError), "%s", Zip.ErrorText());
		return false;
	}
	for(uint uIndex = 0; uIndex < Zip.Count(); uIndex++)
	{
		if(!Zip.GetEntry(uIndex, &Entry))
		{
			continue;
		}
		Turn(Entry.sName, '/', '\\');
		const int iLength = strlen(Entry.sName);
		if(iLength && Entry.sName[iLength - 1] == '\\')
		{
			Entry.sName[iLength - 1] = '\0';
		}
		ARCHIVEITEM *pItem = this->NewItem(Entry.sName);
		if(!pItem)
		{
			snprintf(this->sError, sizeof(this->sError), "There is not enough memory.");
			return false;
		}
		pItem->bDirectory = Entry.bDirectory;
		pItem->uSize = Entry.uSize;
		pItem->Modified = Entry.Modified;
	}
	return true;
}

//Reading the list of "7z l -slt": after a line of "-", a block of "Name = value" lines for each item.
typedef struct _tag_List_7z {
	bool bStarted;
	bool bItem;
	ARCHIVEITEM Item;
	char sPath[APPLICATION_MAX_PATH];
	PathList Paths;
	ARCHIVEITEM *pItems;
	uint uCount;
	uint uRoom;
} LIST7Z;

static uint NumberAt(const char **psText)
{
	uint uValue = 0;
	while(**psText >= '0' && **psText <= '9')
	{
		uValue = uValue * 10 + (*(*psText)++ - '0');
	}
	if(**psText)
	{
		(*psText)++;
	}
	return uValue;
}

static void FinishItem(LIST7Z *pList)
{
	if(!pList->bItem)
	{
		return;
	}
	pList->bItem = false;
	if(pList->uCount == pList->uRoom)
	{
		const uint uMore = pList->uRoom ? pList->uRoom * 2 : 128;
		ARCHIVEITEM *pMore = (ARCHIVEITEM *)realloc(pList->pItems, uMore * sizeof(ARCHIVEITEM));
		if(!pMore)
		{
			return;
		}
		pList->pItems = pMore;
		pList->uRoom = uMore;
	}
	pList->Item.sPath = DuplicateText(pList->sPath);
	if(pList->Item.sPath)
	{
		pList->pItems[pList->uCount++] = pList->Item;
	}
}

static void OnListLine(void *pUser, const char *sLine)
{
	LIST7Z *pList = (LIST7Z *)pUser;
	if(!pList->bStarted)
	{
		pList->bStarted = strncmp(sLine, "----------", 10) == 0;
		return;
	}
	if(strncmp(sLine, "Path = ", 7) == 0)
	{
		FinishItem(pList);
		memset(&pList->Item, 0, sizeof(pList->Item));
		snprintf(pList->sPath, sizeof(pList->sPath), "%s", sLine + 7);
		Turn(pList->sPath, '/', '\\');
		pList->bItem = true;
	}
	else if(strncmp(sLine, "Size = ", 7) == 0)
	{
		for(const char *sDigit = sLine + 7; *sDigit >= '0' && *sDigit <= '9'; sDigit++)
		{
			pList->Item.uSize = pList->Item.uSize * 10 + (*sDigit - '0');
		}
	}
	else if(strncmp(sLine, "Folder = +", 10) == 0 || strncmp(sLine, "Attributes = D", 14) == 0)
	{
		pList->Item.bDirectory = true;
	}
	else if(strncmp(sLine, "Modified = ", 11) == 0 && sLine[11])
	{
		//Like "2026-12-31 02:00:00.0000000".
		const char *sAt = sLine + 11;
		pList->Item.Modified.uYear = (ushort)NumberAt(&sAt);
		pList->Item.Modified.uMonth = (byte)NumberAt(&sAt);
		pList->Item.Modified.uDay = (byte)NumberAt(&sAt);
		pList->Item.Modified.uHour = (byte)NumberAt(&sAt);
		pList->Item.Modified.uMinute = (byte)NumberAt(&sAt);
		pList->Item.Modified.uSecond = (byte)NumberAt(&sAt);
	}
}

bool Archive::Open7z(void)
{
	PathList Words;
	(void)Words.Add("l");
	(void)Words.Add("-slt");
	(void)AddPassword(&Words, this->sPassword);
	(void)Words.Add("--");
	(void)Words.Add(this->sPath);

	LIST7Z *pList = new LIST7Z;
	pList->bStarted = false;
	pList->bItem = false;
	pList->pItems = NULL;
	pList->uCount = 0;
	pList->uRoom = 0;
	const bool bRead = Run7z(&Words, NULL, NULL, OnListLine, pList, this->sError);
	FinishItem(pList);
	this->pItems = pList->pItems;
	this->uCount = pList->uCount;
	this->uRoom = pList->uRoom;
	delete pList;
	if(!bRead)
	{
		this->bPassword = Contains(this->sError, "password") || Contains(this->sError, "encrypted");
	}
	return bRead;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool Archive::IsChosen(const char *sItem, const PathList *pOnly)
{
	if(!pOnly)
	{
		return true;
	}
	for(uint uPath = 0; uPath < pOnly->Count(); uPath++)
	{
		const char *sChosen = pOnly->Get(uPath);
		const uint uLength = strlen(sChosen);
		if(strnicmp(sItem, sChosen, uLength) == 0 && (sItem[uLength] == '\0' || sItem[uLength] == '\\'))
		{
			return true;
		}
	}
	return false;
}

typedef struct _tag_Zip_Step {
	FileJob *pJob;
	ui64 uDone;		//Bytes of the files that are done.
	ui64 uFile;		//The size of the current one.
	ui64 uTotal;
} ZIPSTEP;

static bool OnZip(void *pUser, const char *sName, uint uDone, uint uTotal)
{
	ZIPSTEP *pStep = (ZIPSTEP *)pUser;
	if(uDone == 0)	//The next file.
	{
		pStep->uDone += pStep->uFile;
		pStep->uFile = uTotal;
	}
	return pStep->pJob->Progress(FilePaths::NameOf(sName), pStep->uDone + uDone, pStep->uTotal);
}

bool Archive::ExtractZip(const char *sDirectory, const PathList *pOnly, bool bReplace, bool bTest, FileJob *pJob)
{
	ZipReader Zip;
	ZIPENTRY Entry;
	char sTarget[APPLICATION_MAX_PATH];
	char sName[ZIP_MAX_NAME];
	if(Zip.Open(this->sPath) != ZIP_OK)
	{
		snprintf(this->sError, sizeof(this->sError), "%s", Zip.ErrorText());
		return false;
	}
	ZIPSTEP Step = { pJob, 0, 0, this->TotalSize() };
	bool bOk = true;
	for(uint uIndex = 0; uIndex < Zip.Count() && !pJob->Canceled(); uIndex++)
	{
		if(!Zip.GetEntry(uIndex, &Entry))
		{
			continue;
		}
		snprintf(sName, sizeof(sName), "%s", Entry.sName);
		Turn(sName, '/', '\\');
		if(!IsChosen(sName, pOnly))
		{
			continue;
		}
		if(!bTest && !bReplace && !Entry.bDirectory && Zip.GetTarget(&Entry, sDirectory, sTarget) && FilePaths::Exists(sTarget))
		{
			continue;
		}
		const uint uError = Zip.Extract(uIndex, bTest ? NULL : sDirectory, OnZip, &Step);
		if(uError != ZIP_OK && uError != ZIP_CANCELLED && bOk)
		{
			snprintf(this->sError, sizeof(this->sError), "%s: %s", Entry.sName, Zip.ErrorText());
			bOk = false;	//The others are still done.
		}
	}
	return bOk && !pJob->Canceled();
}

bool Archive::Extract(const char *sDirectory, const PathList *pOnly, bool bReplace, FileJob *pJob)
{
	this->sError[0] = '\0';
	if(!FilePaths::IsDirectory(sDirectory) && !FileSystem::CreateDirectory(sDirectory))
	{
		snprintf(this->sError, sizeof(this->sError), "%s: %s.", sDirectory, FileSystem::LastErrorText());
		return false;
	}
	if(IsZip(this->sPath))
	{
		return this->ExtractZip(sDirectory, pOnly, bReplace, false, pJob);
	}
	PathList Words;
	char sOut[APPLICATION_MAX_PATH + 4];
	snprintf(sOut, sizeof(sOut), "-o%s", sDirectory);
	(void)Words.Add("x");
	(void)Words.Add("-bsp1");
	(void)Words.Add(bReplace ? "-aoa" : "-aos");
	(void)AddPassword(&Words, this->sPassword);
	(void)Words.Add(sOut);
	(void)Words.Add("--");
	(void)Words.Add(this->sPath);
	for(uint uPath = 0; pOnly && uPath < pOnly->Count(); uPath++)
	{
		char sItem[APPLICATION_MAX_PATH];
		snprintf(sItem, sizeof(sItem), "%s", pOnly->Get(uPath));
		Turn(sItem, '\\', '/');
		(void)Words.Add(sItem);
	}
	PROGRESS7Z Progress = { pJob, FilePaths::NameOf(this->sPath) };
	return Run7z(&Words, NULL, pJob, OnProgress7z, &Progress, this->sError);
}

bool Archive::Test(FileJob *pJob)
{
	this->sError[0] = '\0';
	if(IsZip(this->sPath))
	{
		return this->ExtractZip(NULL, NULL, true, true, pJob);
	}
	PathList Words;
	(void)Words.Add("t");
	(void)Words.Add("-bsp1");
	(void)AddPassword(&Words, this->sPassword);
	(void)Words.Add("--");
	(void)Words.Add(this->sPath);
	PROGRESS7Z Progress = { pJob, FilePaths::NameOf(this->sPath) };
	return Run7z(&Words, NULL, pJob, OnProgress7z, &Progress, this->sError);
}

bool Archive::Add(const char *sArchive, const PathList *pSources, const ADDOPTIONS *pOptions, FileJob *pJob, char *sError)
{
	sError[0] = '\0';
	if(!IsZip(sArchive))
	{
		PathList Words;
		(void)Words.Add("a");
		(void)Words.Add("-bsp1");
		if(pOptions->iLevel >= 0)
		{
			char sLevel[16];
			snprintf(sLevel, sizeof(sLevel), "-mx=%d", pOptions->iLevel);
			(void)Words.Add(sLevel);
		}
		if(pOptions->sPassword[0])
		{
			(void)AddPassword(&Words, pOptions->sPassword);
			(void)Words.Add("-mhe=on");	//The names too.
		}
		(void)Words.Add("--");
		(void)Words.Add(sArchive);
		for(uint uSource = 0; uSource < pSources->Count(); uSource++)
		{
			(void)Words.Add(pSources->Get(uSource));
		}
		PROGRESS7Z Progress = { pJob, FilePaths::NameOf(sArchive) };
		const bool bThere = FilePaths::Exists(sArchive);
		const bool bAdded = Run7z(&Words, NULL, pJob, OnProgress7z, &Progress, sError);
		if(!bAdded && !bThere)
		{
			(void)FileSystem::DeleteFile(sArchive);	//Half of a new one.
		}
		return bAdded;
	}

	pJob->SetWhat("Counting the files");
	FILEOPERATION Count;
	memset(&Count, 0, sizeof(Count));
	Count.OnProgress = FileJob::OnFile;
	Count.pUserData = pJob;
	for(uint uSource = 0; uSource < pSources->Count(); uSource++)
	{
		(void)FileSystem::CountTree(pSources->Get(uSource), &Count);
	}
	pJob->SetWhat("Adding");
	ZIPSTEP Step = { pJob, 0, 0, Count.uTotal };
	ZipWriter Zip;
	Zip.SetLevel(pOptions->iLevel);
	uint uError = Zip.Create(sArchive);
	for(uint uSource = 0; uSource < pSources->Count() && uError == ZIP_OK; uSource++)
	{
		uError = Zip.Add(pSources->Get(uSource), OnZip, &Step);
	}
	if(uError == ZIP_OK)
	{
		uError = Zip.Finish();
	}
	if(uError != ZIP_OK && uError != ZIP_CANCELLED)
	{
		snprintf(sError, ARCHIVE_ERROR_SIZE, "%s", Zip.ErrorText());
	}
	return uError == ZIP_OK;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
