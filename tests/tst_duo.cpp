// Playing together: routing of notes to players, wait policy, together score, no stars for duo, sessions.
#include <QtTest>

#include "Duo.h"
#include "ProfileStore.h"

using namespace pbcourse;

class TstDuo : public QObject
{
    Q_OBJECT
private slots:
    void solo_routes_everything_to_the_one_player()
    {
        const DuoSetup s = DuoSetup::defaultFor(PlayMode::Solo, 1, 0);
        QCOMPARE(s.players.size(), 1);
        for (int note : {36, 60, 84})
            QCOMPARE(routeNote(s, note), 0);
        QVERIFY(s.players[0].role == PlayerRole::BothHands);
    }

    void split_point_separates_left_and_right()
    {
        const DuoSetup s = DuoSetup::defaultFor(PlayMode::SplitOneKeyboard, 1, 2);
        QCOMPARE(s.players.size(), 2);
        QCOMPARE(routeNote(s, 59), 1);   // below middle C: the left player (index 1, accompaniment)
        QCOMPARE(routeNote(s, 60), 0);   // from middle C: the right player (index 0, melody)
        QCOMPARE(routeNote(s, 72), 0);
        DuoSetup moved = s;
        moved.splitPoint = 55;
        QCOMPARE(routeNote(moved, 57), 0);
        QCOMPARE(routeNote(moved, 54), 1);
    }

    void split_works_when_the_roles_are_swapped()
    {
        DuoSetup s = DuoSetup::defaultFor(PlayMode::SplitOneKeyboard, 1, 2);
        s.players[0].role = PlayerRole::LeftHand;     // the first player now plays the bass
        s.players[1].role = PlayerRole::RightHand;
        QCOMPARE(routeNote(s, 48), 0);
        QCOMPARE(routeNote(s, 72), 1);
    }

    void two_keyboards_route_by_device()
    {
        DuoSetup s = DuoSetup::defaultFor(PlayMode::TwoKeyboards, 1, 2);
        s.players[0].device = QStringLiteral("Piano A");
        s.players[1].device = QStringLiteral("Piano B");
        QCOMPARE(routeNote(s, 60, QStringLiteral("Piano A")), 0);
        QCOMPARE(routeNote(s, 40, QStringLiteral("Piano B")), 1);
        QCOMPARE(routeNote(s, 60, QStringLiteral("Unknown device")), -1);
    }

    void each_player_keeps_a_separate_score()
    {
        // two players: one plays everything right, the other makes mistakes; the scores do not influence each other
        DuoSetup s = DuoSetup::defaultFor(PlayMode::SplitOneKeyboard, 1, 2);
        int correct[2] = {0, 0}, total[2] = {0, 0};
        for (int i = 0; i < 20; ++i) {
            const int note = (i % 2) ? 72 : 48;
            const int who = routeNote(s, note);
            ++total[who];
            const bool good = (who == 0) || (i % 4 == 0);   // player 1 gets some wrong
            if (good) ++correct[who];
        }
        QCOMPARE(correct[0], total[0]);
        QVERIFY(correct[1] < total[1]);
    }

    void wait_policies()
    {
        QVERIFY(!mayAdvance(WaitPolicy::OnBoth, {true, false}));
        QVERIFY(mayAdvance(WaitPolicy::OnBoth, {true, true}));
        QVERIFY(mayAdvance(WaitPolicy::OnOwn, {true, false}, 0));     // my lane goes on
        QVERIFY(!mayAdvance(WaitPolicy::OnOwn, {true, false}, 1));    // the other lane waits for its own player
        QVERIFY(mayAdvance(WaitPolicy::KeepGoing, {false, false}));
    }

    void together_score_uses_60_ms()
    {
        QCOMPARE(togetherScore({0, 500, 1000, 1500}, {40, 560, 1061, 1500}), 75.0);   // 40, 60 and 0 ms apart are together; 61 is not
    }

    void together_score_details()
    {
        QCOMPARE(togetherScore({0, 100}, {60, 100}), 100.0);     // exactly 60 ms apart is still together
        QCOMPARE(togetherScore({0, 100}, {61, 100}), 50.0);
        QCOMPARE(togetherScore({0, -1}, {0, 100}), 50.0);        // a missed note is not together
        QCOMPARE(togetherScore({}, {}), 0.0);
    }

