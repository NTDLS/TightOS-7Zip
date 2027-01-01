////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _7ZIP_ARCHIVEFORM_CPP_
#define _7ZIP_ARCHIVEFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ArchiveForm, see ArchiveForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "ArchiveForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void TemporaryDirectory(char *sOut)
{
	char sDirectory[APPLICATION_MAX_PATH];
	char sTemp[APPLICATION_MAX_PATH];
	char sName[16];
	FilePaths::ParentOf(GetApplicationPath(), sDirectory);
	FilePaths::Join(sTemp, sDirectory, "Temp");
	(void)FileSystem::CreateDirectory(sTemp);
	snprintf(sName, sizeof(sName), "%u", GetProcessId());
	FilePaths::Join(sOut, sTemp, sName);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

ArchiveForm::ArchiveForm(void)
{
	this->sIn[0] = '\0';
	this->uOpened = 0;
	this->List.AddColumn("Name", 330);
	this->List.AddColumn("Size", 100, true);
	this->List.AddColumn("Modified", 180);
	this->List.SetMultiSelect(true);
	this->List.ItemDrag.Add(this, &ArchiveForm::OnDrag);
	this->FilesDropped.Add(this, &ArchiveForm::OnDropped);
	this->Fill();
}

void ArchiveForm::Load(const char *sPath)
{
	if(Commands::Open(&this->Opened, sPath, this))
	{
		this->sIn[0] = '\0';
	}
	this->Fill();
}

void ArchiveForm::OnMenuOpening(Component *pSender)
{
	this->Enable();
}

void ArchiveForm::OnNew(Component *pSender)
{
	SaveFileDialog *pDialog = new SaveFileDialog();
	pDialog->SetExtensions(".7z;.zip");
	pDialog->SetDefaultExtension(".7z");
	if(pDialog->ShowDialog(this) == DIALOG_OK)
	{
		char sArchive[APPLICATION_MAX_PATH];
		snprintf(sArchive, sizeof(sArchive), "%s", pDialog->FileName());
		PathList Sources;
		ADDOPTIONS Options;
		if(this->AskFiles(&Sources) && Commands::AskOptions(sArchive, &Options, this) && Commands::Add(sArchive, &Sources, &Options, this))
		{
			(void)this->Opened.Open(sArchive, Options.sPassword);
			this->sIn[0] = '\0';
			this->Fill();
		}
	}
	delete pDialog;
}

void ArchiveForm::OnOpen(Component *pSender)
{
	OpenFileDialog *pDialog = new OpenFileDialog();
	pDialog->SetExtensions(".7z;.zip;.xz;.lzma;.001");
	if(pDialog->ShowDialog(this) == DIALOG_OK)
	{
		this->Load(pDialog->FileName());
	}
	delete pDialog;
}

//Into the open archive, or a new one.
void ArchiveForm::OnAdd(Component *pSender)
{
	PathList Sources;
	if(!this->CanAdd() || !this->AskFiles(&Sources))
	{
		return;
	}
	this->AddFiles(&Sources);
}

void ArchiveForm::OnExtract(Component *pSender)
{
	if(!this->Opened.Path()[0])
	{
		return;
	}
	PathList Chosen;
	this->Selected(&Chosen);
	DirectoryDialog *pDialog = new DirectoryDialog();
	char sDirectory[APPLICATION_MAX_PATH];
	FilePaths::ParentOf(this->Opened.Path(), sDirectory);
	pDialog->SetDirectory(sDirectory);
	if(pDialog->ShowDialog(this) == DIALOG_OK)
	{
		snprintf(sDirectory, sizeof(sDirectory), "%s", pDialog->FileName());
		if(Commands::Extract(&this->Opened, sDirectory, Chosen.Count() ? &Chosen : NULL, this->sIn, this))
		{
			char sText[APPLICATION_MAX_PATH + 32];
			snprintf(sText, sizeof(sText), "Extracted to %s.", sDirectory);
			this->Status.SetText(sText);
		}
	}
	delete pDialog;
}

void ArchiveForm::OnTest(Component *pSender)
{
	if(this->Opened.Path()[0] && Commands::Test(&this->Opened, this))
	{
		MessageBox::Show(this, "No errors were found.", "7-Zip", MB_OK, ICON_INFORMATION);
	}
}

void ArchiveForm::OnUp(Component *pSender)
{
	if(!this->sIn[0])
	{
		return;
	}
	char *sLast = NULL;
	for(char *sAt = this->sIn; *sAt; sAt++)
	{
		sLast = (*sAt == '\\') ? sAt : sLast;
	}
	*(sLast ? sLast : this->sIn) = '\0';
	this->Fill();
}

//A directory is displayed, a file is extracted and opened.
void ArchiveForm::OnActivated(Component *pSender)
{
	const int iRow = this->List.SelectedRow();
	if(iRow < 0 || (uint)iRow >= this->Rows.Count())
	{
		return;
	}
	char sItem[APPLICATION_MAX_PATH];
	snprintf(sItem, sizeof(sItem), "%s", this->Rows.Get(iRow));
	if(this->List.RowTag(iRow))
	{
		snprintf(this->sIn, sizeof(this->sIn), "%s", sItem);
		this->Fill();
		return;
	}
	//A directory for each, so that one that is open already is not replaced.
	char sBase[APPLICATION_MAX_PATH];
	char sTemporary[APPLICATION_MAX_PATH];
	char sNumber[16];
	TemporaryDirectory(sBase);
	(void)FileSystem::CreateDirectory(sBase);
	snprintf(sNumber, sizeof(sNumber), "%u", ++this->uOpened);
	FilePaths::Join(sTemporary, sBase, sNumber);
	PathList One;
	(void)One.Add(sItem);
	if(Commands::Extract(&this->Opened, sTemporary, &One, this->sIn, this))
	{
		char sFile[APPLICATION_MAX_PATH];
		uint uId;
		FilePaths::Join(sFile, sTemporary, FilePaths::NameOf(sItem));
		(void)FileOpener::Open(sFile, sTemporary, this, &uId);
	}
}

void ArchiveForm::OnExit(Component *pSender)
{
	this->Close();
}

void ArchiveForm::OnAbout(Component *pSender)
{
	MessageBox::Show(this, "7-Zip for TightOS.\n\n.7z archives are handled by the LZMA SDK 26.06 by Igor Pavlov, which is in the public domain. "
		"www.7-zip.org", "About 7-Zip", MB_OK, ICON_INFORMATION);
}

//An archive that can get files: a .7z file, or none yet.
bool ArchiveForm::CanAdd(void)
{
	return this->Opened.Path()[0] && FilePaths::HasExtension(this->Opened.Path(), ".7z");
}

void ArchiveForm::Enable(void)
{
	const bool bOpen = this->Opened.Path()[0] != '\0';
	this->AddItem->SetEnabled(this->CanAdd());
	this->ExtractItem->SetEnabled(bOpen);
	this->TestItem->SetEnabled(bOpen);
	this->UpItem->SetEnabled(this->sIn[0] != '\0');
	this->AddButton->SetEnabled(this->CanAdd());
	this->ExtractButton->SetEnabled(bOpen);
	this->TestButton->SetEnabled(bOpen);
	this->UpButton->SetEnabled(this->sIn[0] != '\0');
}

bool ArchiveForm::AskFiles(PathList *pOut)
{
	OpenFileDialog *pDialog = new OpenFileDialog();
	pDialog->SetMultiSelect(true);
	const bool bChosen = pDialog->ShowDialog(this) == DIALOG_OK;
	for(int iFile = 0; bChosen && iFile < pDialog->FileCount(); iFile++)
	{
		(void)pOut->Add(pDialog->FileName(iFile));
	}
	delete pDialog;
	return bChosen && pOut->Count() > 0;
}

//They go to the top directory of the archive.
void ArchiveForm::AddFiles(const PathList *pSources)
{
	char sArchive[APPLICATION_MAX_PATH];
	snprintf(sArchive, sizeof(sArchive), "%s", this->Opened.Path());
	char sPassword[ARCHIVE_PASSWORD_SIZE];
	snprintf(sPassword, sizeof(sPassword), "%s", this->Opened.Password());
	ADDOPTIONS Options;
	Options.iLevel = -1;
	snprintf(Options.sPassword, sizeof(Options.sPassword), "%s", sPassword);	//What is added is locked like the rest.
	if(Commands::Add(sArchive, pSources, &Options, this))
	{
		(void)this->Opened.Open(sArchive, sPassword);
		this->sIn[0] = '\0';
		this->Fill();
	}
}

//Files that are dropped on the form: an archive is opened when none is, otherwise they are added.
void ArchiveForm::OnDropped(Component *pSender)
{
	if(this->DragSource() || !this->DragFileCount())
	{
		return;	//Its own.
	}
	PathList Files;
	(void)Files.AddAll(this->DragFiles(), this->DragFileCount());
	if(this->CanAdd())
	{
		this->AddFiles(&Files);
	}
	else if(Files.Count() == 1 && Archive::IsArchive(Files.Get(0)))
	{
		this->Load(Files.Get(0));
	}
}

//What is selected is extracted to a temporary directory, and dragged from there.
void ArchiveForm::OnDrag(Component *pSender)
{
	PathList Chosen;
	this->Selected(&Chosen);
	if(!Chosen.Count())
	{
		return;
	}
	char sTemporary[APPLICATION_MAX_PATH];
	TemporaryDirectory(sTemporary);
	(void)FileSystem::DeleteTree(sTemporary);
	if(!Commands::Extract(&this->Opened, sTemporary, &Chosen, this->sIn, this))
	{
		return;
	}
	PathList Files;
	for(uint uPath = 0; uPath < Chosen.Count(); uPath++)
	{
		char sFile[APPLICATION_MAX_PATH];
		FilePaths::Join(sFile, sTemporary, FilePaths::NameOf(Chosen.Get(uPath)));
		(void)Files.Add(sFile);
	}
	this->DoDragFiles(&this->List, Files.All(), Files.Count());
}

void ArchiveForm::Selected(PathList *pOut)
{
	for(uint uRow = 0; uRow < this->Rows.Count(); uRow++)
	{
		if(this->List.IsSelected((int)uRow))
		{
			(void)pOut->Add(this->Rows.Get(uRow));
		}
	}
}

//The row of the item with this path, or -1.
int ArchiveForm::RowOf(const char *sPath)
{
	for(uint uRow = 0; uRow < this->Rows.Count(); uRow++)
	{
		if(strcmp(this->Rows.Get(uRow), sPath) == 0)
		{
			return (int)uRow;
		}
	}
	return -1;
}

void ArchiveForm::SetRow(int iRow, const ARCHIVEITEM *pItem, const char *sName, bool bDirectory)
{
	this->List.SetCell(iRow, 0, sName);
	this->List.SetRowIcon(iRow, bDirectory ? ICON_DIRECTORY : ICON_FILE);
	this->List.SetRowTag(iRow, bDirectory ? 1 : 0);
	if(!bDirectory)
	{
		char sSize[24];
		FileSizeText(sSize, sizeof(sSize), pItem->uSize);
		this->List.SetCell(iRow, 1, sSize);
	}
	if(pItem && pItem->Modified.uMonth)
	{
		char sTime[32];
		snprintf(sTime, sizeof(sTime), "%04u-%02u-%02u %02u:%02u", pItem->Modified.uYear, pItem->Modified.uMonth, pItem->Modified.uDay,
			pItem->Modified.uHour, pItem->Modified.uMinute);
		this->List.SetCell(iRow, 2, sTime);
	}
}

//The items of the directory sIn: the directories first. Not every directory is an item of its own.
void ArchiveForm::Fill(void)
{
	this->Rows.Clear();
	this->List.SetRowCount(0);
	const uint uLength = strlen(this->sIn);
	for(int iPass = 0; iPass < 2; iPass++)
	{
		for(uint uItem = 0; uItem < this->Opened.Count(); uItem++)
		{
			const ARCHIVEITEM *pItem = this->Opened.Get(uItem);
			const char *sName = pItem->sPath;
			if(uLength)
			{
				if(strnicmp(sName, this->sIn, uLength) != 0 || sName[uLength] != '\\')
				{
					continue;
				}
				sName += uLength + 1;
			}
			const char *sNext = sName;
			while(*sNext && *sNext != '\\')
			{
				sNext++;
			}
			const bool bDirectory = *sNext || pItem->bDirectory;
			if(bDirectory != (iPass == 0) || sNext == sName)
			{
				continue;
			}
			char sPath[APPLICATION_MAX_PATH];
			snprintf(sPath, sizeof(sPath), "%.*s", (int)(sNext - pItem->sPath), pItem->sPath);
			int iRow = bDirectory ? this->RowOf(sPath) : -1;
			if(iRow < 0)
			{
				iRow = (int)this->Rows.Count();
				(void)this->Rows.Add(sPath);
				this->List.SetRowCount(iRow + 1);
			}
			this->SetRow(iRow, *sNext ? NULL : pItem, FilePaths::NameOf(sPath), bDirectory);
		}
	}

	char sText[APPLICATION_MAX_PATH * 2];
	if(this->Opened.Path()[0])
	{
		snprintf(sText, sizeof(sText), "%s%s%s", this->Opened.Path(), this->sIn[0] ? "\\" : "", this->sIn);
		this->Place.SetText(sText);
		snprintf(sText, sizeof(sText), "%s - 7-Zip", FilePaths::NameOf(this->Opened.Path()));
		this->SetText(sText);
		char sSize[24];
		FileSizeText(sSize, sizeof(sSize), this->Opened.TotalSize());
		snprintf(sText, sizeof(sText), "%u %s here. %s in the archive.", this->Rows.Count(), (this->Rows.Count() == 1) ? "item" : "items", sSize);
		this->Status.SetText(sText);
	}
	else{
		this->Place.SetText("Open an archive, or drop one here.");
		this->SetText("7-Zip");
		this->Status.SetText("");
	}
	this->Enable();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
