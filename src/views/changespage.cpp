// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/changespage.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/i18n.h"
#include "base/strings.h"
#include "ui/cell_layout.h"
#include "ui/color_mixer.h"
#include "ui/color_provider.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/scroll_view.h"
#include "ui/text_area.h"
#include "ui/text_field.h"
#include "ui/theme.h"
#include "views/changerow.h"
#include "widgets/actionbutton.h"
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

std::string pluralChanges(size_t count)
{
    if (count == 1)
        return tr("1 staged change");
    return std::to_string(count) + " " + tr("staged changes");
}

} // namespace

ChangesPage::ChangesPage()
{
    setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_filesPanel = addChild<Panel>();
    m_filesPanel->setFill(ColorRecipe(CuteColor::GlassPanel));
    m_filesTitle = m_filesPanel->addChild<Label>(tr("Changed files"));
    m_filesTitle->setFontSize(metrics::pageTitle);
    m_filesTitle->setWeight(600);
    m_filesCount = m_filesPanel->addChild<Label>();
    m_filesCount->setFontSize(metrics::footnote);
    m_filesCount->setColor(ColorId::DisabledText);
    m_filesCount->setVerticallyCentered(true);

    m_stageButton = m_filesPanel->addChild<ActionButton>();
    m_stageButton->setCompact(true);
    m_stageButton->setVariant(ActionButton::Variant::Ghost);
    m_stageButton->onClicked = [this] {
        if (m_busy || m_loading)
            return;
        const bool anyUnstaged = std::any_of(m_changes.begin(), m_changes.end(),
                                             [](const Change& change) { return change.unstaged(); });
        if (anyUnstaged) {
            if (onStageAll)
                onStageAll();
        } else if (onUnstageAll) {
            onUnstageAll();
        }
    };

    m_filesSeparator = m_filesPanel->addChild<PanelSeparator>();

    m_filesEmpty = m_filesPanel->addChild<EmptyState>("check-circle", tr("No local changes"),
                                                      tr("This repository has nothing to commit."));
    m_filesScroll = m_filesPanel->addChild<ScrollView>();
    m_filesScroll->setScrollDirections(false, true);
    m_filesScroll->setVerticalBarPadding(4, 4);
    m_filesScroll->setBottomCornerRadius(metrics::panelRadius - 1);
    m_filesColumn = m_filesScroll->setContent<ColumnLayout>();
    m_filesColumn->setSpacing(0);
    m_filesColumn->setLayoutHints({.fillWidth = true});

    m_commitPanel = addChild<Panel>();
    m_commitPanel->setFill(ColorRecipe(CuteColor::GlassPanel));
    m_summaryLabel = m_commitPanel->addChild<Label>(tr("Summary"));
    m_summaryLabel->setFontSize(metrics::footnote);
    m_summaryLabel->setWeight(500);
    m_summaryLabel->setColor(withAlpha(ColorId::Text, 0.75));
    m_summary = m_commitPanel->addChild<TextField>();
    m_summary->setPlaceholder(tr("Summary of changes"));
    m_summary->setTextMargins(10, 10);
    m_summary->onTextChanged = [this] { updateComposer(); };
    m_summary->onAccepted = [this] { submitCommit(); };
    m_descriptionLabel = m_commitPanel->addChild<Label>(tr("Description"));
    m_descriptionLabel->setFontSize(metrics::footnote);
    m_descriptionLabel->setWeight(500);
    m_descriptionLabel->setColor(withAlpha(ColorId::Text, 0.75));
    m_description = m_commitPanel->addChild<TextArea>();
    m_description->setPlaceholder(tr("Add an optional description"));
    m_description->setPadding({10, 8, 10, 8});
    m_description->setFontSize(12);
    m_description->onTextChanged = [this] { updateComposer(); };
    m_commitButton = m_commitPanel->addChild<ActionButton>(tr("Commit"), "git-commit",
                                                           ActionButton::Variant::Primary);
    m_commitButton->onClicked = [this] { submitCommit(); };
    m_hint = m_commitPanel->addChild<Label>();
    m_hint->setFontSize(metrics::footnote - 0.5);
    m_hint->setColor(ColorId::DisabledText);
    m_hint->setElide(Label::Elide::Middle);

    updateComposer();
}

