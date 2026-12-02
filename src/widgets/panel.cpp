// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "widgets/panel.h"

#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;

namespace cutegit {

Panel::Panel()
{
    setLayoutHints({.fillWidth = true, .fillHeight = true});
    setClipsChildren(true);
    setChildClipRadius(metrics::panelRadius);
}

void Panel::setFill(std::optional<ColorRecipe> fill)
{
    m_fill = std::move(fill);
    requestPaint();
}

void Panel::paint(Painter& painter)
{
    const Theme& theme = Theme::current();
    const Color fill = m_fill ? m_fill->resolve() : theme.secondBackground;
    painter.drawRoundedRect(localRect(), {theme.bigRadius, 0, themeCorners()}, fill, 1 / painter.scale(),
                            color(CuteColor::CardBorder));
}

} // namespace cutegit
