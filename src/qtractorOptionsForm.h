// qtractorOptionsForm.h
//
/****************************************************************************
   Copyright (C) 2005-2026, rncbc aka Rui Nuno Capela. All rights reserved.

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License
   as published by the Free Software Foundation; either version 2
   of the License, or (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License along
   with this program; if not, write to the Free Software Foundation, Inc.,
   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

*****************************************************************************/

#ifndef __qtractorOptionsForm_h
#define __qtractorOptionsForm_h

#include "ui_qtractorOptionsForm.h"


// Forward declarations...
class qtractorOptions;
class qtractorTimeScale;
class qtractorMidiImportExtender;

class QSettings;

class QRegularExpressionValidator;
class Qstyle;


//----------------------------------------------------------------------------
// qtractorOptionsForm -- UI wrapper form.

class qtractorOptionsForm : public QDialog
{
	Q_OBJECT

public:

	// Constructor.
	qtractorOptionsForm(QWidget *pParent = nullptr);
	// Destructor.
	~qtractorOptionsForm();

	void setOptions(qtractorOptions *pOptions);
	qtractorOptions *options() const;

	// Spacial meter colors dirty flag.
	bool isDirtyMeterColors() const;

	// Spacial custom color/style themes dirty flag.
	bool isDirtyCustomColors() const;

protected slots:

	void accept();
	void reject();
	void changed();
	void audioCaptureTypeChanged(int);
	void audioCaptureLatencyChanged(int);
	void chooseMetroBarFilename();
	void chooseMetroBeatFilename();
	void updateMetroNoteNames();
	void displayFormatChanged(int);
	void editCustomColorThemes();
	void changeAudioMeterLevel(int);
	void changeMidiMeterLevel(int);
	void changeAudioMeterColor(const QString&);
	void changeMidiMeterColor(const QString&);
	void chooseAudioMeterColor();
	void chooseMidiMeterColor();
	void resetMeterColors();
	void customColorThemeChanged(int);
	void customStyleThemeChanged(int);
	void customStyleSheetChanged(int);
	void customIconsThemeChanged(int);
	void chooseCustomIconsTheme();
	void chooseCustomStyleSheet();
	void customThemeNameChanged(const QString&);
	void openCustomTheme();
	void saveCustomTheme();
	void deleteCustomTheme();
	void choosePluginType(int);
	void changePluginPath(const QString&);
	void choosePluginPath();
	void selectPluginPath();
	void addPluginPath();
	void removePluginPath();
	void moveUpPluginPath();
	void moveDownPluginPath();
	void chooseLv2PresetDir();
	void changePluginBlacklist(const QString&);
	void choosePluginBlacklist();
	void selectPluginBlacklist();
	void addPluginBlacklist();
	void removePluginBlacklist();
	void clearPluginBlacklist();
	void chooseMessagesFont();
	void chooseMessagesLogPath();
	void chooseSessionTemplatePath();
	void showMidiImportDialog();
	void changeOscServer();
	void changeOscActionsItem(QListWidgetItem *);
	void changeOscActions();
	void checkOscActions();
	void uncheckOscActions();
	void resetOscActions();
	void refreshOscActions();
	void stabilizeForm();

protected:

	// Browse for an existing audio filename.
	QString getOpenAudioFileName(
		const QString& sTitle, const QString& sFilename);

	// Special combo-box color item helpers.
	void updateColorText(QLineEdit *pLineEdit, const QColor& color);

	// Custom color/style themes settlers.
	void resetCustomColorThemes(const QString& sCustomColorTheme);
	void resetCustomStyleThemes(const QString& sCustomStyleTheme);

	// Custom theme preset file setter/getter.
	void setCustomThemeFile(const QString& sName, const QString& sFilename);
	QString customThemeFile(const QString& sName) const;

	// Custom theme preset file loader/saver.
	bool loadCustomThemeFile(const QString& sFilename);
	bool saveCustomThemeFile(const QString& sFilename) const;

	// Custom theme preset repopulator.
	void resetCustomThemes(const QString& sCustomTheme);

	// Custom theme preset file I/O helpers.
	QStringList customThemesList() const;

	// Update Save/Delete button enabled states.
	void updateCustomThemes();

	// Custom theme preview helpers.
	void previewCustomColorTheme(const QString& sColorTheme);
	void previewCustomStyleTheme(const QString& sStyleTheme);
	void previewCustomStyleSheet(const QString& sStyleSheet);
	void previewCustomIconsTheme(const QString& sIconsTheme);

	// Session format ext/suffix table initializer.
	static void initSessionFormats();

private:

	// The Qt-designer UI struct...
	Ui::qtractorOptionsForm m_ui;

	// Instance variables...
	qtractorOptions *m_pOptions;

	qtractorTimeScale *m_pTimeScale;

	// Meter colors.
	QColor *m_paAudioMeterColors;
	QColor *m_paMidiMeterColors;

	int m_iDirtyCount;

	int m_iDirtyMeterColors;

	int m_iDirtyCustomTheme;
	int m_iDirtyCustomColors;

	QRegularExpressionValidator *m_pCustomValidator;

	QStyle *m_pCustomStyle;

	// Plug-ins path cache.
	QStringList m_ladspaPaths;
	QStringList m_dssiPaths;
	QStringList m_vst2Paths;
	QStringList m_vst3Paths;
	QStringList m_clapPaths;
	QStringList m_lv2Paths;

	int m_iDirtyLadspaPaths;
	int m_iDirtyDssiPaths;
	int m_iDirtyVst2Paths;
	int m_iDirtyVst3Paths;
	int m_iDirtyClapPaths;
	int m_iDirtyLv2Paths;

	int m_iDirtyBlacklist;

	// Midi import settings handler.
	qtractorMidiImportExtender *m_pMidiImportExtender;

	int  m_iDirtyOscServer;
	int  m_iDirtyOscActions;

	bool m_bOldOscServer;
	int  m_iOldOscServerPort;

	QHash<QAction *, bool> m_oscActions;
};


#endif	// __qtractorOptionsForm_h


// end of qtractorOptionsForm.h
