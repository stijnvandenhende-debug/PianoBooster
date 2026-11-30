/*!
    @file           ProfileStore.h

    @brief          SQLite storage of student profiles and progress (local only, no accounts).

    Tables follow docs/leerschema.md: leerling, poging, gebeurtenis, item_stat,
    sublevel_voortgang, sessie, sessie_speler, voorkeur. Every table that holds student
    data has a leerling_id, so profiles never share data. The schema is versioned with
    migrations (table schema_version). Never call this from the real-time MIDI path:
    gather events in memory (or in a lock-free queue) and write them after an exercise.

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

#ifndef PROFILESTORE_H
#define PROFILESTORE_H

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariant>

#include "CourseRules.h"

namespace pbcourse {

struct Profile
{
    int id = 0;
    QString name;
    QString avatar;
    QString color;
    QString type;            ///< "kind", "volwassene" or "terugkeerder"
    bool childMode = false;
    QDateTime created;
};

struct ResumePoint
{
    QString level;           ///< e.g. "4"
    QString sublevel;        ///< "A", "B" or "C"
    Track track = Track::Fast;
    QString exercise;        ///< last exercise id
    QDateTime lastSession;
    bool valid() const { return !level.isEmpty(); }
};

struct SublevelProgress
{
    QString level;
    QString sublevel;
    Track track = Track::Fast;
    int helpLevel = 2;
    int stars = 0;
    double lastScore = 0;
    int attempts = 0;
};

/// One expected/played note of an attempt (table gebeurtenis).
struct NoteEvent
{
    int sequence = 0;
    QString hand;            ///< "RH" or "LH"
    int expectedNote = -1;
    int playedNote = -1;     ///< -1 = missed
    int expectedTimeMs = 0;
    int playedTimeMs = 0;
    int durationMs = 0;
    int velocity = 0;
    QString action;          ///< e.g. "noot", "sprong", "positiewissel"
    int playerId = 0;        ///< 0 = the profile of the attempt (solo)
};

class ProfileStore
{
public:
    static constexpr int currentSchemaVersion() { return 2; }

    explicit ProfileStore(const QString& databasePath);
    ~ProfileStore();
    ProfileStore(const ProfileStore&) = delete;
    ProfileStore& operator=(const ProfileStore&) = delete;

    /// Open (and create or migrate) the database. Use ":memory:" for tests.
    bool open(QString* error = nullptr);
    bool isOpen() const;
    int schemaVersion() const;

    // --- profiles
    int createProfile(const QString& name, const QString& type = QStringLiteral("volwassene"),
                      const QString& avatar = QString(), const QString& color = QString());
    QList<Profile> profiles() const;
    bool renameProfile(int id, const QString& name);
    bool setChildMode(int id, bool on);
    /// Deletes the profile and ALL its data (progress, attempts, items, preferences).
    bool deleteProfile(int id);

    // --- resume ("Speel verder")
    bool saveResume(int profileId, const ResumePoint& point);
    ResumePoint resume(int profileId) const;

    // --- progress per sublevel
    bool saveSublevelProgress(int profileId, const SublevelProgress& p);
    SublevelProgress sublevelProgress(int profileId, const QString& level, const QString& sublevel) const;
    /// Total stars (0..9 per level) of a level over its sublevels A, B and C.
    int levelStars(int profileId, const QString& level) const;
    int totalStars(int profileId) const;
    /// The level badge counts only when all three sublevel stars are earned.
    bool levelComplete(int profileId, const QString& level) const;

    // --- attempts and events
    int recordAttempt(int profileId, const QString& exerciseId, int tempo, double score, int stars);
    bool recordEvents(int attemptId, int profileId, const QList<NoteEvent>& events);
    int attemptCount(int profileId) const;
    int eventCount(int attemptId) const;

    // --- item statistics and review boxes
    ItemStat itemStat(int profileId, const QString& itemType, const QString& itemKey) const;
    bool saveItemStat(int profileId, const QString& itemType, const QString& itemKey, const ItemStat& stat,
                      const QDate& nextReview);
    std::map<ItemKey, ItemStat> allItemStats(int profileId) const;
    /// Items whose review date is today or earlier (oldest first).
    QList<ItemKey> dueItems(int profileId, const QDate& today) const;

    // --- imported (simplified) files of a profile; the original stays where the student keeps it
    struct ImportRecord { QString hash, title, settingsJson, midiPath; QDateTime created; };
    bool recordImport(int profileId, const ImportRecord& r);
    QList<ImportRecord> imports(int profileId) const;

    // --- play sessions (solo or together); players of a duo keep their own scores
    struct SessionPlayer { int profileId = 0; QString role, instrument, device, color; double score = 0; };
    int startSession(const QString& type);                       ///< "solo" or "duo"
    bool addSessionPlayer(int sessionId, const SessionPlayer& p);
    bool finishSession(int sessionId);
    QString sessionType(int sessionId) const;
    QList<SessionPlayer> sessionPlayers(int sessionId) const;

    // --- preferences per profile (theme, button size, lights, guide mode, ...)
    bool setPreference(int profileId, const QString& key, const QString& value);
    QString preference(int profileId, const QString& key, const QString& defaultValue = QString()) const;

    // --- practice days (for streaks)
    QList<QDate> practiceDays(int profileId) const;

    // --- export for backup or a teacher (JSON), CSV of the attempts
    QJsonObject exportProfile(int profileId) const;
    QString exportAttemptsCsv(int profileId) const;

private:
    class Private;
    Private* d;
};

} // namespace pbcourse

#endif // PROFILESTORE_H
