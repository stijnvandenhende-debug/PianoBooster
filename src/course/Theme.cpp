/*!
    @file           Theme.cpp

    @brief          See Theme.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see Theme.h).
*/

#include "Theme.h"

#include <cmath>

namespace pbcourse {

ButtonMetrics buttonMetrics(ButtonSize size)
{
    switch (size) {
    case ButtonSize::Normal: return {44, 14, 8};
    case ButtonSize::Large: return {56, 18, 12};
    case ButtonSize::ExtraLarge: return {72, 22, 16};
    case ButtonSize::Maximum: return {96, 28, 20};
    }
    return {44, 14, 8};
}

ButtonSize defaultButtonSize(const QString& profileType)
{
    if (profileType == QLatin1String("kind"))
        return ButtonSize::ExtraLarge;
    if (profileType == QLatin1String("terugkeerder"))
        return ButtonSize::Normal;
    return ButtonSize::Large;
}

double relativeLuminance(const QColor& c)
{
    auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

double contrastRatio(const QColor& a, const QColor& b)
{
    double la = relativeLuminance(a), lb = relativeLuminance(b);
    if (la < lb)
        std::swap(la, lb);
    return (la + 0.05) / (lb + 0.05);
}

QString handPattern(bool rightHand) { return rightHand ? QStringLiteral("stripes") : QStringLiteral("dots"); }

Theme themeFor(ThemeId id, bool systemIsDark)
{
    if (id == ThemeId::System)
        id = systemIsDark ? ThemeId::Dark : ThemeId::Light;
    Theme t;
    switch (id) {
    case ThemeId::Light:
    case ThemeId::System:
        t.name = QStringLiteral("Licht");
        t.background = QColor("#F6F1E9");
        t.panel = QColor("#FFFFFF");
        t.text = QColor("#2B2A33");
        t.primary = QColor("#3D5AFE");
        t.primaryText = QColor("#FFFFFF");
        t.rightHand = QColor("#FF9F1C");
        t.leftHand = QColor("#3D5AFE");
        t.good = QColor("#2EAD6B");
        t.attention = QColor("#FFB400");
        t.rightHandText = QColor("#2B2A33");
        t.leftHandText = QColor("#FFFFFF");
        t.goodText = QColor("#102A1C");   // dark text on the green fill
        t.attentionText = QColor("#2B2A33");
        t.focus = QColor("#1F3BD1");
        break;
    case ThemeId::Dark:
        t.name = QStringLiteral("Donker");
        t.dark = true;
        t.background = QColor("#15161C");
        t.panel = QColor("#1F2129");
        t.text = QColor("#F2F2F7");
        t.primary = QColor("#7C93FF");
        t.primaryText = QColor("#15161C");
        t.rightHand = QColor("#FFB84D");
        t.leftHand = QColor("#7C93FF");
        t.good = QColor("#4CD08B");
        t.attention = QColor("#FFC94D");
        t.rightHandText = QColor("#15161C");
        t.leftHandText = QColor("#15161C");
        t.goodText = QColor("#0B2417");
        t.attentionText = QColor("#15161C");
        t.focus = QColor("#B8C4FF");
        break;
    case ThemeId::HighContrast:
        t.name = QStringLiteral("Hoog contrast");
        t.background = QColor("#FFFFFF");
        t.panel = QColor("#FFFFFF");
        t.text = QColor("#000000");
        t.primary = QColor("#0000CC");
        t.primaryText = QColor("#FFFFFF");
        t.rightHand = QColor("#7A3C00");
        t.leftHand = QColor("#0000CC");
        t.good = QColor("#005A24");
        t.attention = QColor("#FFD000");
        t.rightHandText = QColor("#FFFFFF");
        t.leftHandText = QColor("#FFFFFF");
        t.goodText = QColor("#FFFFFF");
        t.attentionText = QColor("#000000");
        t.focus = QColor("#000000");
        t.minTextContrast = 7.0;
        break;
    case ThemeId::HighContrastYellow:
        t.name = QStringLiteral("Hoog contrast (geel op zwart)");
        t.dark = true;
        t.background = QColor("#000000");
        t.panel = QColor("#000000");
        t.text = QColor("#FFFF00");
        t.primary = QColor("#FFFF00");
        t.primaryText = QColor("#000000");
        t.rightHand = QColor("#FFD27F");
        t.leftHand = QColor("#3FA9FF");
        t.good = QColor("#00FF7F");
        t.attention = QColor("#FFFFFF");
        t.rightHandText = QColor("#000000");
        t.leftHandText = QColor("#000000");
        t.goodText = QColor("#000000");
        t.attentionText = QColor("#000000");
        t.focus = QColor("#FFFFFF");
        t.minTextContrast = 7.0;
        break;
    }
    return t;
}

QStringList Theme::problems() const
{
    QStringList out;
    auto need = [&](const char* what, const QColor& a, const QColor& b, double minimum) {
        const double r = contrastRatio(a, b);
        if (r < minimum)
            out << QStringLiteral("%1: %2 < %3").arg(QLatin1String(what)).arg(r, 0, 'f', 2).arg(minimum);
    };
    need("text on background", text, background, minTextContrast);
    need("text on panel", text, panel, minTextContrast);
    need("button text", primaryText, primary, minTextContrast);
    need("right hand label", rightHandText, rightHand, minTextContrast);
    need("left hand label", leftHandText, leftHand, minTextContrast);
    need("good label", goodText, good, minTextContrast);
    need("attention label", attentionText, attention, minTextContrast);
    // the keyboard-focus mark must stand out from the panel (non-text contrast: 3:1)
    need("focus mark", focus, panel, 3.0);
    // the two hand colours must differ clearly from each other and from the panel, besides the pattern
    need("right vs left hand", rightHand, leftHand, 1.3);
    return out;
}

QPalette Theme::palette() const
{
    QPalette p;
    p.setColor(QPalette::Window, background);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, panel);
    p.setColor(QPalette::AlternateBase, background);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, primary);
    p.setColor(QPalette::ButtonText, primaryText);
    p.setColor(QPalette::ToolTipBase, panel);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Highlight, primary);
    p.setColor(QPalette::HighlightedText, primaryText);
    p.setColor(QPalette::Link, primary);
    QColor disabled = text;
    disabled.setAlphaF(0.55);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    return p;
}

