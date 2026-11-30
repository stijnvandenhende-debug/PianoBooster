/*!
    @file           GuiFallingBars.cpp

    @brief          See GuiFallingBars.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see GuiFallingBars.h).
*/

#include <QtWidgets>

#include "GuiFallingBars.h"

using namespace pbcourse;

GuiFallingBars::GuiFallingBars(QWidget* parent) : QWidget(parent)
{
    setAccessibleName(tr("Falling bars: the notes you have to play"));
    setAccessibleDescription(tr("Bars fall onto the keyboard. The right hand is orange with stripes, the left hand is "
                                "blue with dots. The finger number is shown in each bar."));
    m_timer = new QTimer(this);
    m_timer->setInterval(33);   // about 30 frames per second
    connect(m_timer, &QTimer::timeout, this, &GuiFallingBars::onTick);
    m_timer->start();
}

void GuiFallingBars::onTick()
{
    if (!isVisible())
        return;
    if (m_file) {
        const QString file = m_file();
        if (file != m_loadedFile) {
            m_loadedFile = file;
            m_model.load(file);   // a file without notes or an unreadable one just shows an empty view
        }
    }
    const double pos = m_position ? m_position() : 0.0;
    if (pos != m_lastPosition || !m_model.isLoaded()) {
        m_lastPosition = pos;
        update();
    }
}

void GuiFallingBars::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paintAt(p, rect(), m_lastPosition);
}

void GuiFallingBars::drawBar(QPainter& p, const Bar& b, const QRectF& fall, const QList<KeyBox>& keys, double position,
                             double keyboardTop)
{
    Q_UNUSED(keyboardTop);
    double top = 0, bottom = 0;
    if (!FallingBarsModel::barSpan(b, position, m_lookAhead, &top, &bottom))
        return;
    const KeyBox* key = nullptr;
    for (const KeyBox& k : keys)
        if (k.pitch == b.pitch) {
            key = &k;
            break;
        }
    if (!key)
        return;
    const double x = fall.left() + key->x * fall.width();
    const double w = key->width * fall.width();
    QRectF r(x + 1, fall.top() + top * fall.height(), w - 2, (bottom - top) * fall.height());
    const QColor fill = b.rightHand ? m_theme.rightHand : m_theme.leftHand;
    const QColor labelColour = b.rightHand ? m_theme.rightHandText : m_theme.leftHandText;
    p.setPen(QPen(m_theme.text, 1.5));
    p.setBrush(fill);
    p.drawRoundedRect(r, 5, 5);
    // a pattern besides the colour: right hand stripes, left hand dots
    p.setPen(Qt::NoPen);
    QColor pattern = labelColour;
    pattern.setAlpha(70);
    p.setBrush(QBrush(pattern, b.rightHand ? Qt::BDiagPattern : Qt::Dense6Pattern));
    p.drawRoundedRect(r, 5, 5);
    // finger number and note name when the bar is big enough
    QFont f = font();
    p.setPen(labelColour);
    if (r.width() > 18 && r.height() > 18) {
        QString label;
        if (m_fingers && b.finger > 0)
            label = QString::number(b.finger);
        f.setBold(true);
        f.setPointSizeF(std::max(8.0, std::min(r.width() * 0.45, 20.0)));
        p.setFont(f);
        QRectF text = r.adjusted(0, 0, 0, -2);
        p.drawText(text, Qt::AlignHCenter | Qt::AlignBottom, label);
        const QString name = FallingBarsModel::noteName(b.pitch, m_names);
        if (!name.isEmpty() && r.height() > 44) {
            f.setBold(false);
            f.setPointSizeF(std::max(7.0, std::min(r.width() * 0.3, 14.0)));
            p.setFont(f);
            p.drawText(r.adjusted(0, 2, 0, 0), Qt::AlignHCenter | Qt::AlignTop, name);
        }
    }
}

void GuiFallingBars::paintAt(QPainter& p, const QRectF& area, double position)
{
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(area, m_theme.background);
    if (!m_model.isLoaded()) {
        p.setPen(m_theme.text);
        p.drawText(area, Qt::AlignCenter, tr("Open a song to see the falling bars"));
        return;
    }
    const double keyboardHeight = std::max(48.0, area.height() * 0.22);
    const QRectF fall(area.left(), area.top(), area.width(), area.height() - keyboardHeight);
    const QRectF kb(area.left(), fall.bottom(), area.width(), keyboardHeight);
    const QList<KeyBox> keys = FallingBarsModel::keyboard(m_model.lowestPitch(), m_model.highestPitch());

    // beat and bar lines (soft), the "now" line at the keyboard
    p.setPen(QPen(m_theme.text.lighter(m_theme.dark ? 100 : 180), 1, Qt::DotLine));
    const double firstBeat = std::floor(position);
    for (double beat = firstBeat; beat <= position + m_lookAhead; beat += 1.0) {
        const double y = fall.top() + (1.0 - (beat - position) / m_lookAhead) * fall.height();
        if (y < fall.top() || y > fall.bottom())
            continue;
        const bool barLine = std::fmod(beat, m_model.quartersPerBar()) < 1e-6;
        p.setPen(QPen(m_theme.text, barLine ? 1.5 : 0.5, barLine ? Qt::SolidLine : Qt::DotLine));
        p.drawLine(QPointF(fall.left(), y), QPointF(fall.right(), y));
    }
    // vertical lines on the C keys help to find the octave
    p.setPen(QPen(m_theme.text, 0.5, Qt::DotLine));
    for (const KeyBox& k : keys)
        if (!k.black && k.pitch % 12 == 0)
            p.drawLine(QPointF(fall.left() + k.x * fall.width(), fall.top()), QPointF(fall.left() + k.x * fall.width(), fall.bottom()));

    for (const Bar& b : m_model.visible(position, m_lookAhead))
        drawBar(p, b, fall, keys, position, kb.top());

    // the keyboard: white keys, then black keys; sounding keys take the colour of their hand
    const QList<Bar> now = m_model.sounding(position);
    auto soundingColour = [&](int pitch, bool* hit) {
        for (const Bar& b : now)
            if (b.pitch == pitch) {
                *hit = true;
                return b.rightHand ? m_theme.rightHand : m_theme.leftHand;
            }
        *hit = false;
        return QColor();
    };
    for (int pass = 0; pass < 2; ++pass)
        for (const KeyBox& k : keys) {
            if (k.black != (pass == 1))
                continue;
            bool hit = false;
            const QColor c = soundingColour(k.pitch, &hit);
            const QRectF r(kb.left() + k.x * kb.width(), kb.top(), k.width * kb.width(), kb.height() * (k.black ? 0.62 : 1.0));
            p.setPen(QPen(m_theme.text, 1));
            p.setBrush(hit ? c : (k.black ? QColor("#2B2A33") : QColor("#FFFFFF")));
            p.drawRoundedRect(r, 3, 3);
        }
    p.setPen(QPen(m_theme.focus, 2));
    p.drawLine(QPointF(fall.left(), fall.bottom()), QPointF(fall.right(), fall.bottom()));   // the "now" line
}
