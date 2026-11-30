/*!
    @file           Duo.cpp

    @brief          See Duo.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see Duo.h).
*/

#include "Duo.h"

#include <QJsonArray>
#include <cmath>

namespace pbcourse {

const std::vector<Instrument>& instruments()
{
    static const std::vector<Instrument> list = {
        {"piano", 0, false},    {"epiano", 4, false},  {"organ", 19, false}, {"strings", 48, false}, {"guitar", 24, false},
        {"marimba", 12, false}, {"flute", 73, false},  {"bass", 32, false},  {"drums", 0, true},
    };
    return list;
}

int instrumentProgram(const QString& id)
{
    for (const Instrument& i : instruments())
        if (id == QLatin1String(i.id))
            return i.program;
    return 0;
}

QString roleToString(PlayerRole r)
{
    switch (r) {
    case PlayerRole::RightHand: return QStringLiteral("right");
    case PlayerRole::LeftHand: return QStringLiteral("left");
    case PlayerRole::BothHands: return QStringLiteral("both");
    case PlayerRole::Melody: return QStringLiteral("melody");
    case PlayerRole::Accompaniment: return QStringLiteral("accompaniment");
    }
    return QStringLiteral("right");
}

PlayerRole roleFromString(const QString& s)
{
    if (s == QLatin1String("left")) return PlayerRole::LeftHand;
    if (s == QLatin1String("both")) return PlayerRole::BothHands;
    if (s == QLatin1String("melody")) return PlayerRole::Melody;
    if (s == QLatin1String("accompaniment")) return PlayerRole::Accompaniment;
    return PlayerRole::RightHand;
}

QJsonObject DuoSetup::toJson() const
{
    QJsonObject o;
    o[QStringLiteral("mode")] = mode == PlayMode::Solo ? QStringLiteral("solo")
                                : mode == PlayMode::SplitOneKeyboard ? QStringLiteral("split") : QStringLiteral("two");
    o[QStringLiteral("splitPoint")] = splitPoint;
    o[QStringLiteral("wait")] = wait == WaitPolicy::OnBoth ? QStringLiteral("both")
                                : wait == WaitPolicy::OnOwn ? QStringLiteral("own") : QStringLiteral("go");
    QJsonArray arr;
    for (const PlayerSetup& p : players) {
        QJsonObject po;
        po[QStringLiteral("profile")] = p.profileId;
        po[QStringLiteral("role")] = roleToString(p.role);
        po[QStringLiteral("instrument")] = p.instrument;
        po[QStringLiteral("device")] = p.device;
        po[QStringLiteral("channel")] = p.channel;
        po[QStringLiteral("color")] = p.color;
        po[QStringLiteral("help")] = p.helpLevel;
        arr.append(po);
    }
    o[QStringLiteral("players")] = arr;
    return o;
}

DuoSetup DuoSetup::fromJson(const QJsonObject& o)
{
    DuoSetup s;
    const QString mode = o.value(QStringLiteral("mode")).toString();
    s.mode = mode == QLatin1String("split") ? PlayMode::SplitOneKeyboard : mode == QLatin1String("two") ? PlayMode::TwoKeyboards : PlayMode::Solo;
    s.splitPoint = o.value(QStringLiteral("splitPoint")).toInt(60);
    const QString wait = o.value(QStringLiteral("wait")).toString();
    s.wait = wait == QLatin1String("own") ? WaitPolicy::OnOwn : wait == QLatin1String("go") ? WaitPolicy::KeepGoing : WaitPolicy::OnBoth;
    for (const QJsonValue& v : o.value(QStringLiteral("players")).toArray()) {
        const QJsonObject po = v.toObject();
        PlayerSetup p;
        p.profileId = po.value(QStringLiteral("profile")).toInt();
        p.role = roleFromString(po.value(QStringLiteral("role")).toString());
        p.instrument = po.value(QStringLiteral("instrument")).toString(QStringLiteral("piano"));
        p.device = po.value(QStringLiteral("device")).toString();
        p.channel = po.value(QStringLiteral("channel")).toInt();
        p.color = po.value(QStringLiteral("color")).toString();
        p.helpLevel = po.value(QStringLiteral("help")).toInt(2);
        s.players.append(p);
    }
    return s;
}

DuoSetup DuoSetup::defaultFor(PlayMode mode, int profileA, int profileB)
{
    DuoSetup s;
    s.mode = mode;
    PlayerSetup a;
    a.profileId = profileA;
    a.role = PlayerRole::RightHand;
    a.color = QStringLiteral("#FF9F1C");
    s.players.append(a);
    if (mode != PlayMode::Solo) {
        PlayerSetup b;
        b.profileId = profileB;
        b.role = PlayerRole::LeftHand;
        b.color = QStringLiteral("#3D5AFE");
        s.players.append(b);
    } else {
        s.players[0].role = PlayerRole::BothHands;
    }
    const std::vector<int> ch = assignChannels(s.players);
    for (int i = 0; i < s.players.size(); ++i)
        s.players[i].channel = ch[i];
    return s;
}

int routeNote(const DuoSetup& setup, int midiNote, const QString& device)
{
    if (setup.players.isEmpty())
        return -1;
    if (setup.mode == PlayMode::Solo)
        return 0;
    if (setup.mode == PlayMode::TwoKeyboards) {
        for (int i = 0; i < setup.players.size(); ++i)
            if (!setup.players[i].device.isEmpty() && setup.players[i].device == device)
                return i;
        return -1;   // a keyboard that nobody has chosen
    }
    // one keyboard shared: the split point separates the left and the right player
    int left = -1, right = -1;
    for (int i = 0; i < setup.players.size(); ++i) {
        const PlayerRole r = setup.players[i].role;
        if (r == PlayerRole::LeftHand || r == PlayerRole::Accompaniment)
            left = i;
        else
            right = i;
    }
    if (left < 0) left = right;
    if (right < 0) right = left;
    return midiNote < setup.splitPoint ? left : right;
}

bool mayAdvance(WaitPolicy policy, const std::vector<bool>& ready, int player)
{
    switch (policy) {
    case WaitPolicy::KeepGoing:
        return true;
    case WaitPolicy::OnOwn:
        // every player's own lane waits for that player only
        return player >= 0 && player < int(ready.size()) ? ready[player] : true;
    case WaitPolicy::OnBoth:
        break;
    }
    for (bool r : ready)
        if (!r)
            return false;
    return true;
}

double togetherScore(const std::vector<double>& a, const std::vector<double>& b, double toleranceMs)
{
    const size_t n = std::min(a.size(), b.size());
    if (n == 0)
        return 0.0;
    int together = 0;
    for (size_t i = 0; i < n; ++i)
        if (a[i] >= 0 && b[i] >= 0 && std::fabs(a[i] - b[i]) <= toleranceMs)
            ++together;
    return 100.0 * together / n;
}

bool countsForLevelStars(PlayMode mode) { return mode == PlayMode::Solo; }

std::vector<int> assignChannels(const QList<PlayerSetup>& players)
{
    std::vector<int> out;
    int next = 0;
    for (const PlayerSetup& p : players) {
        bool percussion = false;
        for (const Instrument& i : instruments())
            if (p.instrument == QLatin1String(i.id))
                percussion = i.percussion;
        if (percussion) {
            out.push_back(9);
        } else {
            if (next == 9)
                ++next;   // channel 10 is for percussion
            out.push_back(next++);
        }
    }
    return out;
}

} // namespace pbcourse
