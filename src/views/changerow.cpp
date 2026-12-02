// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/changerow.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/i18n.h"
#include "base/strings.h"
#include "ui/color_provider.h"
#include "ui/icon.h"
#include "ui/keys.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

namespace {

constexpr double kCheckLeft = 14;
constexpr double kCheckSize = 18;
constexpr double kStatusLeft = 43;
constexpr double kTextLeft = 70;

std::string directoryOf(const std::string& path)
{
    const size_t slash = path.rfind('/');
    return slash == std::string::npos ? std::string() : path.substr(0, slash);
}

std::string nameOf(const std::string& path)
{
    const size_t slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

} // namespace

ChangeRow::ChangeRow(Change change)
    : m_change(std::move(change))
{
    setLayoutHints({.fillWidth = true});
    setTracksHover(true);
    m_check = addChild<Icon>("check", 12);
    m_check->setColor(ColorId::HighlightedText);
    m_status = addChild<Label>();
    m_status->setFontSize(10);
    m_status->setWeight(700);
    m_status->setTextAlignment(Label::TextAlignment::Center);
    m_status->setVerticallyCentered(true);
    m_name = addChild<Label>(nameOf(m_change.path));
    m_name->setFontSize(metrics::rowTitle);
    m_name->setWeight(500);
    m_name->setElide(Label::Elide::Middle);
    m_detail = addChild<Label>();
    m_detail->setFontSize(metrics::footnote - 0.5);
    m_detail->setColor(ColorId::DisabledText);
    m_detail->setElide(Label::Elide::Middle);
    setToolTip(m_change.path);
    updateSubtitle();
}

void ChangeRow::updateSubtitle()
{
    std::string detail;
    if (!m_change.oldPath.empty())
        detail = "from " + m_change.oldPath;
    else
        detail = directoryOf(m_change.path);
    if (detail.empty()) {
        if (m_change.untracked())
            detail = tr("New file");
        else if (m_change.staged() && m_change.unstaged())
            detail = tr("Partially staged");
        else if (m_change.staged())
            detail = tr("Staged");
    }
    m_detail->setText(std::move(detail));
    m_detail->setVisible(!m_detail->text().empty());
}

char ChangeRow::statusLetter() const
{
    switch (m_change.status()) {
    case '!':
        return '!';
    case 'A':
        return 'A';
    case 'D':
        return 'D';
    case 'R':
    case 'C':
        return 'R';
    case 'M':
    case 'T':
        return 'M';
    default:
        return '?';
    }
}

Color ChangeRow::statusColor() const
{
    switch (m_change.status()) {
    case 'A':
        return color(CuteColor::StatusAdded);
    case 'D':
    case '!':
        return color(CuteColor::StatusDeleted);
    case 'R':
    case 'C':
        return color(CuteColor::StatusRenamed);
    case 'M':
    case 'T':
        return color(CuteColor::StatusModified);
    default:
        return Theme::current().disabledText;
    }
}

void ChangeRow::setSelected(bool selected)
{
    if (selected == m_selected)
        return;
    m_selected = selected;
    requestPaint();
}

void ChangeRow::setLast(bool last)
{
    if (last == m_last)
        return;
    m_last = last;
    requestPaint();
}

void ChangeRow::setDetailsVisible(bool visible)
{
    if (visible == m_detailsVisible)
        return;
    m_detailsVisible = visible;
    requestLayout();
}

void ChangeRow::sizeToWidth(double width)
{
    setGeometry({0, geometry().y, width, metrics::fileRowHeight});
}

SizeF ChangeRow::sizeHint() const
{
    return {0, metrics::fileRowHeight};
}

void ChangeRow::layout()
{
    const Theme& theme = Theme::current();
    const double height = geometry().height;
    m_check->setGeometry({kCheckLeft + 3, std::round((height - 12) / 2), 12, 12});
    m_check->setVisible(m_change.fullyStaged());
    m_status->setText(std::string(1, statusLetter()));
    m_status->setColor(statusColor());
    m_status->setGeometry({kStatusLeft, std::round(height / 2 - 10), 20, 20});
    const double textWidth = std::max(0.0, geometry().width - kTextLeft - metrics::panelPadding);
    const bool twoLines = m_detailsVisible && m_detail->isVisible();
    if (twoLines) {
        m_name->setGeometry({kTextLeft, 8, textWidth, 19});
        m_detail->setGeometry({kTextLeft, 27, textWidth, 16});
    } else {
        m_name->setGeometry({kTextLeft, std::round((height - 20) / 2), textWidth, 20});
        m_detail->setGeometry({kTextLeft, 0, 0, 0});
    }
    m_name->setColor(theme.text);
}

void ChangeRow::paint(Painter& painter)
{
    const double height = geometry().height;
    if (m_selected)
        painter.fillRect(localRect(), color(CuteColor::FileRowSelected));
    else if (isHovered())
        painter.fillRect(localRect(), color(CuteColor::RowHighlight));

    const RectF check{kCheckLeft, std::round((height - kCheckSize) / 2), kCheckSize, kCheckSize};
    const double border = 1 / painter.scale();
    if (m_change.fullyStaged()) {
        painter.drawRoundedRect(check, {5, 0, themeCorners()}, color(ColorId::Highlight));
    } else if (m_change.staged() && m_change.unstaged()) {
        painter.drawRoundedRect(check, {5, 0, themeCorners()}, color(CuteColor::AccentSubtle), border,
                                color(ColorId::Highlight));
        painter.drawRoundedRect({check.x + 5, check.y + std::round(check.height / 2) - 1, 8, 2}, {1},
                                color(ColorId::Highlight));
    } else {
        painter.drawRoundedRect(check, {5, 0, themeCorners()}, Color{0, 0, 0, 0}, border,
                                color(ColorId::ToggleBorder));
    }
    m_check->setVisible(m_change.fullyStaged());

    const Color status = statusColor();
    painter.drawRoundedRect({kStatusLeft, std::round(height / 2 - 9), 20, 18}, {5, 0, themeCorners()},
                            status.withAlpha(0.13));
    if (!m_last)
        painter.drawHorizontalLine(0, height - 1, geometry().width, color(ColorId::Separator));
}

void ChangeRow::hoverChanged()
{
    requestPaint();
}

void ChangeRow::focusIn(FocusReason)
{
    requestPaint();
}

void ChangeRow::focusOut()
{
    requestPaint();
}

void ChangeRow::pointerPress(const PointerEvent& event)
{
    if (event.button != MouseButton::Left)
        return;
    m_pressed = true;
    requestPaint();
}

void ChangeRow::pointerRelease(const PointerEvent& event)
{
    if (!m_pressed)
        return;
    m_pressed = false;
    requestPaint();
    if (!localRect().contains(event.position))
        return;
    setFocus(FocusReason::Mouse);
    if (event.position.x < kStatusLeft) {
        if (onToggled)
            onToggled();
    } else if (onSelected) {
        onSelected();
    }
}

bool ChangeRow::keyPress(const KeyEvent& event)
{
    if (event.key == key::Return || event.key == key::KeypadEnter) {
        if (onSelected)
            onSelected();
        return true;
    }
    if (event.key == key::Space) {
        if (onToggled)
            onToggled();
        return true;
    }
    return false;
}

} // namespace cutegit
