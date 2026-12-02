// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/repositoryview.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "base/i18n.h"
#include "ui/color_mixer.h"
#include "ui/color_provider.h"
#include "ui/icon.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/progress_bar.h"
#include "ui/round_image_button.h"
#include "ui/segmented_control.h"
#include "ui/theme.h"
#include "views/changespage.h"
#include "views/diffpanel.h"
#include "views/historypage.h"
#include "widgets/actionbutton.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

class RepoSelector : public View
{
public:
    RepoSelector()
    {
        setTracksHover(true);
        m_caption = addChild<Label>(tr("Current Repository"));
        m_caption->setFontSize(10);
        m_caption->setWeight(600);
        m_caption->setLetterSpacing(0.4);
        m_caption->setColor(ColorId::DisabledText);
        m_icon = addChild<Icon>("repository", 15);
        m_icon->setColor(ColorId::Highlight);
        m_name = addChild<Label>(tr("No repository"));
        m_name->setFontSize(13);
        m_name->setWeight(600);
        m_name->setElide(Label::Elide::Middle);
        m_name->setVerticallyCentered(true);
        m_chevron = addChild<Icon>("chevron-down", 13);
        m_chevron->setColor(ColorId::DisabledText);
    }

    void setRepository(std::string name, std::string path)
    {
        m_name->setText(name.empty() ? tr("No repository") : std::move(name));
        m_name->setToolTip(path);
        setToolTip(path);
        requestLayout();
    }

    std::function<void(View*)> onClicked;
    bool acceptsPointer() const override { return true; }
    CursorShape cursorShape() const override { return CursorShape::Pointer; }

protected:
    void layout() override
    {
        const double width = geometry().width;
        m_caption->setGeometry({16, 12, std::max(0.0, width - 32), 14});
        m_icon->setGeometry({21, 33, 15, 15});
        m_name->setGeometry({48, 27, std::max(0.0, width - 48 - 38), 32});
        m_chevron->setGeometry({width - 28, 36, 13, 13});
    }

    void paint(Painter& painter) override
    {
        const Theme& theme = Theme::current();
        if (isHovered() || m_pressed)
            painter.drawRoundedRect({8, 26, std::max(0.0, geometry().width - 16), 34},
                                    {theme.mediumRadius, 0, themeCorners()},
                                    color(m_pressed ? CuteColor::GlassHeader : CuteColor::RowHighlight));
        painter.drawRoundedRect({16, 28, 26, 26}, {theme.smallRadius, 0, themeCorners()},
                                color(CuteColor::AccentSubtle), 1 / painter.scale(),
                                color(CuteColor::GlassBorder));
    }

    void hoverChanged() override { requestPaint(); }

    void pointerPress(const PointerEvent& event) override
    {
        if (event.button == MouseButton::Left)
            m_pressed = true;
        requestPaint();
    }

    void pointerRelease(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        m_pressed = false;
        requestPaint();
        if (localRect().contains(event.position) && onClicked)
            onClicked(this);
    }

private:
    Label* m_caption;
    Icon* m_icon;
    Label* m_name;
    Icon* m_chevron;
    bool m_pressed = false;
};

class BranchPill : public View
{
public:
    BranchPill()
    {
        setTracksHover(true);
        m_icon = addChild<Icon>("git-branch", 15);
        m_icon->setColor(ColorId::DisabledText);
        m_name = addChild<Label>();
        m_name->setFontSize(12);
        m_name->setWeight(500);
        m_name->setElide(Label::Elide::Middle);
        m_name->setVerticallyCentered(true);
        m_chevron = addChild<Icon>("chevron-down", 12);
        m_chevron->setColor(ColorId::DisabledText);
    }

    void setBranch(std::string branch)
    {
        m_name->setText(branch.empty() ? tr("Detached HEAD") : branch);
        m_name->setToolTip(m_name->text());
        setToolTip(m_name->text());
        requestLayout();
    }

