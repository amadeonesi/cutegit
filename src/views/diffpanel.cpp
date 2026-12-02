// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/diffpanel.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "ui/color_provider.h"
#include "ui/label.h"
#include "ui/progress_bar.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "base/i18n.h"
#include "views/diffview.h"
#include "widgets/actionbutton.h"
#include "widgets/colors.h"
#include "widgets/emptystate.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

DiffPanel::DiffPanel()
{
    m_title = addChild<Label>();
    m_title->setFontSize(metrics::rowTitle);
    m_title->setWeight(600);
    m_title->setElide(Label::Elide::Middle);
    m_subtitle = addChild<Label>();
    m_subtitle->setFontSize(metrics::footnote);
    m_subtitle->setColor(ColorId::DisabledText);
    m_subtitle->setElide(Label::Elide::Middle);
    m_stats = addChild<Label>();
    m_stats->setFontSize(11);
    m_stats->setVerticallyCentered(true);
    m_stats->setVisible(false);

    m_action = addChild<ActionButton>();
    m_action->setCompact(true);
    m_action->setVisible(false);

    m_diff = addChild<DiffView>();
    m_diff->setVisible(false);

    m_empty = addChild<EmptyState>(std::string(), std::string(tr("No changes")), std::string());
    m_empty->setVisible(true);

    m_busy = addChild<BusyIndicator>();
    m_busy->setRunning(false);
    m_busy->setVisible(false);
    m_loadingText = addChild<Label>(tr("Loading diff..."));
    m_loadingText->setFontSize(metrics::footnote);
    m_loadingText->setColor(ColorId::DisabledText);
    m_loadingText->setTextAlignment(Label::TextAlignment::Center);
    m_loadingText->setVisible(false);
}

void DiffPanel::setHeading(std::string title, std::string subtitle)
{
    m_title->setText(std::move(title));
    m_title->setToolTip(m_title->text());
    m_subtitle->setText(std::move(subtitle));
    m_subtitle->setToolTip(m_subtitle->text());
    m_subtitle->setVisible(!m_subtitle->text().empty());
}

void DiffPanel::setStats(int additions, int deletions, bool visible)
{
    m_stats->setVisible(visible);
    if (!visible) {
        m_stats->setText({});
        return;
    }
    std::vector<Label::Span> spans;
    if (additions > 0)
        spans.push_back({"+" + std::to_string(additions), 500, ColorRecipe(CuteColor::DiffAddedText)});
    if (additions > 0 && deletions > 0)
        spans.push_back({"  "});
    if (deletions > 0)
        spans.push_back({"-" + std::to_string(deletions), 500, ColorRecipe(CuteColor::DiffRemovedText)});
    if (spans.empty())
        spans.push_back({"0", 400, ColorRecipe(ColorId::DisabledText)});
    m_stats->setSpans(std::move(spans));
}

void DiffPanel::showLoading(std::string title, std::string subtitle)
{
    setHeading(std::move(title), std::move(subtitle));
    setStats(0, 0, false);
    m_diff->setVisible(false);
    m_empty->setVisible(false);
    m_busy->setVisible(true);
    m_busy->setRunning(true);
    m_loadingText->setVisible(true);
    m_action->setVisible(false);
    requestLayout();
    requestPaint();
}

void DiffPanel::showMessage(std::string title, std::string subtitle, std::string message, std::string glyph)
{
    setHeading(std::move(title), std::move(subtitle));
    setStats(0, 0, false);
    m_diff->setVisible(false);
    m_busy->setVisible(false);
    m_busy->setRunning(false);
    m_loadingText->setVisible(false);
    m_empty->setGlyph(std::move(glyph));
    m_empty->setMessage(std::move(message), {});
    m_empty->setVisible(true);
    m_action->setVisible(false);
    requestLayout();
    requestPaint();
}

