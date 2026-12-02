// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "git/gitservice.h"
#include "ui/view.h"

namespace cutefish::ui {
class ColumnLayout;
class Label;
class ScrollView;
class TextArea;
class TextField;
}
namespace cutegit {
class ActionButton;
class ChangeRow;
class EmptyState;
class Panel;
}

namespace cutegit {

// The Changes column: staged and unstaged paths over the commit form. The
// page itself is the left pane; the diff lives in the repository workspace.
class ChangesPage : public cutefish::ui::View
{
public:
    ChangesPage();

    void setState(const RepositoryState& state);
    void clearComposer();
    void submitCommit();

    std::function<void(const Change&)> onSelectionChanged;
    std::function<void()> onSelectionCleared;
    std::function<void(const Change&)> onToggleStaged;
    std::function<void()> onStageAll;
    std::function<void()> onUnstageAll;
    std::function<void(std::string summary, std::string description)> onCommit;

protected:
    void layout() override;

private:
    void rebuildFiles();
    void updateComposer();
    void updateFilesHeader();
    void updateRowSelection();
    void selectPath(const Change& change);
    void notifySelection();
    void showNoFiles();

    std::vector<Change> m_changes;
    std::string m_selectedPath;
    std::string m_branch;
    std::string m_authorName;
    std::string m_authorEmail;
    size_t m_stagedCount = 0;
    bool m_loading = false;
    bool m_busy = false;
    std::vector<ChangeRow*> m_rows;

    Panel* m_filesPanel;
    cutefish::ui::Label* m_filesTitle;
    cutefish::ui::Label* m_filesCount;
    ActionButton* m_stageButton;
    cutefish::ui::ScrollView* m_filesScroll;
    cutefish::ui::ColumnLayout* m_filesColumn;
    EmptyState* m_filesEmpty;
    cutefish::ui::View* m_filesSeparator;

    Panel* m_commitPanel;
    cutefish::ui::Label* m_summaryLabel;
    cutefish::ui::TextField* m_summary;
    cutefish::ui::Label* m_descriptionLabel;
    cutefish::ui::TextArea* m_description;
    ActionButton* m_commitButton;
    cutefish::ui::Label* m_hint;
};

} // namespace cutegit