QString Theme::styleSheet(ButtonSize size) const
{
    const ButtonMetrics m = buttonMetrics(size);
    // never smaller than the chosen button size; clear focus mark for keyboard users; rounded corners (12-18 px)
    return QStringLiteral(
               "QPushButton { min-height: %1px; font-size: %2pt; border-radius: 12px; padding: 6px %3px; "
               "background: %4; color: %5; border: 2px solid transparent; }\n"
               "QPushButton:focus { border: 3px solid %6; }\n"
               "QPushButton:disabled { background: %7; color: %8; }\n"
               "QComboBox, QLineEdit, QSpinBox { min-height: %1px; font-size: %2pt; }\n"
               "QTreeWidget, QListWidget, QLabel, QCheckBox { font-size: %2pt; }\n"
               "QCheckBox { spacing: %3px; min-height: %1px; }\n")
        .arg(m.minHeightPx)
        .arg(m.fontPt)
        .arg(m.spacingPx)
        .arg(primary.name(), primaryText.name(), focus.name(), background.darker(110).name(),
             text.lighter(150).name());
}

ThemeId themeIdFromString(const QString& s)
{
    if (s == QLatin1String("light")) return ThemeId::Light;
    if (s == QLatin1String("dark")) return ThemeId::Dark;
    if (s == QLatin1String("highcontrast")) return ThemeId::HighContrast;
    if (s == QLatin1String("highcontrast-yellow")) return ThemeId::HighContrastYellow;
    return ThemeId::System;
}

QString themeIdToString(ThemeId id)
{
    switch (id) {
    case ThemeId::Light: return QStringLiteral("light");
    case ThemeId::Dark: return QStringLiteral("dark");
    case ThemeId::HighContrast: return QStringLiteral("highcontrast");
    case ThemeId::HighContrastYellow: return QStringLiteral("highcontrast-yellow");
    case ThemeId::System: break;
    }
    return QStringLiteral("system");
}

ButtonSize buttonSizeFromString(const QString& s)
{
    if (s == QLatin1String("large")) return ButtonSize::Large;
    if (s == QLatin1String("extralarge")) return ButtonSize::ExtraLarge;
    if (s == QLatin1String("maximum")) return ButtonSize::Maximum;
    return ButtonSize::Normal;
}

QString buttonSizeToString(ButtonSize s)
{
    switch (s) {
    case ButtonSize::Large: return QStringLiteral("large");
    case ButtonSize::ExtraLarge: return QStringLiteral("extralarge");
    case ButtonSize::Maximum: return QStringLiteral("maximum");
    case ButtonSize::Normal: break;
    }
    return QStringLiteral("normal");
}

} // namespace pbcourse
