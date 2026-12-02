// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "git/gitservice.h"
#include "ui/view.h"

namespace cutefish::ui {
class BusyIndicator;
class Label;
class RoundImageButton;
class SegmentedControl;
}
namespace cutegit {
class ActionButton;
class BranchPill;
class ChangesPage;
class DiffPanel;
class HistoryPage;
class RepoSelector;
}

namespace cutegit {

// The repository workspace: a glass command bar for the repository, branch
// and sync actions, then the Changes or History column beside the diff.
class RepositoryView : public cutefish::ui::View
{
public:
    using WorkingDiffLoader = std::function<void(const Change&, GitService::DiffCallback)>;
    using CommitDiffLoader = std::function<void(const Commit&, GitService::DiffCallback)>;

    RepositoryView();

    void setWorkingDiffLoader(WorkingDiffLoader loader);
    void setCommitDiffLoader(CommitDiffLoader loader);
    void setState(const RepositoryState& state);
    void setTab(int index);
    int tab() const { return m_tab; }

    ChangesPage* changesPage() const { return m_changes; }
    HistoryPage* historyPage() const { return m_history; }

    std::function<void(cutefish::ui::View*)> onRepositoryMenu;
    std::function<void(cutefish::ui::View*)> onBranchMenu;
    std::function<void()> onNewBranch;
    std::function<void()> onFetch;
    std::function<void()> onPull;
    std::function<void()> onPush;
    std::function<void()> onPreferences;
    std::function<void()> onGitHub;
    std::function<void()> onConnectRemote;
    std::function<void(const Change&)> onDiscard;

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;

private:
    void updateBar();
    void updateTabs();
    void showWorkingDiff(const Change& change);
    void showCommitDiff(const Commit& commit);
    void showEmptyDiff();
    std::string workingDiffSubtitle(const Change& change) const;
    std::string commitSubtitle(const Commit& commit) const;

    WorkingDiffLoader m_workingDiffLoader;
    CommitDiffLoader m_commitDiffLoader;
    RepositoryState m_state;
    Change m_workingChange;
    Commit m_commit;
    bool m_hasWorkingChange = false;
    bool m_hasCommit = false;
    int m_tab = 0;
    int m_lastChangeCount = -1;
    uint64_t m_diffRequest = 0;

    RepoSelector* m_repoSelector;
    cutefish::ui::Label* m_branchCaption;
    BranchPill* m_branchPill;
    cutefish::ui::RoundImageButton* m_newBranch;
    cutefish::ui::Label* m_syncCaption;
    cutefish::ui::Label* m_syncDetail;
    ActionButton* m_connectRemote;
    cutefish::ui::BusyIndicator* m_busy;
    cutefish::ui::RoundImageButton* m_fetchButton;
    cutefish::ui::RoundImageButton* m_pullButton;
    cutefish::ui::RoundImageButton* m_pushButton;
    cutefish::ui::RoundImageButton* m_preferencesButton;
    cutefish::ui::RoundImageButton* m_gitHubButton;
    cutefish::ui::SegmentedControl* m_tabs;
    ChangesPage* m_changes;
    HistoryPage* m_history;
    DiffPanel* m_diff;
    double m_actionsX = 0;
};

} // namespace cutegit
