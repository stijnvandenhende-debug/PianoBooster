/*!
    @file           GuiCourseDialog.h

    @brief          "Leerroute": profile choice, level map with stars, starting an exercise, and the
                    friendly result window after an exercise.

    Works on a CourseSession (src/course/CourseSession.h) that is owned by the main window, so
    progress survives closing the dialog. See docs/leerschema.md.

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

#include "course/CourseSession.h"
#include "course/PicoArt.h"

class CSettings;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTreeWidget;

class GuiCourseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GuiCourseDialog(QWidget* parent = nullptr);
    ~GuiCourseDialog() override;

    /// Shows the level map for `session`. Returns false if the session is not open.
    bool init(CSettings* settings, pbcourse::CourseSession* session);

    /// Where curriculum.json is searched: PB_CONTENT_DIR, next to the program, in the data dir, in the source tree.
    static QString findCurriculumFile();
    static QString profileDatabasePath();
    /// Opens the session (curriculum + profile database) and tells the user if that fails.
    static bool openSession(pbcourse::CourseSession* session, QWidget* parent);

    /// Starts an exercise: loads its music file in the main view. Returns false (and tells why) if it cannot.
    static bool startExercise(QWidget* parent, CSettings* settings, pbcourse::CourseSession* session,
                              const pbcourse::Exercise& e);

    /// "Continue": the warm-up question first (when due), then the exercise to continue with.
    /// Returns true if an exercise was started.
    static bool resume(QWidget* parent, CSettings* settings, pbcourse::CourseSession* session);

    enum class ResultChoice { Next, TryAgain, Stop };
    /// The friendly result window: stars, one tip in plain language, never a red cross.
    static ResultChoice showResult(QWidget* parent, const pbcourse::CourseSession& session, const pbcourse::Outcome& outcome,
                                   pbcourse::PicoMode pico = pbcourse::PicoMode::Many, const QColor& picoColor = QColor("#3D5AFE"));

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
    int currentProfileId() const;
    QString selectedLevelId() const;
    pbcourse::Track currentTrack() const;

    CSettings* m_settings = nullptr;
    pbcourse::CourseSession* m_session = nullptr;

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