    std::function<void(View*)> onClicked;
    bool acceptsPointer() const override { return true; }
    CursorShape cursorShape() const override { return CursorShape::Pointer; }
    SizeF sizeHint() const override
    {
        return {std::max(100.0, m_name->sizeHint().width + 58), 30};
    }

protected:
    void layout() override
    {
        const double height = geometry().height;
        m_icon->setGeometry({11, std::round((height - 15) / 2), 15, 15});
        m_chevron->setGeometry({geometry().width - 21, std::round((height - 12) / 2), 12, 12});
        m_name->setGeometry({34, 0, std::max(0.0, geometry().width - 58), height});
    }

    void paint(Painter& painter) override
    {
        Color fill = color(CuteColor::GlassPanel);
        if (isHovered() || m_pressed)
            fill = color(m_pressed ? CuteColor::GlassHeader : CuteColor::GlassSurface);
        painter.drawRoundedRect(localRect(), {9, 0, themeCorners()}, fill, 1 / painter.scale(),
                                color(CuteColor::GlassBorder));
    }

    void hoverChanged() override { requestPaint(); }

    void pointerPress(const PointerEvent& event) override
    {
        if (event.button == MouseButton::Left)
            m_pressed = true;
        requestPaint();
    }

    void pointerRelease(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        m_pressed = false;
        requestPaint();
        if (localRect().contains(event.position) && onClicked)
            onClicked(this);
    }

private:
    Icon* m_icon;
    Label* m_name;
    Icon* m_chevron;
    bool m_pressed = false;
};

RepositoryView::RepositoryView()
{
    setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_repoSelector = addChild<RepoSelector>();
    m_repoSelector->onClicked = [this](View* anchor) {
        if (onRepositoryMenu)
            onRepositoryMenu(anchor);
    };

    m_branchCaption = addChild<Label>(tr("Current Branch"));
    m_branchCaption->setFontSize(10);
    m_branchCaption->setWeight(600);
    m_branchCaption->setLetterSpacing(0.4);
    m_branchCaption->setColor(ColorId::DisabledText);
    m_branchPill = addChild<BranchPill>();
    m_branchPill->onClicked = [this](View* anchor) {
        if (onBranchMenu)
            onBranchMenu(anchor);
    };
    m_newBranch = addChild<RoundImageButton>("plus", 28);
    m_newBranch->setIconSize(14);
    m_newBranch->setToolTip(tr("New branch"));
    m_newBranch->onClicked = [this] { if (onNewBranch) onNewBranch(); };

    m_syncCaption = addChild<Label>(tr("Sync"));
    m_syncCaption->setFontSize(10);
    m_syncCaption->setWeight(600);
    m_syncCaption->setLetterSpacing(0.4);
    m_syncCaption->setColor(ColorId::DisabledText);
    m_syncDetail = addChild<Label>();
    m_syncDetail->setFontSize(11.5);
    m_syncDetail->setColor(ColorId::DisabledText);
    m_syncDetail->setElide(Label::Elide::Middle);
    m_syncDetail->setVerticallyCentered(true);
    m_connectRemote = addChild<ActionButton>(tr("Connect Remote..."), "link",
                                             ActionButton::Variant::Ghost);
    m_connectRemote->setCompact(true);
    m_connectRemote->onClicked = [this] { if (onConnectRemote) onConnectRemote(); };
    m_busy = addChild<BusyIndicator>();
    m_busy->setRunning(false);
    m_busy->setVisible(false);

    m_fetchButton = addChild<RoundImageButton>("refresh", 30);
    m_fetchButton->setIconSize(16);
    m_fetchButton->setToolTip(tr("Fetch from all remotes"));
    m_fetchButton->onClicked = [this] { if (onFetch) onFetch(); };
    m_pullButton = addChild<RoundImageButton>("download", 30);
    m_pullButton->setIconSize(16);
    m_pullButton->setToolTip(tr("Pull the current branch"));
    m_pullButton->onClicked = [this] { if (onPull) onPull(); };
    m_pushButton = addChild<RoundImageButton>("upload", 30);
    m_pushButton->setIconSize(16);
    m_pushButton->setToolTip(tr("Push the current branch"));
    m_pushButton->onClicked = [this] { if (onPush) onPush(); };
    m_gitHubButton = addChild<RoundImageButton>("github", 30);
    m_gitHubButton->setIconSize(16);
    m_gitHubButton->setToolTip(tr("GitHub.com"));
    m_gitHubButton->onClicked = [this] { if (onGitHub) onGitHub(); };
    m_preferencesButton = addChild<RoundImageButton>("settings", 30);
    m_preferencesButton->setIconSize(16);
    m_preferencesButton->setToolTip(tr("Preferences"));
    m_preferencesButton->onClicked = [this] { if (onPreferences) onPreferences(); };

    m_tabs = addChild<SegmentedControl>(std::vector<std::string>{tr("Changes"), tr("History")});
    m_tabs->setContentHeight(26);
    m_tabs->onCurrentChanged = [this](int index) { setTab(index); };

    m_changes = addChild<ChangesPage>();
    m_changes->onSelectionChanged = [this](const Change& change) {
        m_workingChange = change;
        m_hasWorkingChange = true;
        if (m_tab == 0)
            showWorkingDiff(change);
    };
    m_changes->onSelectionCleared = [this] {
        m_hasWorkingChange = false;
        if (m_tab == 0)
            showEmptyDiff();
    };
    m_history = addChild<HistoryPage>();
    m_history->setVisible(false);
    m_history->onSelectionChanged = [this](const Commit& commit) {
        m_commit = commit;
        m_hasCommit = true;
        if (m_tab == 1)
            showCommitDiff(commit);
    };
    m_history->onSelectionCleared = [this] {
        m_hasCommit = false;
        if (m_tab == 1)
            showEmptyDiff();
    };

    m_diff = addChild<DiffPanel>();
    m_diff->setFill(withAlpha(ColorId::SecondBackground, 0.94));

    updateBar();
    updateTabs();
    showEmptyDiff();
}