void ChangesPage::setState(const RepositoryState& state)
{
    m_branch = state.headBranch;
    m_authorName = state.authorName;
    m_authorEmail = state.authorEmail;
    m_stagedCount = state.stagedCount();
    m_loading = state.loading;
    m_busy = state.busy;
    m_changes = state.changes;
    rebuildFiles();
    updateFilesHeader();
    updateComposer();

    if (m_changes.empty()) {
        if (m_loading)
            m_filesEmpty->setMessage(tr("Loading changes..."), {});
        showNoFiles();
        return;
    }

    const auto found = std::find_if(m_changes.begin(), m_changes.end(),
                                    [this](const Change& change) { return change.path == m_selectedPath; });
    if (found == m_changes.end())
        m_selectedPath = m_changes.front().path;
    updateRowSelection();
    notifySelection();
}

void ChangesPage::rebuildFiles()
{
    m_rows.clear();
    clearLayout(m_filesColumn);
    for (size_t i = 0; i < m_changes.size(); ++i) {
        Change change = m_changes[i];
        ChangeRow* row = m_filesColumn->addChild<ChangeRow>(change);
        row->setLast(i + 1 == m_changes.size());
        row->setSelected(change.path == m_selectedPath);
        row->onSelected = [this, change] { selectPath(change); };
        row->onToggled = [this, change] { if (onToggleStaged) onToggleStaged(change); };
        m_rows.push_back(row);
    }
    m_filesScroll->setVisible(!m_changes.empty());
    m_filesEmpty->setVisible(m_changes.empty());
    m_filesColumn->requestLayout();
}

void ChangesPage::updateRowSelection()
{
    for (ChangeRow* row : m_rows)
        row->setSelected(false);
    for (size_t i = 0; i < m_rows.size() && i < m_changes.size(); ++i) {
        if (m_changes[i].path == m_selectedPath) {
            m_rows[i]->setSelected(true);
            break;
        }
    }
}

void ChangesPage::updateFilesHeader()
{
    m_filesCount->setText(std::to_string(m_changes.size()));
    const bool anyUnstaged = std::any_of(m_changes.begin(), m_changes.end(),
                                         [](const Change& change) { return change.unstaged(); });
    const bool anyStaged = std::any_of(m_changes.begin(), m_changes.end(),
                                       [](const Change& change) { return change.staged(); });
    if (anyUnstaged) {
        m_stageButton->setText(tr("Stage all"));
        m_stageButton->setGlyph("plus");
        m_stageButton->setVisible(true);
    } else if (anyStaged) {
        m_stageButton->setText(tr("Unstage all"));
        m_stageButton->setGlyph("minus");
        m_stageButton->setVisible(true);
    } else {
        m_stageButton->setVisible(false);
    }
    m_stageButton->setEnabled(!m_busy && !m_loading);
}

void ChangesPage::updateComposer()
{
    const std::string summary = trimText(m_summary->text());
    const std::string author = m_authorName.empty() || m_authorEmail.empty()
            ? std::string()
            : m_authorName + " <" + m_authorEmail + ">";
    std::string hint;
    if (author.empty())
        hint = tr("Set your Git identity in Preferences.");
    else if (m_stagedCount == 0)
        hint = tr("No staged changes");
    else
        hint = pluralChanges(m_stagedCount) + "  ·  " + m_authorName;
    m_hint->setText(std::move(hint));
    m_hint->setColor(author.empty() ? ColorRecipe(ColorId::DestructiveAction) : ColorRecipe(ColorId::DisabledText));
    m_hint->setToolTip(m_hint->text());

    const bool ready = m_stagedCount > 0 && !summary.empty() && !m_busy && !m_loading;
    m_commitButton->setEnabled(ready);
    if (m_branch.empty()) {
        m_commitButton->setText(tr("Commit"));
        m_commitButton->setToolTip(tr("Commit the staged changes"));
    } else {
        m_commitButton->setText(tr("Commit to ") + m_branch);
        m_commitButton->setToolTip(tr("Commit the staged changes to ") + m_branch);
    }
    m_summary->setEnabled(!m_busy);
    m_description->setEnabled(!m_busy);
    m_commitPanel->requestPaint();
}

