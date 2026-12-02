// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "widgets/colors.h"

#include "ui/theme.h"

using namespace cutefish::ui;

namespace cutegit {

void addCuteColors(ColorMixer& mixer, const Theme& theme)
{
    const bool dark = theme.darkMode;

    mixer[CuteColor::SidebarBackground] =
            withAlpha(dark ? lighter(ColorId::Background, 1.5) : darker(ColorId::Background, 1.05), 0.72);
    mixer[CuteColor::SidebarItemCurrent] = withAlpha(ColorId::Text, dark ? 0.10 : 0.05);
    mixer[CuteColor::RowHighlight] = withAlpha(ColorId::Text, dark ? 0.055 : 0.04);
    mixer[CuteColor::FileRowSelected] = withAlpha(ColorId::Highlight, dark ? 0.18 : 0.12);
    mixer[CuteColor::CardBorder] = withAlpha(ColorId::Text, dark ? 0.08 : 0.06);
    mixer[CuteColor::DiffHeaderBackground] = withAlpha(ColorId::Text, dark ? 0.035 : 0.025);
    mixer[CuteColor::AccentSubtle] = withAlpha(ColorId::Highlight, dark ? 0.16 : 0.10);
    mixer[CuteColor::PrimaryButtonHover] = dark ? lighter(ColorId::Highlight, 1.10) : darker(ColorId::Highlight, 0.90);
    mixer[CuteColor::PrimaryButtonPressed] =
            dark ? lighter(ColorId::Highlight, 1.18) : darker(ColorId::Highlight, 0.82);
    mixer[CuteColor::GhostButtonHover] = withAlpha(ColorId::Text, dark ? 0.08 : 0.05);
    mixer[CuteColor::DestructiveSubtle] = withAlpha(ColorId::DestructiveAction, dark ? 0.14 : 0.08);
    mixer[CuteColor::BadgeBackground] = withAlpha(ColorId::Text, dark ? 0.10 : 0.06);
    mixer[CuteColor::GlassSurface] =
            withAlpha(dark ? lighter(ColorId::Background, 1.28) : ColorId::Background, dark ? 0.62 : 0.57);
    mixer[CuteColor::GlassHeader] =
            withAlpha(dark ? lighter(ColorId::Background, 1.38) : ColorId::Background, dark ? 0.50 : 0.43);
    mixer[CuteColor::GlassBorder] = withAlpha(ColorId::Text, dark ? 0.10 : 0.07);
    mixer[CuteColor::GlassPanel] = withAlpha(ColorId::SecondBackground, dark ? 0.84 : 0.86);

    const Color added = dark ? Color::rgb(0x56D364) : Color::rgb(0x1A7F37);
    const Color removed = dark ? Color::rgb(0xFF7B72) : Color::rgb(0xCF222E);
    const Color modified = dark ? Color::rgb(0xD29922) : Color::rgb(0x9A6700);
    const Color renamed = dark ? Color::rgb(0x79C0FF) : Color::rgb(0x0969DA);
    const Color hunk = dark ? Color::rgb(0x58A6FF) : Color::rgb(0x0550AE);

    mixer[CuteColor::DiffAddedText] = added;
    mixer[CuteColor::DiffRemovedText] = removed;
    mixer[CuteColor::DiffHunkText] = hunk;
    mixer[CuteColor::DiffAddedBackground] = added.withAlpha(dark ? 0.14 : 0.10);
    mixer[CuteColor::DiffRemovedBackground] = removed.withAlpha(dark ? 0.14 : 0.10);
    mixer[CuteColor::DiffHunkBackground] = hunk.withAlpha(dark ? 0.12 : 0.08);
    mixer[CuteColor::StatusAdded] = added;
    mixer[CuteColor::StatusModified] = modified;
    mixer[CuteColor::StatusDeleted] = removed;
    mixer[CuteColor::StatusRenamed] = renamed;
}

} // namespace cutegit
