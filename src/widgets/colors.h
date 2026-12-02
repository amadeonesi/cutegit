// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>

#include "ui/color_provider.h"

namespace cutegit {

// CuteGit's own colours, after the toolkit's. colors.cpp gives their recipes
// for the light and the dark theme.
enum class CuteColor : uint16_t {
    SidebarBackground = uint16_t(cutefish::ui::ColorId::ApplicationFirst),
    SidebarItemCurrent,
    RowHighlight,
    FileRowSelected,
    CardBorder,
    DiffHeaderBackground,
    DiffAddedBackground,
    DiffRemovedBackground,
    DiffHunkBackground,
    DiffAddedText,
    DiffRemovedText,
    DiffHunkText,
    StatusAdded,
    StatusModified,
    StatusDeleted,
    StatusRenamed,
    AccentSubtle,
    PrimaryButtonHover,
    PrimaryButtonPressed,
    GhostButtonHover,
    DestructiveSubtle,
    BadgeBackground,
    GlassSurface,
    GlassHeader,
    GlassBorder,
    GlassPanel,
};

void addCuteColors(cutefish::ui::ColorMixer& mixer, const cutefish::ui::Theme& theme);

// Added before main by every program that names one of the colours.
[[maybe_unused]] inline const bool cuteColorsAdded =
        (cutefish::ui::ColorProvider::addMixer(addCuteColors), true);

} // namespace cutegit
