/*!
    @file           GuiImportDialog.h

    @brief          "Import and simplify": choose an own MIDI file, see what it contains, move the slider
                    "Difficulty" from very easy to almost the original, see in words what changed, and play it.

    The original file is never changed or copied anywhere else than the profile folder of the student, and
    nothing is uploaded (docs/leerschema.md: rights and privacy).

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application

    PianoBooster is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    PianoBooster is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with PianoBooster.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef GUIIMPORTDIALOG_H
#define GUIIMPORTDIALOG_H

#include <QDialog>

#include "course/CourseSession.h"
#include "course/Simplifier.h"

class CSettings;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;

class GuiImportDialog : public QDialog
{
    Q_OBJECT

public:
    GuiImportDialog(QWidget* parent, CSettings* settings, pbcourse::CourseSession* session);

    /// Folder for the simplified files of the current profile (inside the application data folder).
    static QString importFolder(int profileId);

private slots:
    void onChooseFile();
    void onSettingsChanged();
    void onPlay();

private:
    void recompute();
    pbcourse::SimplifyOptions options() const;
    pbcourse::LevelProfile profile() const;

    CSettings* m_settings;
    pbcourse::CourseSession* m_session;
    QByteArray m_fileBytes;
    QString m_fileName;
    pbcourse::MidiSong m_song;
    pbcourse::SimplifyResult m_result;

    QLabel* m_fileLabel;
    QLabel* m_analysis;
    QComboBox* m_level;
    QSlider* m_difficulty;
    QLabel* m_difficultyName;
    QCheckBox* m_rightOnly;
    QSpinBox* m_startBar;
    QSpinBox* m_bars;
    QLabel* m_changes;
    QPushButton* m_play;
};

#endif // GUIIMPORTDIALOG_H
