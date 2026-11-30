/*!
    @file           GuiCourseDialog.h

    @brief          "Leerroute": profile choice, level map with stars, and starting an exercise.

    First step of the learning route interface (docs/leerschema.md): shows the levels of
    content/curriculum/curriculum.json with stars from the profile database, offers
    "Speel verder" (resume) and plays the MIDI file of the chosen exercise in the normal
    PianoBooster view. Scoring of attempts is recorded by the next step (EventLogger).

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

#ifndef GUICOURSEDIALOG_H
#define GUICOURSEDIALOG_H

#include <QDialog>
#include <memory>

#include "course/Curriculum.h"
#include "course/ProfileStore.h"

class CSettings;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class GuiCourseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GuiCourseDialog(QWidget* parent = nullptr);
    ~GuiCourseDialog() override;

    /// Returns false (and shows why) if the curriculum could not be found.
    bool init(CSettings* settings);

    /// Where curriculum.json is searched: PB_CONTENT_DIR, next to the program, in the data dir, in the source tree.
    static QString findCurriculumFile();
    static QString profileDatabasePath();

private slots:
    void onProfileChanged();
    void onNewProfile();
    void onLevelSelected();
    void onTrackChanged();
    void onPlay();
    void onResume();

private:
    void reloadProfiles();
    void fillLevels();
    void fillExercises();
    QString exercisePath(const pbcourse::Exercise& e, QString* problem) const;
    int currentProfileId() const;
    QString selectedLevelId() const;
    pbcourse::Track currentTrack() const;
    void startExercise(const pbcourse::Exercise& e);

    CSettings* m_settings = nullptr;
    pbcourse::Curriculum m_curriculum;
    std::unique_ptr<pbcourse::ProfileStore> m_store;

    QComboBox* m_profileCombo;
    QPushButton* m_newProfile;
    QLabel* m_starsLabel;
    QTreeWidget* m_levels;
    QComboBox* m_trackCombo;
    QListWidget* m_exercises;
    QLabel* m_levelInfo;
    QPushButton* m_resumeButton;
    QPushButton* m_playButton;
};

#endif // GUICOURSEDIALOG_H
