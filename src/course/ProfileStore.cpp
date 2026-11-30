/*!
    @file           ProfileStore.cpp

    @brief          See ProfileStore.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see ProfileStore.h).
*/

#include "ProfileStore.h"

#include <QAtomicInt>
#include <QJsonArray>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

namespace pbcourse {

namespace {

QAtomicInt g_connectionCounter;

const char* const kMigration1[] = {
    "CREATE TABLE schema_version (version INTEGER NOT NULL)",
    "INSERT INTO schema_version (version) VALUES (0)",
    "CREATE TABLE leerling ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT, naam TEXT NOT NULL, aangemaakt TEXT NOT NULL,"
    "  avatar TEXT, kleur TEXT, profieltype TEXT NOT NULL DEFAULT 'volwassene',"
    "  kindermodus INTEGER NOT NULL DEFAULT 0,"
    "  laatste_level TEXT, laatste_sublevel TEXT, laatste_spoor TEXT, laatste_oefening TEXT, laatste_sessie TEXT)",
    "CREATE TABLE poging ("
    "  id INTEGER PRIMARY KEY AUTOINCREMENT, leerling_id INTEGER NOT NULL REFERENCES leerling(id) ON DELETE CASCADE,"
    "  oefening_id TEXT NOT NULL, start TEXT NOT NULL, tempo INTEGER, score REAL, sterren INTEGER)",
    "CREATE INDEX poging_leerling ON poging(leerling_id, start)",
    "CREATE TABLE gebeurtenis ("
    "  poging_id INTEGER NOT NULL REFERENCES poging(id) ON DELETE CASCADE,"
    "  leerling_id INTEGER NOT NULL, speler_id INTEGER NOT NULL DEFAULT 0, volgnummer INTEGER NOT NULL, hand TEXT,"
    "  verwacht_noot INTEGER, gespeeld_noot INTEGER, verwacht_tijd_ms INTEGER, gespeeld_tijd_ms INTEGER,"
    "  duur_ms INTEGER, velocity INTEGER, handeling TEXT)",
    "CREATE INDEX gebeurtenis_poging ON gebeurtenis(poging_id)",
    "CREATE TABLE item_stat ("
    "  leerling_id INTEGER NOT NULL REFERENCES leerling(id) ON DELETE CASCADE,"
    "  item_type TEXT NOT NULL, item_sleutel TEXT NOT NULL, pogingen INTEGER NOT NULL, fouten INTEGER NOT NULL,"
    "  ema_fout REAL NOT NULL, ema_timing REAL NOT NULL, ema_aarzeling REAL NOT NULL,"
    "  doos INTEGER NOT NULL DEFAULT 1, volgende_herhaling TEXT,"
    "  PRIMARY KEY (leerling_id, item_type, item_sleutel))",
    "CREATE TABLE sublevel_voortgang ("
    "  leerling_id INTEGER NOT NULL REFERENCES leerling(id) ON DELETE CASCADE,"
    "  level TEXT NOT NULL, sublevel TEXT NOT NULL, spoor TEXT NOT NULL, hulpniveau INTEGER NOT NULL,"
    "  sterren INTEGER NOT NULL, laatste_score REAL, pogingen INTEGER NOT NULL,"
    "  PRIMARY KEY (leerling_id, level, sublevel))",
    "CREATE TABLE sessie (id INTEGER PRIMARY KEY AUTOINCREMENT, type TEXT NOT NULL DEFAULT 'solo',"
    "  begin TEXT NOT NULL, einde TEXT)",
    "CREATE TABLE sessie_speler ("
    "  sessie_id INTEGER NOT NULL REFERENCES sessie(id) ON DELETE CASCADE,"
    "  leerling_id INTEGER NOT NULL REFERENCES leerling(id) ON DELETE CASCADE,"
    "  rol TEXT, instrument TEXT, apparaat TEXT, kleur TEXT, score REAL,"
    "  PRIMARY KEY (sessie_id, leerling_id))",
    "CREATE TABLE voorkeur ("
    "  leerling_id INTEGER NOT NULL REFERENCES leerling(id) ON DELETE CASCADE,"
    "  sleutel TEXT NOT NULL, waarde TEXT, PRIMARY KEY (leerling_id, sleutel))",
};

const char* const kMigration2[] = {
    "CREATE TABLE import_bestand ("
    "  leerling_id INTEGER NOT NULL REFERENCES leerling(id) ON DELETE CASCADE,"
    "  bestand_hash TEXT NOT NULL, titel TEXT, instellingen TEXT, midi_pad TEXT, aangemaakt TEXT NOT NULL,"
    "  PRIMARY KEY (leerling_id, bestand_hash, instellingen))",
};

QString trackToString(Track t) { return t == Track::Supported ? QStringLiteral("ondersteund") : QStringLiteral("snel"); }
Track trackFromString(const QString& s) { return s == QLatin1String("ondersteund") ? Track::Supported : Track::Fast; }

} // namespace

class ProfileStore::Private
{
public:
    QString path;
    QString connection;
    QSqlDatabase db;
    int schema = 0;

