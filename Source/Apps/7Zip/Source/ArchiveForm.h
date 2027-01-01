////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _7ZIP_ARCHIVEFORM_H_
#define _7ZIP_ARCHIVEFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ArchiveForm: the form of ArchiveForm.form.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Commands.h"
#include "Common/Forms/FileDialog.h"
#include "Common/FileTools/Shortcut.h"
#include "ArchiveFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//Where files are extracted to, to open or drag them: a directory of this process in Temp next to the application.
void TemporaryDirectory(char *sOut);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class ArchiveForm : public ArchiveFormDesign {
public:
	ArchiveForm(void);
	void Load(const char *sPath);

protected:
	virtual void OnMenuOpening(Component *pSender);
	virtual void OnNew(Component *pSender);
	virtual void OnOpen(Component *pSender);
	virtual void OnAdd(Component *pSender);
	virtual void OnExtract(Component *pSender);
	virtual void OnTest(Component *pSender);
	virtual void OnUp(Component *pSender);
	virtual void OnActivated(Component *pSender);
	virtual void OnExit(Component *pSender);
	virtual void OnAbout(Component *pSender);

private:
	bool CanAdd(void);
	void Enable(void);
	bool AskFiles(PathList *pOut);
	void AddFiles(const PathList *pSources);
	void OnDropped(Component *pSender);
	void OnDrag(Component *pSender);
	void Selected(PathList *pOut);
	int RowOf(const char *sPath);
	void SetRow(int iRow, const ARCHIVEITEM *pItem, const char *sName, bool bDirectory);
	void Fill(void);
	Archive Opened;
	char sIn[APPLICATION_MAX_PATH];	//The directory of the archive that is displayed, "" for the top.
	PathList Rows;					//The path in the archive of each row.
	uint uOpened;					//Files that were opened.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
