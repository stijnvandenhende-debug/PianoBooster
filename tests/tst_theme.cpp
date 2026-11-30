// Contrast check of the themes (docs/leerschema.md, task U4) and button sizes.
#include <QtTest>

#include "Theme.h"

using namespace pbcourse;

class TstTheme : public QObject
{
    Q_OBJECT
private slots:
    void contrast_formula_is_wcag()
    {
        QVERIFY(qAbs(contrastRatio(QColor("#000000"), QColor("#FFFFFF")) - 21.0) < 0.01);
        QVERIFY(qAbs(contrastRatio(QColor("#777777"), QColor("#FFFFFF")) - 4.48) < 0.05);
        QCOMPARE(contrastRatio(QColor("#123456"), QColor("#123456")), 1.0);
    }

    void every_theme_meets_its_contrast_requirement()
    {
        for (ThemeId id : {ThemeId::Light, ThemeId::Dark, ThemeId::HighContrast, ThemeId::HighContrastYellow}) {
            const Theme t = themeFor(id);
            QVERIFY2(t.problems().isEmpty(), qPrintable(t.name + ": " + t.problems().join("; ")));
        }
    }

    void high_contrast_reaches_aaa_for_text()
    {
        for (ThemeId id : {ThemeId::HighContrast, ThemeId::HighContrastYellow}) {
            const Theme t = themeFor(id);
            QVERIFY(contrastRatio(t.text, t.background) >= 7.0);
            QVERIFY(contrastRatio(t.primaryText, t.primary) >= 7.0);
        }
    }

    void document_colours_are_used()
    {
        const Theme light = themeFor(ThemeId::Light);
        QCOMPARE(light.background, QColor("#F6F1E9"));
        QCOMPARE(light.rightHand, QColor("#FF9F1C"));
        QCOMPARE(light.leftHand, QColor("#3D5AFE"));
        const Theme dark = themeFor(ThemeId::Dark);
        QCOMPARE(dark.background, QColor("#15161C"));
        QCOMPARE(dark.text, QColor("#F2F2F7"));
    }

    void system_follows_the_os_setting()
    {
        QCOMPARE(themeFor(ThemeId::System, true).name, themeFor(ThemeId::Dark).name);
        QCOMPARE(themeFor(ThemeId::System, false).name, themeFor(ThemeId::Light).name);
    }

    void failing_theme_is_reported()
    {
        Theme t = themeFor(ThemeId::Light);
        t.text = QColor("#DDDDDD");   // light grey on a light background
        QVERIFY(!t.problems().isEmpty());
    }

    void button_sizes_follow_the_document()
    {
        QCOMPARE(buttonMetrics(ButtonSize::Normal).minHeightPx, 44);
        QCOMPARE(buttonMetrics(ButtonSize::Large).minHeightPx, 56);
        QCOMPARE(buttonMetrics(ButtonSize::ExtraLarge).minHeightPx, 72);
        QCOMPARE(buttonMetrics(ButtonSize::Maximum).minHeightPx, 96);
        QCOMPARE(buttonMetrics(ButtonSize::Normal).fontPt, 14);
        QCOMPARE(buttonMetrics(ButtonSize::Maximum).fontPt, 28);
        QVERIFY(defaultButtonSize(QStringLiteral("kind")) == ButtonSize::ExtraLarge);
        QVERIFY(defaultButtonSize(QStringLiteral("volwassene")) == ButtonSize::Large);
        QVERIFY(defaultButtonSize(QStringLiteral("terugkeerder")) == ButtonSize::Normal);
    }

    void style_sheet_never_goes_below_the_chosen_size()
    {
        const QString css = themeFor(ThemeId::Light).styleSheet(ButtonSize::ExtraLarge);
        QVERIFY(css.contains(QStringLiteral("min-height: 72px")));
        QVERIFY(css.contains(QStringLiteral("QPushButton:focus")));
    }

    void settings_strings_round_trip()
    {
        for (ThemeId id : {ThemeId::System, ThemeId::Light, ThemeId::Dark, ThemeId::HighContrast, ThemeId::HighContrastYellow})
            QVERIFY(themeIdFromString(themeIdToString(id)) == id);
        for (ButtonSize s : {ButtonSize::Normal, ButtonSize::Large, ButtonSize::ExtraLarge, ButtonSize::Maximum})
            QVERIFY(buttonSizeFromString(buttonSizeToString(s)) == s);
    }

    void colour_is_not_the_only_signal()
    {
        QVERIFY(handPattern(true) != handPattern(false));
    }
};

QTEST_GUILESS_MAIN(TstTheme)
#include "tst_theme.moc"