void ChangesPage::clearComposer()
{
    m_summary->setText({});
    m_description->setText({});
    updateComposer();
}

void ChangesPage::submitCommit()
{
    if (m_busy || m_loading || m_stagedCount == 0 || !onCommit)
        return;
    const std::string summary = trimText(m_summary->text());
    if (summary.empty())
        return;
    onCommit(summary, trimText(m_description->text()));
}

void ChangesPage::selectPath(const Change& change)
{
    m_selectedPath = change.path;
    updateRowSelection();
    notifySelection();
}

void ChangesPage::notifySelection()
{
    const auto found = std::find_if(m_changes.begin(), m_changes.end(),
                                    [this](const Change& change) { return change.path == m_selectedPath; });
    if (found != m_changes.end() && onSelectionChanged)
        onSelectionChanged(*found);
}

void ChangesPage::showNoFiles()
{
    m_filesEmpty->setMessage(tr("No local changes"), tr("This repository has nothing to commit."));
    if (onSelectionCleared)
        onSelectionCleared();
}

void ChangesPage::layout()
{
    const double width = geometry().width;
    const double height = geometry().height;
    const double gap = metrics::panelGap;
    const double commitHeight = std::min(metrics::commitPanelHeight, std::max(210.0, height * 0.42));
    const double filesHeight = std::max(0.0, height - commitHeight - gap);

    m_filesPanel->setGeometry({0, 0, width, filesHeight});
    m_commitPanel->setGeometry({0, filesHeight + gap, width, commitHeight});

    const double headerHeight = 44;
    m_filesTitle->setGeometry({16, 0, 150, headerHeight});
    const double titleWidth = m_filesTitle->sizeHint().width;
    m_filesCount->setGeometry({16 + titleWidth + 7, 0, 30, headerHeight});
    const SizeF stageSize = m_stageButton->sizeHint();
    m_stageButton->setGeometry({width - 12 - stageSize.width, std::round((headerHeight - stageSize.height) / 2),
                                stageSize.width, stageSize.height});
    m_filesSeparator->setGeometry({0, headerHeight - 1, width, 1});
    m_filesScroll->setGeometry({0, headerHeight, width, std::max(0.0, filesHeight - headerHeight)});
    m_filesEmpty->setGeometry({0, headerHeight, width, std::max(0.0, filesHeight - headerHeight)});

    const double padding = 16;
    const double fieldWidth = std::max(0.0, width - 2 * padding);
    double y = 14;
    m_summaryLabel->setGeometry({padding, y, fieldWidth, 14});
    y += 20;
    m_summary->setGeometry({padding, y, fieldWidth, metrics::inputHeight});
    y += metrics::inputHeight + 12;
    m_descriptionLabel->setGeometry({padding, y, fieldWidth, 14});
    y += 20;
    m_description->setGeometry({padding, y, fieldWidth, metrics::descriptionHeight});
    y += metrics::descriptionHeight + 12;
    m_commitButton->setGeometry({padding, y, fieldWidth, metrics::buttonHeight});
    y += metrics::buttonHeight + 8;
    m_hint->setGeometry({padding, y, fieldWidth, std::max(0.0, commitHeight - y - 10)});
}

} // namespace cutegit