    bool exec(const QString& sql, const QVariantList& args = {}) const
    {
        QSqlQuery q(db);
        q.prepare(sql);
        for (const QVariant& a : args)
            q.addBindValue(a);
        return q.exec();
    }
};

ProfileStore::ProfileStore(const QString& databasePath) : d(new Private)
{
    d->path = databasePath;
    d->connection = QStringLiteral("pbcourse-profile-%1").arg(g_connectionCounter.fetchAndAddRelaxed(1));
}

ProfileStore::~ProfileStore()
{
    if (d->db.isValid()) {
        d->db.close();
        d->db = QSqlDatabase();
        QSqlDatabase::removeDatabase(d->connection);
    }
    delete d;
}

bool ProfileStore::open(QString* error)
{
    d->db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), d->connection);
    d->db.setDatabaseName(d->path);
    if (!d->db.open()) {
        if (error)
            *error = d->db.lastError().text();
        return false;
    }
    d->exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    // current version (0 when the database is new)
    int version = 0;
    QSqlQuery q(d->db);
    if (q.exec(QStringLiteral("SELECT version FROM schema_version")) && q.next())
        version = q.value(0).toInt();

    if (version > currentSchemaVersion()) {
        if (error)
            *error = QStringLiteral("The profile database is newer than this program (version %1)").arg(version);
        return false;
    }
    if (version < 1) {
        d->db.transaction();
        for (const char* sql : kMigration1) {
            if (!d->exec(QString::fromLatin1(sql))) {
                if (error)
                    *error = d->db.lastError().text();
                d->db.rollback();
                return false;
            }
        }
        d->exec(QStringLiteral("UPDATE schema_version SET version = 1"));
        d->db.commit();
        version = 1;
    }
    if (version < 2) {
        d->db.transaction();
        for (const char* sql : kMigration2) {
            if (!d->exec(QString::fromLatin1(sql))) {
                if (error)
                    *error = d->db.lastError().text();
                d->db.rollback();
                return false;
            }
        }
        d->exec(QStringLiteral("UPDATE schema_version SET version = 2"));
        d->db.commit();
        version = 2;
    }
    d->schema = version;
    return true;
}

bool ProfileStore::isOpen() const { return d->db.isValid() && d->db.isOpen(); }
int ProfileStore::schemaVersion() const { return d->schema; }

// ------------------------------------------------------------------ profiles

int ProfileStore::createProfile(const QString& name, const QString& type, const QString& avatar, const QString& color)
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("INSERT INTO leerling (naam, aangemaakt, avatar, kleur, profieltype, kindermodus) "
                             "VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(name);
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    q.addBindValue(avatar);
    q.addBindValue(color);
    q.addBindValue(type);
    q.addBindValue(type == QLatin1String("kind") ? 1 : 0);
    if (!q.exec())
        return 0;
    return q.lastInsertId().toInt();
}

