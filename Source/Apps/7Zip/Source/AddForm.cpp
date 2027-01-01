////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _7ZIP_ADDFORM_CPP_
#define _7ZIP_ADDFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    AddForm, see AddForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "AddForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//sPath: the suggestion, with its directory.
AddForm::AddForm(const char *sPath)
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
bool AddForm::Result(char *sOut, ADDOPTIONS *pOptions)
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

void AddForm::OnOk(Component *pSender)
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

void AddForm::OnCancel(Component *pSender)
{
	this->Close();
}

//The name gets the extension of the format. Only .7z can have a password.
void AddForm::OnFormat(Component *pSender)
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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
