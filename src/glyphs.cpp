// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "glyphs.h"

#include "ui/icon.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cutegit::glyphs {

using cutefish::ui::Icon;

struct Glyph
{
    std::string_view name;
    std::string_view svg;
};

static constexpr std::string_view kOpen =
        R"(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="black" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">)";
static constexpr std::string_view kClose = "</svg>";

static constexpr std::string_view branch =
        R"(<circle cx="7" cy="5" r="2.5"/><circle cx="7" cy="19" r="2.5"/><circle cx="17" cy="9" r="2.5"/><path d="M7 7.5v9"/><path d="M17 11.5v1a4.5 4.5 0 0 1-4.5 4.5H7"/>)";

static constexpr std::string_view commit =
        R"(<circle cx="12" cy="12" r="3.5"/><path d="M3 12h5.5M15.5 12H21"/>)";

static constexpr std::string_view plus =
        R"(<path d="M12 5v14M5 12h14"/>)";

static constexpr std::string_view minus =
        R"(<path d="M5 12h14"/>)";

static constexpr std::string_view download =
        R"(<path d="M12 3v12M7 10l5 5 5-5M4 20h16"/>)";

static constexpr std::string_view upload =
        R"(<path d="M12 21V9M7 14l5-5 5 5M4 4h16"/>)";

static constexpr std::string_view repository =
        R"(<path d="M4 7a2 2 0 0 1 2-2h4l2 2h6a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2z"/><path d="M8 12h8"/>)";

static constexpr std::string_view history =
        R"(<path d="M3 12a9 9 0 1 0 3-6.7L3 8"/><path d="M3 3v5h5"/><path d="M12 7v5l3 2"/>)";

static constexpr std::string_view changes =
        R"(<path d="M7 3h7l4 4v14H7z"/><path d="M14 3v5h5"/><path d="M10 13h4M12 11v4M10 18h4"/>)";

static constexpr std::string_view discard =
        R"(<path d="M4 7h16M9 7V4h6v3M6 7l1 13h10l1-13M10 11v5M14 11v5"/>)";

static constexpr std::string_view settings =
        R"(<path d="M4 7h16M4 17h16"/><circle cx="9" cy="7" r="2.5"/><circle cx="15" cy="17" r="2.5"/>)";

static constexpr std::string_view user =
        R"(<circle cx="12" cy="8" r="4"/><path d="M4 21a8 8 0 0 1 16 0"/>)";

static constexpr std::string_view external =
        R"(<path d="M14 4h6v6M20 4l-9 9"/><path d="M19 14v5a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1h5"/>)";

static constexpr std::string_view checkCircle =
        R"(<circle cx="12" cy="12" r="9"/><path d="M8 12l3 3 5-6"/>)";

static constexpr std::string_view warning =
        R"(<path d="M12 3L2.5 20h19z"/><path d="M12 9v5"/><path d="M12 17.5h.01"/>)";

static constexpr std::string_view clock =
        R"(<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>)";

static constexpr std::string_view link =
        R"(<path d="M10 13a5 5 0 0 0 7.5.5l2-2a5 5 0 0 0-7-7l-1.2 1.2"/><path d="M14 11a5 5 0 0 0-7.5-.5l-2 2a5 5 0 0 0 7 7l1.2-1.2"/>)";

static constexpr std::string_view file =
        R"(<path d="M6 3h8l4 4v14H6z"/><path d="M14 3v5h5"/>)";

static constexpr std::string_view github =
        R"(<path fill="black" stroke="none" d="M12 .297c-6.63 0-12 5.373-12 12 0 5.303 3.438 9.8 8.205 11.385.6.113.82-.258.82-.577 0-.285-.01-1.04-.015-2.04-3.338.724-4.042-1.61-4.042-1.61C4.422 18.07 3.633 17.7 3.633 17.7c-1.087-.744.084-.729.084-.729 1.205.084 1.838 1.236 1.838 1.236 1.07 1.835 2.809 1.305 3.495.998.108-.776.417-1.305.76-1.605-2.665-.3-5.466-1.332-5.466-5.93 0-1.31.465-2.38 1.235-3.22-.135-.303-.54-1.523.105-3.176 0 0 1.005-.322 3.3 1.23.96-.267 1.98-.399 3-.405 1.02.006 2.04.138 3 .405 2.28-1.552 3.285-1.23 3.285-1.23.645 1.653.24 2.873.12 3.176.765.84 1.23 1.91 1.23 3.22 0 4.61-2.805 5.625-5.475 5.92.42.36.81 1.096.81 2.22 0 1.606-.015 2.896-.015 3.286 0 .315.21.69.825.57C20.565 22.092 24 17.592 24 12.297c0-6.627-5.373-12-12-12"/>)";

static constexpr std::string_view globe =
        R"(<circle cx="12" cy="12" r="9"/><path d="M3 12h18"/><path d="M12 3c3 3 3 15 0 18"/><path d="M12 3c-3 3-3 15 0 18"/>)";

static constexpr std::string_view commitList =
        R"(<path d="M4 6h5M13 6h7"/><circle cx="11" cy="6" r="2"/><path d="M4 12h9M17 12h3"/><circle cx="15" cy="12" r="2"/><path d="M4 18h3M11 18h9"/><circle cx="9" cy="18" r="2"/>)";

static constexpr std::string_view kAllGlyphs[][2] = {
        {"git-branch", branch},       {"git-commit", commit},      {"plus", plus},
        {"minus", minus},
        {"download", download},       {"upload", upload},          {"repository", repository},
        {"history", history},         {"changes", changes},        {"discard", discard},
        {"settings", settings},       {"user", user},              {"external", external},
        {"check-circle", checkCircle}, {"warning", warning},       {"clock", clock},
        {"link", link},               {"file", file},              {"commit-list", commitList},
        {"globe", globe},             {"github", github},
};

void registerGlyphs()
{
    for (const auto& glyph : kAllGlyphs) {
        std::string svg;
        svg.reserve(kOpen.size() + glyph[1].size() + kClose.size());
        svg += kOpen;
        svg += glyph[1];
        svg += kClose;
        Icon::registerGlyph(std::string(glyph[0]), std::move(svg));
    }
}

} // namespace cutegit::glyphs