QList<Profile> ProfileStore::profiles() const
{
    QList<Profile> out;
    QSqlQuery q(d->db);
    q.exec(QStringLiteral("SELECT id, naam, avatar, kleur, profieltype, kindermodus, aangemaakt FROM leerling ORDER BY id"));
    while (q.next()) {
        Profile p;
        p.id = q.value(0).toInt();
        p.name = q.value(1).toString();
        p.avatar = q.value(2).toString();
        p.color = q.value(3).toString();
        p.type = q.value(4).toString();
        p.childMode = q.value(5).toInt() != 0;
        p.created = QDateTime::fromString(q.value(6).toString(), Qt::ISODate);
        out.append(p);
    }
    return out;
}

bool ProfileStore::renameProfile(int id, const QString& name)
{
    return d->exec(QStringLiteral("UPDATE leerling SET naam = ? WHERE id = ?"), {name, id});
}

bool ProfileStore::setChildMode(int id, bool on)
{
    return d->exec(QStringLiteral("UPDATE leerling SET kindermodus = ? WHERE id = ?"), {on ? 1 : 0, id});
}

bool ProfileStore::deleteProfile(int id)
{
    // foreign keys cascade; gebeurtenis rows go with their poging
    d->db.transaction();
    bool ok = d->exec(QStringLiteral("DELETE FROM gebeurtenis WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM poging WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM item_stat WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM sublevel_voortgang WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM sessie_speler WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM voorkeur WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM import_bestand WHERE leerling_id = ?"), {id});
    ok = ok && d->exec(QStringLiteral("DELETE FROM leerling WHERE id = ?"), {id});
    if (ok)
        d->db.commit();
    else
        d->db.rollback();
    return ok;
}

// ------------------------------------------------------------------ resume

bool ProfileStore::saveResume(int profileId, const ResumePoint& p)
{
    return d->exec(QStringLiteral("UPDATE leerling SET laatste_level = ?, laatste_sublevel = ?, laatste_spoor = ?, "
                                  "laatste_oefening = ?, laatste_sessie = ? WHERE id = ?"),
                   {p.level, p.sublevel, trackToString(p.track), p.exercise,
                    (p.lastSession.isValid() ? p.lastSession : QDateTime::currentDateTimeUtc()).toString(Qt::ISODate),
                    profileId});
}

ResumePoint ProfileStore::resume(int profileId) const
{
    ResumePoint r;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT laatste_level, laatste_sublevel, laatste_spoor, laatste_oefening, laatste_sessie "
                             "FROM leerling WHERE id = ?"));
    q.addBindValue(profileId);
    if (q.exec() && q.next()) {
        r.level = q.value(0).toString();
        r.sublevel = q.value(1).toString();
        r.track = trackFromString(q.value(2).toString());
        r.exercise = q.value(3).toString();
        r.lastSession = QDateTime::fromString(q.value(4).toString(), Qt::ISODate);
    }
    return r;
}

// ------------------------------------------------------------------ progress

bool ProfileStore::saveSublevelProgress(int profileId, const SublevelProgress& p)
{
    return d->exec(QStringLiteral("INSERT OR REPLACE INTO sublevel_voortgang (leerling_id, level, sublevel, spoor, "
                                  "hulpniveau, sterren, laatste_score, pogingen) VALUES (?, ?, ?, ?, ?, ?, ?, ?)"),
                   {profileId, p.level, p.sublevel, trackToString(p.track), p.helpLevel, p.stars, p.lastScore, p.attempts});
}

SublevelProgress ProfileStore::sublevelProgress(int profileId, const QString& level, const QString& sublevel) const
{
    SublevelProgress p;
    p.level = level;
    p.sublevel = sublevel;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT spoor, hulpniveau, sterren, laatste_score, pogingen FROM sublevel_voortgang "
                             "WHERE leerling_id = ? AND level = ? AND sublevel = ?"));
    q.addBindValue(profileId);
    q.addBindValue(level);
    q.addBindValue(sublevel);
    if (q.exec() && q.next()) {
        p.track = trackFromString(q.value(0).toString());
        p.helpLevel = q.value(1).toInt();
        p.stars = q.value(2).toInt();
        p.lastScore = q.value(3).toDouble();
        p.attempts = q.value(4).toInt();
    }
    return p;
}