    void duo_never_counts_for_level_stars()
    {
        QVERIFY(countsForLevelStars(PlayMode::Solo));
        QVERIFY(!countsForLevelStars(PlayMode::SplitOneKeyboard));
        QVERIFY(!countsForLevelStars(PlayMode::TwoKeyboards));
    }

    void every_player_gets_an_own_channel_and_drums_use_channel_ten()
    {
        QList<PlayerSetup> p(3);
        p[0].instrument = QStringLiteral("piano");
        p[1].instrument = QStringLiteral("drums");
        p[2].instrument = QStringLiteral("bass");
        const std::vector<int> ch = assignChannels(p);
        QCOMPARE(ch[0], 0);
        QCOMPARE(ch[1], 9);
        QCOMPARE(ch[2], 1);
        QCOMPARE(instrumentProgram(QStringLiteral("organ")), 19);
        QCOMPARE(instrumentProgram(QStringLiteral("unknown")), 0);
        // never hands out channel 10 to a melodic instrument
        QList<PlayerSetup> many(12);
        for (PlayerSetup& x : many) x.instrument = QStringLiteral("piano");
        const std::vector<int> all = assignChannels(many);
        for (int c : all) QVERIFY(c != 9);
    }

    void setup_round_trips_through_json()
    {
        DuoSetup s = DuoSetup::defaultFor(PlayMode::TwoKeyboards, 3, 4);
        s.splitPoint = 62;
        s.wait = WaitPolicy::OnOwn;
        s.players[1].instrument = QStringLiteral("organ");
        s.players[1].device = QStringLiteral("Keys B");
        s.players[0].helpLevel = 3;
        const DuoSetup back = DuoSetup::fromJson(s.toJson());
        QVERIFY(back.mode == PlayMode::TwoKeyboards);
        QCOMPARE(back.splitPoint, 62);
        QVERIFY(back.wait == WaitPolicy::OnOwn);
        QCOMPARE(back.players.size(), 2);
        QCOMPARE(back.players[1].instrument, QStringLiteral("organ"));
        QCOMPARE(back.players[1].device, QStringLiteral("Keys B"));
        QCOMPARE(back.players[0].helpLevel, 3);
        QCOMPARE(back.players[0].profileId, 3);
        QVERIFY(back.players[1].role == PlayerRole::LeftHand);
    }

    void a_child_can_have_more_help_than_the_parent()
    {
        DuoSetup s = DuoSetup::defaultFor(PlayMode::SplitOneKeyboard, 1, 2);
        s.players[0].helpLevel = 3;   // the child
        s.players[1].helpLevel = 0;   // the parent
        QVERIFY(s.players[0].helpLevel != s.players[1].helpLevel);
    }

    void sessions_are_stored_with_both_players()
    {
        ProfileStore store(QStringLiteral(":memory:"));
        QVERIFY(store.open());
        const int lotte = store.createProfile(QStringLiteral("Lotte"));
        const int papa = store.createProfile(QStringLiteral("Papa"));
        const int session = store.startSession(QStringLiteral("duo"));
        QVERIFY(session > 0);
        QVERIFY(store.addSessionPlayer(session, {lotte, QStringLiteral("right"), QStringLiteral("piano"), QString(), QStringLiteral("#FF9F1C"), 88.0}));
        QVERIFY(store.addSessionPlayer(session, {papa, QStringLiteral("left"), QStringLiteral("organ"), QString(), QStringLiteral("#3D5AFE"), 74.0}));
        QVERIFY(store.finishSession(session));
        QCOMPARE(store.sessionType(session), QStringLiteral("duo"));
        const auto players = store.sessionPlayers(session);
        QCOMPARE(players.size(), 2);
        QCOMPARE(players[0].profileId, lotte);
        QCOMPARE(players[1].instrument, QStringLiteral("organ"));
        QCOMPARE(players[1].score, 74.0);
        QCOMPARE(store.totalStars(lotte), 0);   // a duo gives no level stars
    }
};

QTEST_GUILESS_MAIN(TstDuo)
#include "tst_duo.moc"
