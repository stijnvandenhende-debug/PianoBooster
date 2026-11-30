/*!
    @file           GuiHomeDialog.cpp

    @brief          See GuiHomeDialog.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see GuiHomeDialog.h).
*/

#include <QtWidgets>

#include "GuiHomeDialog.h"

void PicoWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    pbcourse::paintPico(p, rect(), m_expression, m_color);
}

GuiHomeDialog::GuiHomeDialog(const QString& name, bool childMode, pbcourse::PicoMode mode, const QColor& picoColor,
                             QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("PianoBooster"));

    // child mode: extra large buttons and text, one choice only
    const pbcourse::ButtonMetrics m = pbcourse::buttonMetrics(childMode ? pbcourse::ButtonSize::ExtraLarge
                                                                        : pbcourse::ButtonSize::Large);
    QLabel* hello = new QLabel(tr("Hi %1!").arg(name.toHtmlEscaped()), this);
    QLabel* ask = new QLabel(tr("Ready to play on?"), this);
    QFont big = hello->font();
    big.setPointSize(m.fontPt + 8);
    big.setBold(true);
    hello->setFont(big);
    QFont normal = ask->font();
    normal.setPointSize(m.fontPt);
    ask->setFont(normal);

    QPushButton* go = new QPushButton(tr("PLAY ON"), this);
    go->setMinimumHeight(m.minHeightPx + 16);
    go->setMinimumWidth(320);
    QFont goFont = go->font();
    goFont.setPointSize(m.fontPt + 2);
    goFont.setBold(true);
    go->setFont(goFont);
    go->setDefault(true);
    go->setAccessibleName(tr("Play on with the next exercise"));
    connect(go, &QPushButton::clicked, this, [this]() { m_choice = Choice::Continue; accept(); });

    QVBoxLayout* right = new QVBoxLayout;
    right->addStretch(1);
    right->addWidget(hello);
    right->addWidget(ask);
    right->addSpacing(m.spacingPx);
    right->addWidget(go);

    if (!childMode) {  // levels and songs only for older students
        QPushButton* levels = new QPushButton(tr("Levels"), this);
        QPushButton* songs = new QPushButton(tr("Songs"), this);
        for (QPushButton* b : {levels, songs}) {
            b->setMinimumHeight(m.minHeightPx);
            b->setFont(normal);
        }
        levels->setAccessibleName(tr("Show the levels"));
        songs->setAccessibleName(tr("Choose a song"));
        connect(levels, &QPushButton::clicked, this, [this]() { m_choice = Choice::Levels; accept(); });
        connect(songs, &QPushButton::clicked, this, [this]() { m_choice = Choice::Songs; accept(); });
        QHBoxLayout* row = new QHBoxLayout;
        row->addWidget(levels);
        row->addWidget(songs);
        right->addLayout(row);
    }
    right->addStretch(1);

    QHBoxLayout* layout = new QHBoxLayout(this);
    if (mode != pbcourse::PicoMode::Off) {
        PicoWidget* pico = new PicoWidget(this);
        pico->setBodyColor(picoColor);
        pico->setExpression(pbcourse::PicoExpression::Greet);
        pico->setMinimumSize(childMode ? QSize(240, 312) : (mode == pbcourse::PicoMode::Many ? QSize(180, 234) : QSize(120, 156)));
        pico->setAccessibleName(tr("Pico, your guide"));
        layout->addWidget(pico);
    }
    layout->addLayout(right, 1);
    go->setFocus();
}