void RepositoryView::setWorkingDiffLoader(WorkingDiffLoader loader)
{
    m_workingDiffLoader = std::move(loader);
}

void RepositoryView::setCommitDiffLoader(CommitDiffLoader loader)
{
    m_commitDiffLoader = std::move(loader);
}

void RepositoryView::setState(const RepositoryState& state)
{
    m_state = state;
    m_branchPill->setEnabled(!state.busy && !state.loading);
    m_newBranch->setEnabled(!state.busy && !state.loading);
    updateBar();
    updateTabs();
    m_changes->setState(state);
    m_history->setState(state);
    requestLayout();
}

void RepositoryView::setTab(int index)
{
    const int tab = std::clamp(index, 0, 1);
    if (tab == m_tab) {
        m_changes->setVisible(tab == 0);
        m_history->setVisible(tab == 1);
        return;
    }
    m_tab = tab;
    m_changes->setVisible(tab == 0);
    m_history->setVisible(tab == 1);
    if (m_tabs->currentIndex() != tab)
        m_tabs->setCurrentIndex(tab, false);
    if (tab == 0) {
        if (m_hasWorkingChange)
            showWorkingDiff(m_workingChange);
        else
            showEmptyDiff();
    } else {
        if (m_hasCommit)
            showCommitDiff(m_commit);
        else
            showEmptyDiff();
    }
    requestLayout();
}