int ProfileStore::levelStars(int profileId, const QString& level) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(sterren), 0) FROM sublevel_voortgang WHERE leerling_id = ? AND level = ?"));
    q.addBindValue(profileId);
    q.addBindValue(level);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

int ProfileStore::totalStars(int profileId) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(sterren), 0) FROM sublevel_voortgang WHERE leerling_id = ?"));
    q.addBindValue(profileId);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

bool ProfileStore::levelComplete(int profileId, const QString& level) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM sublevel_voortgang WHERE leerling_id = ? AND level = ? "
                             "AND sublevel IN ('A','B','C') AND sterren >= 1"));
    q.addBindValue(profileId);
    q.addBindValue(level);
    return q.exec() && q.next() && q.value(0).toInt() == 3;
}

// ------------------------------------------------------------------ attempts

int ProfileStore::recordAttempt(int profileId, const QString& exerciseId, int tempo, double score, int stars)
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("INSERT INTO poging (leerling_id, oefening_id, start, tempo, score, sterren) "
                             "VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(profileId);
    q.addBindValue(exerciseId);
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    q.addBindValue(tempo);
    q.addBindValue(score);
    q.addBindValue(stars);
    return q.exec() ? q.lastInsertId().toInt() : 0;
}

bool ProfileStore::recordEvents(int attemptId, int profileId, const QList<NoteEvent>& events)
{
    if (attemptId <= 0)
        return false;
    d->db.transaction();
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("INSERT INTO gebeurtenis (poging_id, leerling_id, speler_id, volgnummer, hand, verwacht_noot, "
                             "gespeeld_noot, verwacht_tijd_ms, gespeeld_tijd_ms, duur_ms, velocity, handeling) "
                             "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    for (const NoteEvent& e : events) {
        q.addBindValue(attemptId);
        q.addBindValue(profileId);
        q.addBindValue(e.playerId);
        q.addBindValue(e.sequence);
        q.addBindValue(e.hand);
        q.addBindValue(e.expectedNote);
        q.addBindValue(e.playedNote);
        q.addBindValue(e.expectedTimeMs);
        q.addBindValue(e.playedTimeMs);
        q.addBindValue(e.durationMs);
        q.addBindValue(e.velocity);
        q.addBindValue(e.action);
        if (!q.exec()) {
            d->db.rollback();
            return false;
        }
    }
    return d->db.commit();
}

int ProfileStore::attemptCount(int profileId) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM poging WHERE leerling_id = ?"));
    q.addBindValue(profileId);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

int ProfileStore::eventCount(int attemptId) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM gebeurtenis WHERE poging_id = ?"));
    q.addBindValue(attemptId);
    return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
}

// ------------------------------------------------------------------ item stats

ItemStat ProfileStore::itemStat(int profileId, const QString& itemType, const QString& itemKey) const
{
    ItemStat s;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT pogingen, fouten, ema_fout, ema_timing, ema_aarzeling, doos FROM item_stat "
                             "WHERE leerling_id = ? AND item_type = ? AND item_sleutel = ?"));
    q.addBindValue(profileId);
    q.addBindValue(itemType);
    q.addBindValue(itemKey);
    if (q.exec() && q.next()) {
        s.attempts = q.value(0).toInt();
        s.errors = q.value(1).toInt();
        s.emaError = q.value(2).toDouble();
        s.emaTiming = q.value(3).toDouble();
        s.emaHesitation = q.value(4).toDouble();
        s.box = q.value(5).toInt();
    }
    return s;
}

