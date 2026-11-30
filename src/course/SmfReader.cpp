/*!
    @file           SmfReader.cpp

    @brief          See SmfReader.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see SmfReader.h).
*/

#include "SmfReader.h"

#include <QFile>
#include <QMap>
#include <algorithm>
#include <cmath>

namespace pbcourse {

double MidiSong::totalQuarters() const
{
    qint64 end = 0;
    for (const MidiNote& n : notes)
        end = std::max(end, n.start + n.length);
    return double(end) / ticksPerQuarter;
}

namespace {

struct Cursor
{
    const unsigned char* data;
    qint64 pos;
    qint64 end;
    bool ok = true;

    bool has(qint64 n) const { return pos + n <= end; }
    int u8()
    {
        if (!has(1)) { ok = false; return 0; }
        return data[pos++];
    }
    quint32 u32()
    {
        if (!has(4)) { ok = false; return 0; }
        quint32 v = (quint32(data[pos]) << 24) | (quint32(data[pos + 1]) << 16) | (quint32(data[pos + 2]) << 8) | data[pos + 3];
        pos += 4;
        return v;
    }
    int u16()
    {
        if (!has(2)) { ok = false; return 0; }
        int v = (data[pos] << 8) | data[pos + 1];
        pos += 2;
        return v;
    }
    quint32 vlq()
    {
        quint32 v = 0;
        for (int i = 0; i < 4; ++i) {
            if (!has(1)) { ok = false; return 0; }
            const int b = data[pos++];
            v = (v << 7) | (b & 0x7F);
            if (!(b & 0x80))
                return v;
        }
        ok = false;
        return 0;
    }
};

bool fail(QString* error, const QString& why)
{
    if (error)
        *error = why;
    return false;
}

} // namespace

bool readSmf(const QByteArray& bytes, MidiSong* song, QString* error)
{
    *song = MidiSong();
    if (bytes.size() < 14 || bytes.left(4) != "MThd")
        return fail(error, QStringLiteral("Not a MIDI file"));
    Cursor c{reinterpret_cast<const unsigned char*>(bytes.constData()), 4, bytes.size()};
    const quint32 headerLength = c.u32();
    const int format = c.u16();
    const int trackCount = c.u16();
    const int division = c.u16();
    if (headerLength != 6 || (format != 0 && format != 1) || (division & 0x8000) || division == 0)
        return fail(error, QStringLiteral("Unsupported MIDI file (only type 0 and 1 with ticks per quarter note)"));
    if (trackCount > 256)
        return fail(error, QStringLiteral("Too many tracks"));
    song->ticksPerQuarter = division;
    song->trackCount = trackCount;
    constexpr qint64 kMaxNotes = 200000;

    for (int t = 0; t < trackCount; ++t) {
        if (!c.has(8) || bytes.mid(int(c.pos), 4) != "MTrk")
            return fail(error, QStringLiteral("Missing track %1").arg(t + 1));
        c.pos += 4;
        const quint32 size = c.u32();
        const qint64 end = c.pos + size;
        if (end > bytes.size())
            return fail(error, QStringLiteral("Track %1 is cut off").arg(t + 1));
        Cursor tr{c.data, c.pos, end};
        qint64 tick = 0;
        int running = -1;
        QMap<int, QPair<qint64, int>> active;   // (channel << 8 | pitch) -> (start, velocity)
        while (tr.pos < tr.end && tr.ok) {
            tick += tr.vlq();
            if (!tr.ok || tr.pos >= tr.end)
                break;
            int status = tr.data[tr.pos];
            if (status == 0xFF) {
                ++tr.pos;
                const int kind = tr.u8();
                const quint32 len = tr.vlq();
                if (!tr.ok || !tr.has(len))
                    return fail(error, QStringLiteral("Damaged meta event in track %1").arg(t + 1));
                const unsigned char* body = tr.data + tr.pos;
                if (kind == 0x51 && len == 3) {
                    const int micros = (body[0] << 16) | (body[1] << 8) | body[2];
                    if (micros > 0)
                        song->tempos.append({tick, micros});
                } else if (kind == 0x58 && len >= 2) {
                    song->timeSignatures.append({tick, body[0], 1 << std::min<int>(body[1], 6)});
                } else if ((kind == 0x05 || kind == 0x01) && len > 0) {
                    song->lyrics.append({tick, QString::fromUtf8(reinterpret_cast<const char*>(body), int(len))});
                }
                tr.pos += len;
                if (kind == 0x2F)
                    break;
                continue;
            }
            if (status == 0xF0 || status == 0xF7) {
                ++tr.pos;
                const quint32 len = tr.vlq();
                if (!tr.ok || !tr.has(len))
                    return fail(error, QStringLiteral("Damaged system exclusive event"));
                tr.pos += len;
                continue;
            }
            if (status & 0x80) {
                running = status;
                ++tr.pos;
            } else if (running < 0) {
                return fail(error, QStringLiteral("Data without a status byte"));
            }
            const int kind = running & 0xF0;
            const int channel = running & 0x0F;
            const int count = (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
            const int d1 = tr.u8();
            const int d2 = count == 2 ? tr.u8() : 0;
            if (!tr.ok)
                return fail(error, QStringLiteral("Cut-off event in track %1").arg(t + 1));
            if (kind == 0xB0 && d1 == 64)
                song->pedal.append({tick, d2, channel});
            const int key = (channel << 8) | d1;
            if (kind == 0x90 && d2 > 0) {
                active[key] = {tick, d2};
            } else if (kind == 0x80 || (kind == 0x90 && d2 == 0)) {
                auto it = active.find(key);
                if (it != active.end()) {
                    MidiNote n;
                    n.start = it.value().first;
                    n.length = tick - it.value().first;
                    n.pitch = d1;
                    n.velocity = it.value().second;
                    n.channel = channel;
                    n.track = t;
                    song->notes.append(n);
                    active.erase(it);
                    if (song->notes.size() > kMaxNotes)
                        return fail(error, QStringLiteral("Too many notes"));
                }
            }
        }
        if (!tr.ok)
            return fail(error, QStringLiteral("Damaged track %1").arg(t + 1));
        c.pos = end;
    }
    std::stable_sort(song->notes.begin(), song->notes.end());
    return true;
}

bool readSmfFile(const QString& path, MidiSong* song, QString* error)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return fail(error, QStringLiteral("Cannot open %1").arg(path));
    return readSmf(f.readAll(), song, error);
}

namespace {

void putVlq(QByteArray& out, quint32 v)
{
    char buf[5];
    int n = 0;
    buf[n++] = char(v & 0x7F);
    v >>= 7;
    while (v) {
        buf[n++] = char((v & 0x7F) | 0x80);
        v >>= 7;
    }
    while (n)
        out.append(buf[--n]);
}

void putMeta(QByteArray& out, quint32 delta, int kind, const QByteArray& data)
{
    putVlq(out, delta);
    out.append(char(0xFF));
    out.append(char(kind));
    putVlq(out, quint32(data.size()));
    out.append(data);
}

QByteArray chunk(const char* id, const QByteArray& body)
{
    QByteArray out(id, 4);
    const quint32 n = quint32(body.size());
    out.append(char(n >> 24)).append(char(n >> 16)).append(char(n >> 8)).append(char(n));
    out.append(body);
    return out;
}

} // namespace

QByteArray writeSmf(const QList<SmfTrack>& tracks, int ticksPerQuarter, double bpm, int numerator, int denominator,
                    const QString& title)
{
    QByteArray conductor;
    putMeta(conductor, 0, 0x03, title.isEmpty() ? QByteArray("conductor") : title.toUtf8());
    const int micros = int(std::lround(60000000.0 / bpm));
    putMeta(conductor, 0, 0x51, QByteArray() + char(micros >> 16) + char(micros >> 8) + char(micros));
    int dd = 0;
    while ((1 << dd) < denominator && dd < 6)
        ++dd;
    putMeta(conductor, 0, 0x58, QByteArray() + char(numerator) + char(dd) + char(24) + char(8));
    putMeta(conductor, 0, 0x2F, QByteArray());

    QByteArray header;
    const int n = 1 + tracks.size();
    header.append(char(0)).append(char(1)).append(char(n >> 8)).append(char(n)).append(char(ticksPerQuarter >> 8))
        .append(char(ticksPerQuarter));
    // header chunk: length 6 = format (2) + track count (2) + division (2)
    QByteArray out;
    out = QByteArray("MThd") + QByteArray::fromHex("00000006") + header;
    out.append(chunk("MTrk", conductor));

    for (const SmfTrack& t : tracks) {
        struct Ev { qint64 tick; int order; QByteArray bytes; };
        QList<Ev> events;
        const int ch = t.channel & 0x0F;
        for (const MidiNote& note : t.notes) {
            events.append({note.start, 3, QByteArray() + char(0x90 | ch) + char(note.pitch) + char(std::max(1, note.velocity))});
            events.append({note.start + note.length, 0, QByteArray() + char(0x80 | ch) + char(note.pitch) + char(0)});
        }
        for (const auto& p : t.pedal) {
            events.append({p.first, 1, QByteArray() + char(0xB0 | ch) + char(64) + char(127)});
            events.append({p.second, 0, QByteArray() + char(0xB0 | ch) + char(64) + char(0)});
        }
        std::stable_sort(events.begin(), events.end(), [](const Ev& a, const Ev& b) {
            return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;
        });
        QByteArray tb;
        if (!t.name.isEmpty())
            putMeta(tb, 0, 0x03, t.name.toUtf8());
        tb.append(char(0)).append(char(0xC0 | ch)).append(char(0));
        qint64 last = 0;
        for (const Ev& e : events) {
            putVlq(tb, quint32(e.tick - last));
            tb.append(e.bytes);
            last = e.tick;
        }
        putMeta(tb, 0, 0x2F, QByteArray());
        out.append(chunk("MTrk", tb));
    }
    return out;
}

} // namespace pbcourse
