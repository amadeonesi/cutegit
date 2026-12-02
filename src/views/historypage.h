// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "git/gitservice.h"
#include "ui/view.h"

namespace cutefish::ui {
class ColumnLayout;
class Label;
class ScrollView;
}
namespace cutegit {
class CommitRow;
class EmptyState;
class Panel;
}

namespace cutegit {

// The History column: the repository's commits, newest first. The diff for
// the chosen commit is shown by the workspace beside it.
class HistoryPage : public cutefish::ui::View
{
public:
    HistoryPage();

    void setState(const RepositoryState& state);

    std::function<void(const Commit&)> onSelectionChanged;
    std::function<void()> onSelectionCleared;

protected:
    void layout() override;

private:
    void rebuildCommits();
    void updateSelection();
    void selectCommit(const Commit& commit);
    void notifySelection();
    void showNoCommits();

    std::vector<Commit> m_commits;
    std::vector<CommitRow*> m_rows;
    std::string m_selectedHash;
    std::string m_lastNewest;
    bool m_loading = false;

    Panel* m_historyPanel;
    cutefish::ui::Label* m_historyTitle;
    cutefish::ui::Label* m_historyCount;
    cutefish::ui::View* m_separator;
    cutefish::ui::ScrollView* m_historyScroll;
    cutefish::ui::ColumnLayout* m_historyColumn;
    EmptyState* m_historyEmpty;
};

} // namespace cutegit