bool ProfileStore::saveItemStat(int profileId, const QString& itemType, const QString& itemKey, const ItemStat& s,
                                const QDate& nextReview)
{
    return d->exec(QStringLiteral("INSERT OR REPLACE INTO item_stat (leerling_id, item_type, item_sleutel, pogingen, fouten, "
                                  "ema_fout, ema_timing, ema_aarzeling, doos, volgende_herhaling) "
                                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"),
                   {profileId, itemType, itemKey, s.attempts, s.errors, s.emaError, s.emaTiming, s.emaHesitation, s.box,
                    nextReview.isValid() ? nextReview.toString(Qt::ISODate) : QString()});
}

std::map<ItemKey, ItemStat> ProfileStore::allItemStats(int profileId) const
{
    std::map<ItemKey, ItemStat> out;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT item_type, item_sleutel, pogingen, fouten, ema_fout, ema_timing, ema_aarzeling, doos "
                             "FROM item_stat WHERE leerling_id = ?"));
    q.addBindValue(profileId);
    if (!q.exec())
        return out;
    while (q.next()) {
        ItemStat s;
        s.attempts = q.value(2).toInt();
        s.errors = q.value(3).toInt();
        s.emaError = q.value(4).toDouble();
        s.emaTiming = q.value(5).toDouble();
        s.emaHesitation = q.value(6).toDouble();
        s.box = q.value(7).toInt();
        out[{q.value(0).toString().toStdString(), q.value(1).toString().toStdString()}] = s;
    }
    return out;
}

QList<ItemKey> ProfileStore::dueItems(int profileId, const QDate& today) const
{
    QList<ItemKey> out;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT item_type, item_sleutel FROM item_stat WHERE leerling_id = ? AND volgende_herhaling IS NOT NULL "
                             "AND volgende_herhaling != '' AND volgende_herhaling <= ? ORDER BY volgende_herhaling, item_type, item_sleutel"));
    q.addBindValue(profileId);
    q.addBindValue(today.toString(Qt::ISODate));
    if (q.exec())
        while (q.next())
            out.append({q.value(0).toString().toStdString(), q.value(1).toString().toStdString()});
    return out;
}

// ------------------------------------------------------------------ imports

bool ProfileStore::recordImport(int profileId, const ImportRecord& r)
{
    return d->exec(QStringLiteral("INSERT OR REPLACE INTO import_bestand (leerling_id, bestand_hash, titel, instellingen, midi_pad, "
                                  "aangemaakt) VALUES (?, ?, ?, ?, ?, ?)"),
                   {profileId, r.hash, r.title, r.settingsJson, r.midiPath,
                    (r.created.isValid() ? r.created : QDateTime::currentDateTimeUtc()).toString(Qt::ISODate)});
}

QList<ProfileStore::ImportRecord> ProfileStore::imports(int profileId) const
{
    QList<ImportRecord> out;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT bestand_hash, titel, instellingen, midi_pad, aangemaakt FROM import_bestand "
                             "WHERE leerling_id = ? ORDER BY aangemaakt DESC"));
    q.addBindValue(profileId);
    if (q.exec())
        while (q.next())
            out.append({q.value(0).toString(), q.value(1).toString(), q.value(2).toString(), q.value(3).toString(),
                        QDateTime::fromString(q.value(4).toString(), Qt::ISODate)});
    return out;
}

// ------------------------------------------------------------------ sessions

int ProfileStore::startSession(const QString& type)
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("INSERT INTO sessie (type, begin) VALUES (?, ?)"));
    q.addBindValue(type);
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    return q.exec() ? q.lastInsertId().toInt() : 0;
}

bool ProfileStore::addSessionPlayer(int sessionId, const SessionPlayer& p)
{
    return d->exec(QStringLiteral("INSERT OR REPLACE INTO sessie_speler (sessie_id, leerling_id, rol, instrument, apparaat, kleur, score) "
                                  "VALUES (?, ?, ?, ?, ?, ?, ?)"),
                   {sessionId, p.profileId, p.role, p.instrument, p.device, p.color, p.score});
}

bool ProfileStore::finishSession(int sessionId)
{
    return d->exec(QStringLiteral("UPDATE sessie SET einde = ? WHERE id = ?"),
                   {QDateTime::currentDateTimeUtc().toString(Qt::ISODate), sessionId});
}

QString ProfileStore::sessionType(int sessionId) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT type FROM sessie WHERE id = ?"));
    q.addBindValue(sessionId);
    return (q.exec() && q.next()) ? q.value(0).toString() : QString();
}

QList<ProfileStore::SessionPlayer> ProfileStore::sessionPlayers(int sessionId) const
{
    QList<SessionPlayer> out;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT leerling_id, rol, instrument, apparaat, kleur, score FROM sessie_speler WHERE sessie_id = ? ORDER BY rowid"));
    q.addBindValue(sessionId);
    if (q.exec())
        while (q.next())
            out.append({q.value(0).toInt(), q.value(1).toString(), q.value(2).toString(), q.value(3).toString(),
                        q.value(4).toString(), q.value(5).toDouble()});
    return out;
}

