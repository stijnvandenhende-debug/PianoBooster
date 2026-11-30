/*!
    @file           Curriculum.cpp

    @brief          See Curriculum.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see Curriculum.h).
*/

#include "Curriculum.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace pbcourse {

namespace {

QList<int> intList(const QJsonValue& v)
{
    QList<int> out;
    for (const QJsonValue& x : v.toArray())
        out.append(x.toInt());
    return out;
}

QStringList stringList(const QJsonValue& v)
{
    QStringList out;
    for (const QJsonValue& x : v.toArray())
        out.append(x.toString());
    return out;
}

bool fail(QString* error, const QString& message)
{
    if (error)
        *error = message;
    return false;
}

} // namespace

bool Curriculum::load(const QString& jsonPath, QString* error)
{
    m_phases.clear();
    m_levels.clear();
    m_exercises.clear();
    m_songs.clear();

    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, QStringLiteral("Cannot open %1").arg(jsonPath));
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (doc.isNull() || !doc.isObject())
        return fail(error, QStringLiteral("Invalid JSON in %1: %2").arg(jsonPath, parseError.errorString()));
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("versie")).toInt() != 1)
        return fail(error, QStringLiteral("Unsupported curriculum version"));

    // content/curriculum/curriculum.json -> content/
    m_contentDir = QFileInfo(jsonPath).absoluteDir().absoluteFilePath(QStringLiteral(".."));
    m_contentDir = QDir::cleanPath(m_contentDir);

    for (const QJsonValue& v : root.value(QStringLiteral("fases")).toArray()) {
        const QJsonObject o = v.toObject();
        Phase p;
        p.id = o.value(QStringLiteral("id")).toInt();
        p.name = o.value(QStringLiteral("naam")).toString();
        p.levels = stringList(o.value(QStringLiteral("levels")));
        p.startTempo = o.value(QStringLiteral("starttempo")).toInt(60);
        m_phases.append(p);
    }

    for (const QJsonValue& v : root.value(QStringLiteral("levels")).toArray()) {
        const QJsonObject o = v.toObject();
        Level l;
        l.id = o.value(QStringLiteral("id")).toString();
        l.phase = o.value(QStringLiteral("fase")).toInt();
        l.name = o.value(QStringLiteral("naam")).toString();
        l.hand = o.value(QStringLiteral("hand")).toString();
        l.newNotes = intList(o.value(QStringLiteral("nieuw")).toObject().value(QStringLiteral("noten")));
        l.knownNotes = intList(o.value(QStringLiteral("bekende_noten")));
        l.startTempo = o.value(QStringLiteral("starttempo")).toInt(60);
        l.startTempoSupported = o.value(QStringLiteral("starttempo_ondersteund")).toInt(l.startTempo - 15);
        l.songs = stringList(o.value(QStringLiteral("liedjes")));
        l.complete = o.value(QStringLiteral("inhoud_status")).toString() == QLatin1String("volledig");
        l.tip = o.value(QStringLiteral("let_op")).toString();
        if (l.id.isEmpty())
            return fail(error, QStringLiteral("A level without id"));
        m_levels.append(l);
    }

    for (const QJsonValue& v : root.value(QStringLiteral("oefeningen")).toArray()) {
        const QJsonObject o = v.toObject();
        Exercise e;
        e.id = o.value(QStringLiteral("id")).toString();
        e.level = o.value(QStringLiteral("level")).toString();
        e.sublevel = o.value(QStringLiteral("sublevel")).toString();
        e.track = o.value(QStringLiteral("spoor")).toString() == QLatin1String("ondersteund") ? Track::Supported
                                                                                              : Track::Fast;
        e.type = o.value(QStringLiteral("type")).toString();
        e.name = o.value(QStringLiteral("naam")).toString();
        e.mode = o.value(QStringLiteral("modus")).toString();
        e.helpLevel = o.value(QStringLiteral("hulpniveau_standaard")).toInt(2);
        e.tempo = o.value(QStringLiteral("tempo")).toInt(0);
        e.threshold = o.value(QStringLiteral("drempel")).toInt(0);
        e.optionalForFastTrack = o.value(QStringLiteral("optioneel_voor_snel_spoor")).toBool();
        e.songId = o.value(QStringLiteral("liedje")).toString();
        for (const QJsonValue& p : o.value(QStringLiteral("stukjes")).toArray()) {
            const QJsonArray pair = p.toArray();
            if (pair.size() == 2)
                e.pieces.append({pair.at(0).toInt(), pair.at(1).toInt()});
        }
        m_exercises.append(e);
    }

    for (const QJsonValue& v : root.value(QStringLiteral("liedjes")).toArray()) {
        const QJsonObject o = v.toObject();
        Song s;
        s.id = o.value(QStringLiteral("id")).toString();
        s.title = o.value(QStringLiteral("titel")).toString();
        s.status = o.value(QStringLiteral("status")).toString();
        s.ships = o.value(QStringLiteral("levert_mee")).toBool();
        s.levelHint = o.value(QStringLiteral("richtniveau")).toInt(0);
        for (const QJsonValue& vv : o.value(QStringLiteral("versies")).toArray()) {
            const QJsonObject vo = vv.toObject();
            SongVersion sv;
            sv.label = vo.value(QStringLiteral("label")).toString();
            sv.level = vo.value(QStringLiteral("level")).toInt();
            sv.hand = vo.value(QStringLiteral("hand")).toString();
            sv.position = vo.value(QStringLiteral("positie")).toString();
            sv.bars = vo.value(QStringLiteral("maten")).toDouble();
            sv.timeSignature = vo.value(QStringLiteral("maatsoort")).toString();
            sv.midi = vo.value(QStringLiteral("midi")).toString();
            sv.annotation = vo.value(QStringLiteral("annotatie")).toString();
            s.versions.append(sv);
        }
        m_songs.append(s);
    }
    if (m_levels.isEmpty())
        return fail(error, QStringLiteral("The curriculum contains no levels"));
    return true;
}

const Level* Curriculum::level(const QString& id) const
{
    for (const Level& l : m_levels)
        if (l.id == id)
            return &l;
    return nullptr;
}

const Song* Curriculum::song(const QString& id) const
{
    for (const Song& s : m_songs)
        if (s.id == id)
            return &s;
    return nullptr;
}

const Level* Curriculum::nextLevel(const QString& id) const
{
    for (int i = 0; i + 1 < m_levels.size(); ++i)
        if (m_levels[i].id == id)
            return &m_levels[i + 1];
    return nullptr;
}

const Level* Curriculum::previousLevel(const QString& id) const
{
    for (int i = 1; i < m_levels.size(); ++i)
        if (m_levels[i].id == id)
            return &m_levels[i - 1];
    return nullptr;
}

QList<Exercise> Curriculum::exercisesFor(const QString& levelId, Track track, const QString& sublevel) const
{
    QList<Exercise> out;
    for (const Exercise& e : m_exercises)
        if (e.level == levelId && e.track == track && (sublevel.isEmpty() || e.sublevel == sublevel))
            out.append(e);
    return out;
}

const SongVersion* Curriculum::versionFor(const QString& songId, const QString& hand, int level) const
{
    const Song* s = song(songId);
    if (!s)
        return nullptr;
    const SongVersion* best = nullptr;
    for (const SongVersion& v : s->versions)
        if (v.hand == hand && v.level <= level && (!best || v.level >= best->level))
            best = &v;
    return best;
}

QString Curriculum::absolutePath(const QString& relative) const
{
    return QDir(m_contentDir).absoluteFilePath(relative);
}

} // namespace pbcourse