void RepositoryView::updateBar()
{
    m_repoSelector->setRepository(m_state.name, m_state.path);
    m_branchPill->setBranch(m_state.headBranch);

    std::string remote;
    if (!m_state.upstream.empty()) {
        const size_t slash = m_state.upstream.find('/');
        remote = slash == std::string::npos ? m_state.upstream : m_state.upstream.substr(0, slash);
    }
    if (m_state.remoteUrl.empty())
        m_syncCaption->setText(tr("No remote"));
    else if (!remote.empty())
        m_syncCaption->setText(tr("Pull ") + remote);
    else
        m_syncCaption->setText(tr("Sync"));

    std::string detail;
    if (m_state.headBranch.empty()) {
        detail = tr("Detached HEAD");
    } else if (m_state.upstream.empty()) {
        detail = tr("No upstream branch");
    } else if (m_state.ahead == 0 && m_state.behind == 0) {
        detail = tr("Up to date");
    } else {
        if (m_state.ahead > 0)
            detail = std::to_string(m_state.ahead) + " " + tr("ahead");
        if (m_state.behind > 0) {
            if (!detail.empty())
                detail += "  ·  ";
            detail += std::to_string(m_state.behind) + " " + tr("behind");
        }
    }
    m_syncDetail->setText(detail);
    m_syncDetail->setToolTip(detail);
    const bool hasRemote = !m_state.remoteUrl.empty();
    m_syncDetail->setVisible(hasRemote && !detail.empty());
    m_connectRemote->setVisible(!hasRemote);
    m_connectRemote->setEnabled(!m_state.loading && !m_state.busy);

    const bool loading = m_state.loading || m_state.busy;
    if (loading) {
        m_busy->setVisible(true);
        m_busy->setRunning(true);
    } else {
        m_busy->setVisible(false);
        m_busy->setRunning(false);
    }
    const bool ready = !m_state.loading && !m_state.busy;
    m_fetchButton->setEnabled(ready && !m_state.remoteUrl.empty());
    m_pullButton->setEnabled(ready && !m_state.upstream.empty());
    m_pushButton->setEnabled(ready && !m_state.remoteUrl.empty() && !m_state.headBranch.empty()
                             && m_state.hasHead);
}

void RepositoryView::updateTabs()
{
    const int count = int(m_state.changes.size());
    if (count == m_lastChangeCount)
        return;
    m_lastChangeCount = count;
    m_tabs->setItems({count > 0 ? std::string(tr("Changes")) + "  " + std::to_string(count) : std::string(tr("Changes")),
                      std::string(tr("History"))});
    if (m_tabs->currentIndex() != m_tab)
        m_tabs->setCurrentIndex(m_tab, false);
}

void RepositoryView::layout()
{
    const double width = geometry().width;
    const double height = geometry().height;
    const double bar = metrics::commandBarHeight;
    const double workspace = metrics::workspaceWidth;

    m_repoSelector->setGeometry({0, 0, workspace, bar});

    const double right = width - 14;
    const double button = 30;
    double x = right - button;
    m_preferencesButton->setGeometry({x, std::round((bar - button) / 2), button, button});
    x -= button + 8;
    m_gitHubButton->setGeometry({x, std::round((bar - button) / 2), button, button});
    x -= button + 4;
    m_pushButton->setGeometry({x, std::round((bar - button) / 2), button, button});
    x -= button + 4;
    m_pullButton->setGeometry({x, std::round((bar - button) / 2), button, button});
    x -= button + 4;
    m_fetchButton->setGeometry({x, std::round((bar - button) / 2), button, button});
    m_actionsX = x;

    const double branchX = workspace + 18;
    const double branchSegment = std::clamp((width - workspace) * 0.42, 270.0, 344.0);
    const double syncX = workspace + branchSegment + 18;
    const double syncRight = m_actionsX - 18;
    const double busyLeft = syncRight - 22;

    m_branchCaption->setGeometry({branchX, 12, std::max(0.0, syncX - branchX - 12), 14});
    const double branchPillWidth = std::min(240.0, std::max(110.0, syncX - branchX - 44));
    m_branchPill->setGeometry({branchX, 28, branchPillWidth, 30});
    m_newBranch->setGeometry({branchX + branchPillWidth + 4, 28, 28, 28});
    m_syncCaption->setGeometry({syncX, 12, std::max(0.0, busyLeft - syncX - 8), 14});
    m_syncDetail->setGeometry({syncX, 28, std::max(0.0, busyLeft - syncX - 8), 30});
    const SizeF connectSize = m_connectRemote->sizeHint();
    m_connectRemote->setGeometry({syncX, 27, std::min(connectSize.width, std::max(0.0, busyLeft - syncX - 8)),
                                  connectSize.height});
    m_busy->setGeometry({busyLeft, 22, 22, 22});

    m_tabs->setGeometry({12, bar + 8, workspace - 24, 34});
    const double pageTop = bar + 50;
    const double pageHeight = std::max(0.0, height - pageTop - 12);
    m_changes->setGeometry({12, pageTop, workspace - 24, pageHeight});
    m_history->setGeometry({12, pageTop, workspace - 24, pageHeight});
    m_diff->setGeometry({workspace + 8, bar + 8, std::max(0.0, width - workspace - 20),
                         std::max(0.0, height - bar - 20)});
}