// ------------------------------------------------------------------ preferences

bool ProfileStore::setPreference(int profileId, const QString& key, const QString& value)
{
    return d->exec(QStringLiteral("INSERT OR REPLACE INTO voorkeur (leerling_id, sleutel, waarde) VALUES (?, ?, ?)"),
                   {profileId, key, value});
}

QString ProfileStore::preference(int profileId, const QString& key, const QString& defaultValue) const
{
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT waarde FROM voorkeur WHERE leerling_id = ? AND sleutel = ?"));
    q.addBindValue(profileId);
    q.addBindValue(key);
    return (q.exec() && q.next()) ? q.value(0).toString() : defaultValue;
}

QList<QDate> ProfileStore::practiceDays(int profileId) const
{
    QList<QDate> out;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT DISTINCT substr(start, 1, 10) FROM poging WHERE leerling_id = ? ORDER BY 1"));
    q.addBindValue(profileId);
    if (q.exec())
        while (q.next())
            out.append(QDate::fromString(q.value(0).toString(), Qt::ISODate));
    return out;
}

// ------------------------------------------------------------------ export

QJsonObject ProfileStore::exportProfile(int profileId) const
{
    QJsonObject root;
    for (const Profile& p : profiles()) {
        if (p.id != profileId)
            continue;
        root[QStringLiteral("naam")] = p.name;
        root[QStringLiteral("profieltype")] = p.type;
        root[QStringLiteral("aangemaakt")] = p.created.toString(Qt::ISODate);
    }
    QJsonArray sub;
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT level, sublevel, spoor, hulpniveau, sterren, laatste_score, pogingen "
                             "FROM sublevel_voortgang WHERE leerling_id = ? ORDER BY level, sublevel"));
    q.addBindValue(profileId);
    if (q.exec())
        while (q.next())
            sub.append(QJsonObject{{QStringLiteral("level"), q.value(0).toString()}, {QStringLiteral("sublevel"), q.value(1).toString()},
                                   {QStringLiteral("spoor"), q.value(2).toString()}, {QStringLiteral("hulpniveau"), q.value(3).toInt()},
                                   {QStringLiteral("sterren"), q.value(4).toInt()}, {QStringLiteral("laatste_score"), q.value(5).toDouble()},
                                   {QStringLiteral("pogingen"), q.value(6).toInt()}});
    root[QStringLiteral("sublevel_voortgang")] = sub;
    QJsonArray items;
    for (const auto& kv : allItemStats(profileId))
        items.append(QJsonObject{{QStringLiteral("type"), QString::fromStdString(kv.first.first)},
                                 {QStringLiteral("sleutel"), QString::fromStdString(kv.first.second)},
                                 {QStringLiteral("pogingen"), kv.second.attempts}, {QStringLiteral("fouten"), kv.second.errors},
                                 {QStringLiteral("ema_fout"), kv.second.emaError}, {QStringLiteral("doos"), kv.second.box}});
    root[QStringLiteral("items")] = items;
    root[QStringLiteral("versie")] = currentSchemaVersion();
    return root;
}

QString ProfileStore::exportAttemptsCsv(int profileId) const
{
    QString csv = QStringLiteral("poging_id,oefening_id,start,tempo,score,sterren\n");
    QSqlQuery q(d->db);
    q.prepare(QStringLiteral("SELECT id, oefening_id, start, tempo, score, sterren FROM poging WHERE leerling_id = ? ORDER BY id"));
    q.addBindValue(profileId);
    if (q.exec())
        while (q.next())
            csv += QStringLiteral("%1,%2,%3,%4,%5,%6\n").arg(q.value(0).toInt()).arg(q.value(1).toString(), q.value(2).toString())
                       .arg(q.value(3).toInt()).arg(q.value(4).toDouble()).arg(q.value(5).toInt());
    return csv;
}

} // namespace pbcourse