void DiffPanel::showDiff(std::string title, std::string subtitle, const GitDiff& diff)
{
    setHeading(std::move(title), std::move(subtitle));
    m_busy->setVisible(false);
    m_busy->setRunning(false);
    m_loadingText->setVisible(false);
    m_action->setVisible(false);

    if (!diff.error.empty()) {
        setStats(0, 0, false);
        m_diff->setVisible(false);
        m_empty->setGlyph("warning");
        m_empty->setMessage(diff.error, {});
        m_empty->setVisible(true);
        requestLayout();
        requestPaint();
        return;
    }
    if (diff.binary) {
        setStats(0, 0, false);
        m_diff->setVisible(false);
        m_empty->setGlyph("file");
        m_empty->setMessage(tr("Binary file"), tr("CuteGit does not show binary changes."));
        m_empty->setVisible(true);
        requestLayout();
        requestPaint();
        return;
    }
    if (diff.text.empty()) {
        setStats(0, 0, false);
        m_diff->setVisible(false);
        m_empty->setGlyph("file");
        m_empty->setMessage(tr("No textual changes"), tr("The file changed in a way CuteGit does not show."));
        m_empty->setVisible(true);
        requestLayout();
        requestPaint();
        return;
    }

    setStats(diff.additions, diff.deletions, true);
    m_empty->setVisible(false);
    m_diff->setVisible(true);
    m_diff->setDiff(diff.text);
    requestLayout();
    requestPaint();
}

void DiffPanel::clearAction()
{
    m_action->onClicked = {};
    m_action->setVisible(false);
}

void DiffPanel::setAction(std::string text, std::string glyph, Action action, bool destructive)
{
    m_action->setText(std::move(text));
    m_action->setGlyph(std::move(glyph));
    m_action->setVariant(destructive ? ActionButton::Variant::Destructive : ActionButton::Variant::Ghost);
    m_action->onClicked = std::move(action);
    m_action->setVisible(true);
    requestLayout();
}

void DiffPanel::layout()
{
    const double width = geometry().width;
    const double height = geometry().height;
    const double right = metrics::panelPadding;

    const double actionWidth = m_action->isVisible() ? m_action->sizeHint().width : 0;
    const double actionHeight = m_action->isCompact() ? metrics::smallButtonHeight : metrics::buttonHeight;
    if (m_action->isVisible())
        m_action->setGeometry({width - right - actionWidth, std::round((metrics::diffHeaderHeight - actionHeight) / 2),
                               actionWidth, actionHeight});
    const double actionLeft = m_action->isVisible() ? m_action->geometry().x : width - right;

    const double statsWidth = m_stats->isVisible() ? m_stats->sizeHint().width : 0;
    const double statsGap = statsWidth > 0 ? metrics::m : 0;
    const double statsX = actionLeft - statsGap - statsWidth;
    if (m_stats->isVisible()) {
        m_stats->setGeometry({statsX, 0, statsWidth, metrics::diffHeaderHeight});
    }

    const double textRight = m_stats->isVisible() ? statsX - metrics::m : actionLeft - metrics::m;
    const double textWidth = std::max(40.0, textRight - metrics::panelPadding);
    m_title->setGeometry({metrics::panelPadding, 9, textWidth, 20});
    if (m_subtitle->isVisible())
        m_subtitle->setGeometry({metrics::panelPadding, 30, textWidth, 18});

    const double bodyY = metrics::diffHeaderHeight;
    const double bodyHeight = std::max(0.0, height - bodyY);
    m_diff->setGeometry({0, bodyY, width, bodyHeight});
    m_empty->setGeometry({0, bodyY, width, bodyHeight});
    m_loadingText->setGeometry({0, bodyY + (bodyHeight - 20) / 2 + 20, width, 20});
    m_busy->setGeometry({std::round((width - 22) / 2), std::round(bodyY + (bodyHeight - 22) / 2 - 12), 22, 22});
}

void DiffPanel::paint(Painter& painter)
{
    Panel::paint(painter);
    const Theme& theme = Theme::current();
    painter.save();
    painter.clipRoundedRect(localRect(), theme.bigRadius, themeCorners());
    painter.fillRect({0, 0, geometry().width, metrics::diffHeaderHeight}, color(CuteColor::GlassHeader));
    painter.restore();
    painter.drawHorizontalLine(0, metrics::diffHeaderHeight - 1, geometry().width,
                               color(CuteColor::GlassBorder));
}

} // namespace cutegit
