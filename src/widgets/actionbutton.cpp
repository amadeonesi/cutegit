// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "widgets/actionbutton.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "ui/color_provider.h"
#include "ui/icon.h"
#include "ui/keys.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;

namespace cutegit {

static double iconSizeFor(bool compact)
{
    return compact ? 14 : 16;
}

ActionButton::ActionButton(std::string text, std::string glyph, Variant variant)
    : m_variant(variant)
{
    m_label = addChild<Label>(std::move(text));
    m_label->setFontSize(metrics::footnote);
    m_label->setWeight(500);
    m_label->setVerticallyCentered(true);
    m_label->setElide(Label::Elide::Middle);
    m_label->setVisible(!m_label->text().empty());

    m_icon = addChild<Icon>(std::move(glyph), iconSizeFor(false));
    m_icon->setVisible(!m_icon->iconName().empty());
    setLayoutHints({.preferredHeight = metrics::buttonHeight});
}

ActionButton::~ActionButton() = default;

void ActionButton::setText(std::string text)
{
    m_label->setText(std::move(text));
    m_label->setVisible(!m_label->text().empty());
    requestLayout();
}

void ActionButton::setGlyph(std::string glyph)
{
    m_icon->setIconName(std::move(glyph));
    m_icon->setVisible(!m_icon->iconName().empty());
    requestLayout();
}

void ActionButton::setVariant(Variant variant)
{
    m_variant = variant;
    requestLayout();
    requestPaint();
}

void ActionButton::setCompact(bool compact)
{
    if (compact == m_compact)
        return;
    m_compact = compact;
    m_label->setFontSize(compact ? 11 : metrics::footnote);
    m_icon->setSize(iconSizeFor(compact));
    setLayoutHints({.preferredHeight = compact ? metrics::smallButtonHeight : metrics::buttonHeight});
    requestLayout();
}

SizeF ActionButton::sizeHint() const
{
    const double height = m_compact ? metrics::smallButtonHeight : metrics::buttonHeight;
    const double padding = m_compact ? metrics::s : metrics::m;
    double width = 2 * padding;
    if (m_icon->isVisible())
        width += iconSizeFor(m_compact);
    if (m_label->isVisible()) {
        if (m_icon->isVisible())
            width += m_compact ? 5 : 6;
        width += m_label->sizeHint().width;
    }
    return {width, height};
}

void ActionButton::updateColors()
{
    const Theme& theme = Theme::current();
    const bool enabled = isEnabled();
    std::optional<Color> iconColor;
    std::optional<Color> labelColor;
    switch (m_variant) {
    case Variant::Primary:
        iconColor = enabled ? theme.highlightedText : theme.disabledText;
        labelColor = iconColor;
        break;
    case Variant::Ghost:
        iconColor = enabled ? theme.highlight : theme.disabledText;
        labelColor = iconColor;
        break;
    case Variant::Destructive:
        iconColor = enabled ? color(ColorId::DestructiveAction) : theme.disabledText;
        labelColor = iconColor;
        break;
    case Variant::Secondary:
        iconColor = enabled ? theme.text : theme.disabledText;
        labelColor = iconColor;
        break;
    }
    m_icon->setColor(iconColor);
    m_label->setColor(labelColor);
}

void ActionButton::layout()
{
    const double padding = m_compact ? metrics::s : metrics::m;
    const double iconSize = iconSizeFor(m_compact);
    const double gap = m_compact ? 5 : 6;
    const double labelWidth = m_label->isVisible() ? m_label->sizeHint().width : 0;
    const double content = (m_icon->isVisible() ? iconSize : 0) + (m_label->isVisible() ? gap + labelWidth : 0);
    double x = std::round((geometry().width - content) / 2);
    const double centerY = geometry().height / 2;
    if (m_icon->isVisible()) {
        m_icon->setGeometry({x, std::round(centerY - iconSize / 2), iconSize, iconSize});
        x += iconSize + gap;
    }
    if (m_label->isVisible()) {
        m_label->setGeometry({x, 0, std::max(0.0, geometry().width - x - padding), geometry().height});
    }
    updateColors();
}

void ActionButton::paint(Painter& painter)
{
    const Theme& theme = Theme::current();
    const bool enabled = isEnabled();
    Color fill{0, 0, 0, 0};
    if (m_variant == Variant::Secondary) {
        fill = enabled ? color(m_pressed ? ColorId::ButtonBackgroundPressed
                                         : m_hovered ? ColorId::ButtonBackgroundHovered
                                                     : ColorId::ButtonBackground)
                      : color(ColorId::ButtonBackground);
    } else if (m_variant == Variant::Primary) {
        if (!enabled)
            fill = withAlpha(ColorId::Highlight, 0.45).resolve();
        else if (m_pressed)
            fill = color(CuteColor::PrimaryButtonPressed);
        else if (m_hovered)
            fill = color(CuteColor::PrimaryButtonHover);
        else
            fill = color(ColorId::Highlight);
    } else if (m_pressed || m_hovered) {
        if (m_variant == Variant::Destructive)
            fill = color(CuteColor::DestructiveSubtle);
        else
            fill = color(CuteColor::GhostButtonHover);
    }

    const double radius = m_compact ? theme.smallRadius - 1 : theme.mediumRadius;
    const double border = hasVisibleFocus() ? 1.5 / painter.scale() : 0;
    painter.drawRoundedRect(localRect(), {radius, 0, themeCorners()}, fill, border,
                            hasVisibleFocus() ? color(ColorId::ButtonFocusRing) : Color{0, 0, 0, 0});
}

void ActionButton::enabledChanged()
{
    requestLayout();
    requestPaint();
}

void ActionButton::focusIn(FocusReason)
{
    requestPaint();
}

void ActionButton::focusOut()
{
    requestPaint();
}

void ActionButton::pointerEnter()
{
    m_hovered = true;
    requestPaint();
}

void ActionButton::pointerLeave()
{
    m_hovered = false;
    m_pressed = false;
    requestPaint();
}

void ActionButton::pointerPress(const PointerEvent& event)
{
    if (event.button != MouseButton::Left)
        return;
    m_pressed = true;
    requestPaint();
}

void ActionButton::pointerRelease(const PointerEvent& event)
{
    if (!m_pressed)
        return;
    m_pressed = false;
    requestPaint();
    if (localRect().contains(event.position)) {
        setFocus(FocusReason::Mouse);
        if (onClicked)
            onClicked();
    }
}

bool ActionButton::keyPress(const KeyEvent& event)
{
    if (event.modifiers != NoModifier)
        return false;
    if (event.key == key::Space) {
        m_pressed = true;
        requestPaint();
        return true;
    }
    if (event.key == key::Return || event.key == key::KeypadEnter) {
        if (onClicked)
            onClicked();
        return true;
    }
    return false;
}

bool ActionButton::keyRelease(const KeyEvent& event)
{
    if (event.key != key::Space || !m_pressed)
        return false;
    m_pressed = false;
    requestPaint();
    if (onClicked)
        onClicked();
    return true;
}

} // namespace cutegit
