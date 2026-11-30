// Lights per hand (docs/leerschema.md, chapter "Lichtgevende toetsen", tasks M2-M4).
#include <QtTest>

#include "KeyLightPlanner.h"

using namespace pbcourse;

class TstKeyLightPlanner : public QObject
{
    Q_OBJECT
private slots:
    void both_hands_light_everything()
    {
        KeyLightPlanner p;
        const LightChange c = p.show({{60, LightHand::Right}, {48, LightHand::Left}});
        QCOMPARE(int(c.on.size()), 2);
        QVERIFY(c.off.empty());
    }

    void only_selected_hand()
    {
        KeyLightPlanner p;
        p.setActiveHand(LightHand::Right);
        const LightChange c = p.show({{60, LightHand::Right}, {48, LightHand::Left}, {64, LightHand::Right}});
        QVERIFY((c.on == std::vector<int>{60, 64}));
        QVERIFY((p.lit() == std::vector<int>{60, 64}));  // the left-hand note never lights up
    }

    void left_hand()
    {
        KeyLightPlanner p;
        p.setActiveHand(LightHand::Left);
        const LightChange c = p.show({{60, LightHand::Right}, {48, LightHand::Left}});
        QVERIFY((c.on == std::vector<int>{48}));
    }

    void unchanged_lights_are_not_resent()
    {
        KeyLightPlanner p;
        p.show({{60, LightHand::Right}});
        const LightChange c = p.show({{60, LightHand::Right}});
        QVERIFY(c.empty());
    }

    void next_chord_switches_the_old_one_off()
    {
        KeyLightPlanner p;
        p.show({{60, LightHand::Right}, {64, LightHand::Right}});
        const LightChange c = p.show({{64, LightHand::Right}, {67, LightHand::Right}});
        QVERIFY((c.off == std::vector<int>{60}));
        QVERIFY((c.on == std::vector<int>{67}));
    }

    void duplicates_are_lit_once()
    {
        KeyLightPlanner p;
        const LightChange c = p.show({{60, LightHand::Right}, {60, LightHand::Left}});
        QCOMPARE(int(c.on.size()), 1);
    }

    void hand_change_leaves_no_light_on()
    {
        KeyLightPlanner p;
        p.setActiveHand(LightHand::Both);
        p.show({{60, LightHand::Right}, {48, LightHand::Left}});
        // the conductor clears first, then switches hand (see CConductor::setActiveHand)
        const LightChange off = p.clear();
        QCOMPARE(int(off.off.size()), 2);
        QVERIFY(!p.anyLit());
        p.setActiveHand(LightHand::Left);
        const LightChange c = p.show({{60, LightHand::Right}, {48, LightHand::Left}});
        QVERIFY((c.on == std::vector<int>{48}));
        QVERIFY(c.off.empty());
    }

    void clear_empties_the_list()
    {
        KeyLightPlanner p;
        p.show({{60, LightHand::Right}});
        QVERIFY(p.anyLit());
        const LightChange c = p.clear();
        QVERIFY((c.off == std::vector<int>{60}));
        QVERIFY(!p.anyLit());
        QVERIFY(p.clear().empty());  // stop, loop, end and exit may all call it
    }
};

QTEST_APPLESS_MAIN(TstKeyLightPlanner)
#include "tst_keylightplanner.moc"
