// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "widgets/emptystate.h"

#include <algorithm>
#include <cmath>

#include "ui/color_provider.h"
#include "ui/icon.h"
#include "ui/label.h"
#include "ui/theme.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;

namespace cutegit {

EmptyState::EmptyState(std::string glyph, std::string title, std::string text)
{
    setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_icon = addChild<Icon>(std::move(glyph), metrics::emptyIcon);
    m_icon->setColor(ColorId::Highlight);
    m_title = addChild<Label>(std::move(title));
    m_title->setFontSize(14);
    m_title->setWeight(600);
    m_title->setTextAlignment(Label::TextAlignment::Center);
    m_title->setWrap(true);
    m_text = addChild<Label>(std::move(text));
    m_text->setFontSize(metrics::footnote);
    m_text->setColor(ColorId::DisabledText);
    m_text->setTextAlignment(Label::TextAlignment::Center);
    m_text->setWrap(true);
    m_text->setVisible(!m_text->text().empty());
}

void EmptyState::setMessage(std::string title, std::string text)
{
    m_title->setText(std::move(title));
    m_text->setText(std::move(text));
    m_text->setVisible(!m_text->text().empty());
    requestLayout();
}

void EmptyState::setGlyph(std::string glyph)
{
    m_icon->setIconName(std::move(glyph));
    m_icon->setVisible(!m_icon->iconName().empty());
    requestLayout();
}

void EmptyState::layout()
{
    const double width = geometry().width;
    const double height = geometry().height;
    const bool hasText = m_text->isVisible();
    const double maxTextWidth = std::min(300.0, std::max(0.0, width - 48));
    const double iconHeight = m_icon->isVisible() ? metrics::emptyIcon : 0;
    const double titleHeight = m_title->heightForWidth(maxTextWidth);
    const double textHeight = hasText ? m_text->heightForWidth(maxTextWidth) : 0;
    const double spacingAfterIcon = iconHeight > 0 ? metrics::m : 0;
    const double spacingAfterTitle = hasText ? metrics::s : 0;
    const double content = iconHeight + spacingAfterIcon + titleHeight + spacingAfterTitle + textHeight;
    double y = std::round((height - content) / 2);
    if (m_icon->isVisible()) {
        m_icon->setGeometry({std::round((width - metrics::emptyIcon) / 2), y, metrics::emptyIcon,
                             metrics::emptyIcon});
        y += iconHeight + spacingAfterIcon;
    }
    m_title->setGeometry({std::round((width - maxTextWidth) / 2), y, maxTextWidth, titleHeight});
    y += titleHeight + spacingAfterTitle;
    if (hasText)
        m_text->setGeometry({std::round((width - maxTextWidth) / 2), y, maxTextWidth, textHeight});
}

} // namespace cutegit
