// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

// Spacing tokens for CuteGit. Pages use the semantic names; retune the look
// here rather than at the use sites.
namespace cutegit::metrics {

inline constexpr double xxs = 2;
inline constexpr double xs = 4;
inline constexpr double s = 8;
inline constexpr double m = 12;
inline constexpr double l = 16;
inline constexpr double xl = 20;
inline constexpr double xxl = 24;
inline constexpr double huge = 32;

inline constexpr double headerHeight = 44;
inline constexpr double commandBarHeight = 68;
inline constexpr double workspaceWidth = 300;
inline constexpr double pageMargin = 20;
inline constexpr double panelGap = 14;
inline constexpr double panelPadding = 16;
inline constexpr double panelRadius = 12;

inline constexpr double changesColumnMinimum = 300;
inline constexpr double changesColumnMaximum = 372;
inline constexpr double changesColumnFraction = 0.35;
inline constexpr double commitPanelHeight = 238;
inline constexpr double diffHeaderHeight = 58;

inline constexpr double fileRowHeight = 52;
inline constexpr double branchRowHeight = 34;
inline constexpr double recentRowHeight = 54;
inline constexpr double commitRowHeight = 68;
inline constexpr double actionRowHeight = 76;
inline constexpr double emptyIcon = 34;

inline constexpr double buttonHeight = 32;
inline constexpr double smallButtonHeight = 26;
inline constexpr double buttonRadius = 9;
inline constexpr double inputHeight = 34;
inline constexpr double descriptionHeight = 58;

// Font sizes are logical pixels.
inline constexpr double heroTitle = 34;
inline constexpr double pageTitle = 15;
inline constexpr double rowTitle = 13;
inline constexpr double caption = 11;
inline constexpr double footnote = 11;
inline constexpr double diff = 12;
inline constexpr double code = 11;

} // namespace cutegit::metrics
