// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/commitrow.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "ui/color_provider.h"
#include "ui/keys.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;

namespace cutegit {

CommitRow::CommitRow(Commit commit)
    : m_commit(std::move(commit))
{
    setLayoutHints({.fillWidth = true});
    setTracksHover(true);
    m_subject = addChild<Label>(m_commit.subject);
    m_subject->setFontSize(metrics::rowTitle);
    m_subject->setWeight(500);
    m_subject->setElide(Label::Elide::Middle);
    m_meta = addChild<Label>(m_commit.author + "  ·  " + m_commit.date);
    m_meta->setFontSize(metrics::footnote - 0.5);
    m_meta->setColor(ColorId::DisabledText);
    m_meta->setElide(Label::Elide::Middle);
    m_hash = addChild<Label>(m_commit.shortHash);
    m_hash->setFontSize(metrics::code);
    m_hash->setFontFamily(Theme::current().fixedFontFamily.empty() ? "monospace"
                                                                  : Theme::current().fixedFontFamily);
    m_hash->setColor(ColorId::DisabledText);
    m_hash->setTextAlignment(Label::TextAlignment::Right);
    setToolTip(m_commit.subject + "\n" + m_commit.hash);
}

void CommitRow::setSelected(bool selected)
{
    if (selected == m_selected)
        return;
    m_selected = selected;
    requestPaint();
}

void CommitRow::setLast(bool last)
{
    if (last == m_last)
        return;
    m_last = last;
    requestPaint();
}

SizeF CommitRow::sizeHint() const
{
    return {0, metrics::commitRowHeight};
}

void CommitRow::layout()
{
    const double width = geometry().width;
    const double hashWidth = 54;
    m_hash->setGeometry({width - metrics::panelPadding - hashWidth, 10, hashWidth, 16});
    const double subjectWidth = std::max(20.0, width - 2 * metrics::panelPadding - hashWidth - metrics::s);
    m_subject->setGeometry({metrics::panelPadding, 9, subjectWidth, 20});
    m_meta->setGeometry({metrics::panelPadding, 31, width - 2 * metrics::panelPadding, 17});
    m_subject->setColor(Theme::current().text);
}

void CommitRow::paint(Painter& painter)
{
    if (m_selected) {
        painter.fillRect(localRect(), color(CuteColor::FileRowSelected));
        painter.drawRoundedRect({0, 12, 3, geometry().height - 24}, {1.5}, color(ColorId::Highlight));
    } else if (isHovered()) {
        painter.fillRect(localRect(), color(CuteColor::RowHighlight));
    }
    if (!m_last)
        painter.drawHorizontalLine(metrics::panelPadding, geometry().height - 1,
                                   std::max(0.0, geometry().width - 2 * metrics::panelPadding),
                                   color(ColorId::Separator));
}

void CommitRow::hoverChanged()
{
    requestPaint();
}

void CommitRow::pointerPress(const PointerEvent& event)
{
    if (event.button != MouseButton::Left)
        return;
    m_pressed = true;
    requestPaint();
}

void CommitRow::pointerRelease(const PointerEvent& event)
{
    if (!m_pressed)
        return;
    m_pressed = false;
    requestPaint();
    if (!localRect().contains(event.position))
        return;
    setFocus(FocusReason::Mouse);
    if (onSelected)
        onSelected();
}

bool CommitRow::keyPress(const KeyEvent& event)
{
    if (event.key == key::Return || event.key == key::KeypadEnter || event.key == key::Space) {
        if (onSelected)
            onSelected();
        return true;
    }
    return false;
}

} // namespace cutegit
