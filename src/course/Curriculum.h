/*!
    @file           Curriculum.h

    @brief          Loads content/curriculum/curriculum.json (phases, levels, sublevels,
                    exercises, songs) of the learning route.

    The file is produced and validated by tools/pbtool (see docs/leerschema.md and
    content/curriculum/schema.json). Only Qt Core is needed.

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

#ifndef CURRICULUM_H
#define CURRICULUM_H

#include <QList>
#include <QString>
#include <QStringList>

#include "CourseRules.h"

namespace pbcourse {

struct SongVersion
{
    QString label;       ///< e.g. "RH", "LH", "RH-G"
    int level = 0;       ///< first level where this version is available
    QString hand;        ///< RH, LH or beide
    QString position;    ///< key of the hand position, e.g. "C-RH"
    double bars = 0;
    QString timeSignature;
    QString midi;        ///< path relative to the content directory
    QString annotation;  ///< fingering sidecar, relative to the content directory
};

struct Song
{
    QString id;
    QString title;
    QString status;      ///< vrij / onzeker / beschermd
    bool ships = false;  ///< status is "vrij" and a melody exists ("levert_mee")
    int levelHint = 0;
    QList<SongVersion> versions;
};

struct Exercise
{
    QString id;
    QString level;
    QString sublevel;    ///< "A", "B" or "C"
    Track track = Track::Fast;
    QString type;        ///< A..L, see the exercise types in docs/leerschema.md
    QString name;
    QString mode;        ///< wacht, quiz, ritme, tempo, mix, test, echo, ...
    int helpLevel = 2;
    int tempo = 0;
    int threshold = 0;   ///< percent needed to pass (tests and quizzes)
    bool optionalForFastTrack = false;
    QString songId;
    QList<QPair<int, int>> pieces;  ///< bar ranges "in stukjes"
};

struct Level
{
    QString id;          ///< "0.1" .. "0.8", "1" .. "60"
    int phase = 0;
    QString name;
    QString hand;        ///< RH, LH or beide
    QList<int> newNotes;
    QList<int> knownNotes;
    int startTempo = 60;
    int startTempoSupported = 45;
    QStringList songs;
    bool complete = false;  ///< false: structure only, melodies still to be written ("skelet")
    QString tip;
    int number() const { return id.toInt(); }  ///< 0 for phase-0 levels
};

struct Phase
{
    int id = 0;
    QString name;
    QStringList levels;
    int startTempo = 60;
};

class Curriculum
{
public:
    /// Load curriculum.json. Returns false and sets `error` if the file is missing or invalid.
    bool load(const QString& jsonPath, QString* error = nullptr);

    bool isLoaded() const { return !m_levels.isEmpty(); }
    const QList<Phase>& phases() const { return m_phases; }
    const QList<Level>& levels() const { return m_levels; }
    const QList<Exercise>& exercises() const { return m_exercises; }
    const QList<Song>& songs() const { return m_songs; }

    const Level* level(const QString& id) const;
    const Song* song(const QString& id) const;
    /// Level that comes after `id`, or nullptr at the end of the route.
    const Level* nextLevel(const QString& id) const;
    const Level* previousLevel(const QString& id) const;
    /// Exercises of one level on one track, in order; `sublevel` empty = all sublevels.
    QList<Exercise> exercisesFor(const QString& levelId, Track track, const QString& sublevel = QString()) const;
    /// The song version to play for a level: matching hand, highest level not above `level`.
    const SongVersion* versionFor(const QString& songId, const QString& hand, int level) const;

    /// Directory that contains curriculum/, midi/ and annotaties/ (the folder holding the json's parent).
    QString contentDir() const { return m_contentDir; }
    QString absolutePath(const QString& relative) const;

private:
    QList<Phase> m_phases;
    QList<Level> m_levels;
    QList<Exercise> m_exercises;
    QList<Song> m_songs;
    QString m_contentDir;
};

} // namespace pbcourse

#endif // CURRICULUM_H
