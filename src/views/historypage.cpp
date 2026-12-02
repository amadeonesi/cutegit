// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/historypage.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/i18n.h"
#include "ui/cell_layout.h"
#include "ui/color_provider.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/scroll_view.h"
#include "ui/theme.h"
#include "views/commitrow.h"
#include "widgets/colors.h"
#include "widgets/emptystate.h"
#include "widgets/metrics.h"
#include "widgets/panel.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

namespace {

void clearLayout(ColumnLayout* layout)
{
    while (!layout->children().empty())
        layout->takeChild(layout->children().front().get());
}

class PanelSeparator : public View
{
protected:
    void paint(Painter& painter) override
    {
        painter.drawHorizontalLine(0, 0, geometry().width, color(CuteColor::GlassBorder));
    }
};

} // namespace

HistoryPage::HistoryPage()
{
    setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_historyPanel = addChild<Panel>();
    m_historyPanel->setFill(ColorRecipe(CuteColor::GlassPanel));
    m_historyTitle = m_historyPanel->addChild<Label>(tr("Recent commits"));
    m_historyTitle->setFontSize(metrics::pageTitle);
    m_historyTitle->setWeight(600);
    m_historyCount = m_historyPanel->addChild<Label>();
    m_historyCount->setFontSize(metrics::footnote);
    m_historyCount->setColor(ColorId::DisabledText);
    m_historyCount->setVerticallyCentered(true);
    m_separator = m_historyPanel->addChild<PanelSeparator>();
    m_historyEmpty = m_historyPanel->addChild<EmptyState>("history", tr("No commits yet"),
                                                          tr("Create the first commit to start the history."));
    m_historyScroll = m_historyPanel->addChild<ScrollView>();
    m_historyScroll->setScrollDirections(false, true);
    m_historyScroll->setVerticalBarPadding(4, 4);
    m_historyScroll->setBottomCornerRadius(metrics::panelRadius - 1);
    m_historyColumn = m_historyScroll->setContent<ColumnLayout>();
    m_historyColumn->setSpacing(0);
    m_historyColumn->setLayoutHints({.fillWidth = true});
}

void HistoryPage::setState(const RepositoryState& state)
{
    m_loading = state.loading;
    m_commits = state.commits;

    const std::string newest = m_commits.empty() ? std::string() : m_commits.front().hash;
    if (m_selectedHash == m_lastNewest && newest != m_lastNewest)
        m_selectedHash = newest;
    m_lastNewest = newest;

    rebuildCommits();

    if (m_commits.empty()) {
        if (m_loading)
            m_historyEmpty->setMessage(tr("Loading history..."), {});
        else
            showNoCommits();
        return;
    }

    if (m_selectedHash.empty()
        || std::none_of(m_commits.begin(), m_commits.end(),
                        [this](const Commit& commit) { return commit.hash == m_selectedHash; })) {
        m_selectedHash = m_commits.front().hash;
    }
    updateSelection();
    notifySelection();
}

void HistoryPage::rebuildCommits()
{
    m_rows.clear();
    clearLayout(m_historyColumn);
    for (size_t i = 0; i < m_commits.size(); ++i) {
        Commit commit = m_commits[i];
        CommitRow* row = m_historyColumn->addChild<CommitRow>(commit);
        row->setLast(i + 1 == m_commits.size());
        row->setSelected(commit.hash == m_selectedHash);
        row->onSelected = [this, commit] { selectCommit(commit); };
        m_rows.push_back(row);
    }
    m_historyScroll->setVisible(!m_commits.empty());
    m_historyEmpty->setVisible(m_commits.empty());
    m_historyCount->setText(std::to_string(m_commits.size()));
}

void HistoryPage::updateSelection()
{
    for (CommitRow* row : m_rows)
        row->setSelected(false);
    for (size_t i = 0; i < m_rows.size() && i < m_commits.size(); ++i) {
        if (m_commits[i].hash == m_selectedHash) {
            m_rows[i]->setSelected(true);
            break;
        }
    }
}

void HistoryPage::selectCommit(const Commit& commit)
{
    m_selectedHash = commit.hash;
    updateSelection();
    notifySelection();
}

void HistoryPage::notifySelection()
{
    const auto found = std::find_if(m_commits.begin(), m_commits.end(),
                                    [this](const Commit& commit) { return commit.hash == m_selectedHash; });
    if (found != m_commits.end() && onSelectionChanged)
        onSelectionChanged(*found);
}

void HistoryPage::showNoCommits()
{
    m_historyEmpty->setMessage(tr("No commits yet"), tr("Create the first commit to start the history."));
    if (onSelectionCleared)
        onSelectionCleared();
}

void HistoryPage::layout()
{
    const double width = geometry().width;
    const double height = geometry().height;
    m_historyPanel->setGeometry({0, 0, width, height});

    const double headerHeight = 44;
    m_historyTitle->setGeometry({16, 0, 150, headerHeight});
    const double titleWidth = m_historyTitle->sizeHint().width;
    m_historyCount->setGeometry({16 + titleWidth + 7, 0, 36, headerHeight});
    m_separator->setGeometry({0, headerHeight - 1, width, 1});
    m_historyScroll->setGeometry({0, headerHeight, width, std::max(0.0, height - headerHeight)});
    m_historyEmpty->setGeometry({0, headerHeight, width, std::max(0.0, height - headerHeight)});
}

} // namespace cutegit