void RepositoryView::paint(Painter& painter)
{
    const double width = geometry().width;
    const double height = geometry().height;
    const double bar = metrics::commandBarHeight;
    const double workspace = metrics::workspaceWidth;

    painter.fillRect(localRect(), color(CuteColor::GlassSurface));
    painter.fillRect({0, bar, workspace, std::max(0.0, height - bar)}, color(CuteColor::GlassHeader));
    painter.fillRect({0, 0, width, bar}, color(CuteColor::GlassHeader));
    painter.drawHorizontalLine(0, bar - 1, width, color(CuteColor::GlassBorder));
    painter.drawVerticalLine(workspace, 10, std::max(0.0, bar - 20), color(CuteColor::GlassBorder));
    const RectF actionGroup{m_actionsX - 7, 13, std::max(0.0, width - (m_actionsX - 7) - 8), bar - 26};
    painter.drawRoundedRect(actionGroup, {11, 0, themeCorners()}, color(CuteColor::GlassPanel),
                            1 / painter.scale(), color(CuteColor::GlassBorder));
    painter.drawVerticalLine(workspace, bar, std::max(0.0, height - bar), color(CuteColor::GlassBorder));
}

std::string RepositoryView::workingDiffSubtitle(const Change& change) const
{
    if (change.untracked())
        return tr("New file");
    if (change.staged() && change.unstaged())
        return tr("Staged and unstaged changes");
    if (change.staged())
        return tr("Staged changes");
    return tr("Unstaged changes");
}

std::string RepositoryView::commitSubtitle(const Commit& commit) const
{
    return commit.author + "  ·  " + commit.date + "  ·  " + commit.shortHash;
}

void RepositoryView::showWorkingDiff(const Change& change)
{
    const uint64_t request = ++m_diffRequest;
    const std::string title = change.path;
    const std::string subtitle = workingDiffSubtitle(change);
    m_diff->showLoading(title, subtitle);
    m_diff->clearAction();
    if (!m_workingDiffLoader) {
        m_diff->showMessage(title, subtitle, tr("The diff is not available."), "warning");
        return;
    }
    Change copy = change;
    m_workingDiffLoader(copy, [this, request, title, subtitle, copy](GitDiff diff) {
        if (request != m_diffRequest)
            return;
        m_diff->showDiff(title, subtitle, diff);
        if (!m_state.busy && !m_state.loading) {
            m_diff->setAction(tr("Discard"), "discard",
                              [this, copy] { if (onDiscard) onDiscard(copy); }, true);
        }
    });
}

void RepositoryView::showCommitDiff(const Commit& commit)
{
    const uint64_t request = ++m_diffRequest;
    const std::string title = commit.subject;
    const std::string subtitle = commitSubtitle(commit);
    m_diff->showLoading(title, subtitle);
    m_diff->clearAction();
    if (!m_commitDiffLoader) {
        m_diff->showMessage(title, subtitle, tr("The diff is not available."), "warning");
        return;
    }
    Commit copy = commit;
    m_commitDiffLoader(copy, [this, request, title, subtitle](GitDiff diff) {
        if (request != m_diffRequest)
            return;
        m_diff->showDiff(title, subtitle, diff);
        m_diff->clearAction();
    });
}

void RepositoryView::showEmptyDiff()
{
    ++m_diffRequest;
    m_diff->clearAction();
    if (m_state.loading) {
        m_diff->showLoading(tr("Loading repository"), m_state.name);
        return;
    }
    if (m_tab == 0) {
        m_diff->showMessage(tr("No changed file"), {},
                            tr("Make a change to see its diff here."), "check-circle");
    } else {
        m_diff->showMessage(tr("No commit selected"), {},
                            tr("Choose a commit to see its diff."), "history");
    }
}

} // namespace cutegit
