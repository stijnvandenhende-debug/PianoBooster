/*!
    @file           FallingBarsModel.cpp

    @brief          See FallingBarsModel.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see FallingBarsModel.h).
*/

#include "FallingBarsModel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

namespace pbcourse {

void FallingBarsModel::clear()
{
    m_bars.clear();
    m_path.clear();
    m_hasFingers = false;
    m_total = 0;
}

QString FallingBarsModel::annotationPathFor(const QString& midiPath)
{
    QString p = QDir::fromNativeSeparators(midiPath);
    const int idx = p.lastIndexOf(QStringLiteral("/midi/"));
    if (idx < 0 || !p.endsWith(QStringLiteral(".mid"), Qt::CaseInsensitive))
        return QString();
    p = p.left(idx) + QStringLiteral("/annotaties/") + p.mid(idx + 6);
    p.chop(4);
    return p + QStringLiteral(".json");
}

bool FallingBarsModel::load(const QString& midiPath, QString* error)
{
    clear();
    MidiSong song;
    if (!readSmfFile(midiPath, &song, error))
        return false;
    m_path = midiPath;
    m_quartersPerBar = song.quartersPerBar();

    // hands: with two note tracks the first is the right hand, the second the left hand; with one track the
    // notes at and above middle C are the right hand
    QList<int> tracks;
    for (const MidiNote& n : song.notes)
        if (!tracks.contains(n.track))
            tracks.append(n.track);
    std::sort(tracks.begin(), tracks.end());
    auto isRight = [&](const MidiNote& n) {
        if (tracks.size() >= 2)
            return n.track == tracks.first();
        return n.pitch >= 60;
    };

    // fingers per hand, in playing order, from the annotation (checked against the pitches)
    QList<QPair<int, int>> annRight, annLeft;   // (pitch, finger)
    // content files have their annotation in content/annotaties; an imported (simplified) file has it next to it
    QString annotationPath = annotationPathFor(midiPath);
    if (annotationPath.isEmpty() && midiPath.endsWith(QStringLiteral(".mid"), Qt::CaseInsensitive))
        annotationPath = midiPath.left(midiPath.size() - 4) + QStringLiteral(".json");
    QFile ann(annotationPath);
    if (!annotationPath.isEmpty() && ann.open(QIODevice::ReadOnly)) {
        const QJsonArray notes = QJsonDocument::fromJson(ann.readAll()).object().value(QStringLiteral("noten")).toArray();
        for (const QJsonValue& v : notes) {
            const QJsonObject o = v.toObject();
            const QPair<int, int> entry(o.value(QStringLiteral("midi")).toInt(), o.value(QStringLiteral("vinger")).toInt());
            (o.value(QStringLiteral("hand")).toString() == QLatin1String("LH") ? annLeft : annRight).append(entry);
        }
    }
    int ir = 0, il = 0;
    bool fingersOk = true;
    m_low = 127;
    m_high = 0;
    for (const MidiNote& n : song.notes) {
        Bar b;
        b.start = song.startQuarters(n);
        b.length = song.lengthQuarters(n);
        b.pitch = n.pitch;
        b.rightHand = isRight(n);
        QList<QPair<int, int>>& list = b.rightHand ? annRight : annLeft;
        int& idx = b.rightHand ? ir : il;
        if (idx < list.size()) {
            if (list[idx].first == n.pitch)
                b.finger = list[idx].second;
            else
                fingersOk = false;   // the order differs from the file: do not show wrong fingers
        }
        ++idx;
        m_low = std::min(m_low, n.pitch);
        m_high = std::max(m_high, n.pitch);
        m_bars.append(b);
    }
    if (!fingersOk)
        for (Bar& b : m_bars)
            b.finger = 0;
    m_hasFingers = fingersOk && (!annRight.isEmpty() || !annLeft.isEmpty());
    m_total = song.totalQuarters();
    if (m_bars.isEmpty()) {
        m_low = 60;
        m_high = 72;
    }
    return !m_bars.isEmpty();
}

QList<Bar> FallingBarsModel::visible(double position, double lookAhead) const
{
    QList<Bar> out;
    for (const Bar& b : m_bars) {
        if (b.start > position + lookAhead)
            break;   // notes are sorted by start
        if (b.start + b.length >= position)
            out.append(b);
    }
    return out;
}

QList<Bar> FallingBarsModel::sounding(double position) const
{
    QList<Bar> out;
    for (const Bar& b : m_bars) {
        if (b.start > position)
            break;
        if (b.start <= position && position < b.start + b.length)
            out.append(b);
    }
    return out;
}

QList<KeyBox> FallingBarsModel::keyboard(int low, int high)
{
    // whole octaves: from the C at or below `low` to the B at or above `high`
    int first = low - (low % 12);
    int last = high - (high % 12) + 11;
    first = std::max(0, first);
    last = std::min(127, last);
    static const bool white[12] = {true, false, true, false, true, true, false, true, false, true, false, true};
    int whites = 0;
    for (int p = first; p <= last; ++p)
        if (white[p % 12])
            ++whites;
    QList<KeyBox> out;
    const double w = 1.0 / whites;
    int index = 0;
    for (int p = first; p <= last; ++p)
        if (white[p % 12])
            out.append({p, false, index++ * w, w});
    index = 0;
    for (int p = first; p <= last; ++p) {
        if (white[p % 12]) {
            ++index;
        } else {
            const double bw = w * 0.6;
            out.append({p, true, index * w - bw / 2, bw});
        }
    }
    return out;
}

bool FallingBarsModel::barSpan(const Bar& b, double position, double lookAhead, double* top, double* bottom)
{
    if (lookAhead <= 0)
        return false;
    // y = 1 - (time - position) / lookAhead: the start of a bar is its bottom edge, its end the top edge
    const double yBottom = 1.0 - (b.start - position) / lookAhead;
    const double yTop = 1.0 - (b.start + b.length - position) / lookAhead;
    if (yTop > 1.0 || yBottom < 0.0)
        return false;
    *top = std::max(0.0, yTop);
    *bottom = std::min(1.0, yBottom);
    return *bottom > *top;
}

QString FallingBarsModel::noteName(int pitch, NameStyle style)
{
    static const char* letters[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const char* solfege[12] = {"do", "do#", "re", "re#", "mi", "fa", "fa#", "sol", "sol#", "la", "la#", "si"};
    if (style == NameStyle::None)
        return QString();
    return QString::fromLatin1(style == NameStyle::Letters ? letters[pitch % 12] : solfege[pitch % 12]);
}

} // namespace pbcourse
