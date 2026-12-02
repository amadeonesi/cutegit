// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <string>

#include "git/gitservice.h"
#include "widgets/panel.h"

namespace cutefish::ui {
class BusyIndicator;
class Label;
}
namespace cutegit {
class ActionButton;
class DiffView;
class EmptyState;
}

namespace cutegit {

// The right half of the Changes and History pages: a file or commit heading
// over a unified diff, with loading and empty states of its own.
class DiffPanel : public Panel
{
public:
    DiffPanel();

    void showLoading(std::string title, std::string subtitle = {});
    void showMessage(std::string title, std::string subtitle, std::string message,
                     std::string glyph = "file");
    void showDiff(std::string title, std::string subtitle, const GitDiff& diff);
    void clearAction();

    using Action = std::function<void()>;
    void setAction(std::string text, std::string glyph, Action action, bool destructive = false);

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;

private:
    void setHeading(std::string title, std::string subtitle);
    void setStats(int additions, int deletions, bool visible);

    cutefish::ui::Label* m_title;
    cutefish::ui::Label* m_subtitle;
    cutefish::ui::Label* m_stats;
    cutefish::ui::Label* m_loadingText;
    cutefish::ui::BusyIndicator* m_busy;
    ActionButton* m_action;
    DiffView* m_diff;
    EmptyState* m_empty;
};

} // namespace cutegit
