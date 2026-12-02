// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/welcomeview.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/i18n.h"
#include "git/gitservice.h"
#include "ui/color_provider.h"
#include "ui/icon.h"
#include "ui/image.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"
#include "widgets/panel.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

namespace {

Color rowHighlight(bool pressed)
{
    return pressed ? color(ColorId::ItemPressed) : color(CuteColor::RowHighlight);
}

constexpr double kContentMaximum = 680;
constexpr double kSideMargin = 24;
constexpr double kTitleSize = metrics::heroTitle;
constexpr double kActionHeight = metrics::actionRowHeight;
constexpr double kRecentHeight = metrics::recentRowHeight;

class BrandMark : public View
{
public:
    BrandMark()
    {
        const std::string icon = themeIconPath("cutegit", 64);
        m_image = Image::fromFile(icon.empty() ? CUTEGIT_ICON_PATH : icon);
    }

protected:
    void paint(Painter& painter) override
    {
        if (m_image.isNull()) {
            painter.drawRoundedRect(localRect(), {17, 0, themeCorners()}, color(CuteColor::AccentSubtle));
            return;
        }
        painter.save();
        painter.clipRoundedRect(localRect(), 17, themeCorners());
        painter.drawImage(m_image, localRect());
        painter.restore();
    }

private:
    Image m_image;
};

class WelcomeActionRow : public View
{
public:
    WelcomeActionRow(std::string glyph, std::string title, std::string description)
    {
        setTracksHover(true);
        m_icon = addChild<Icon>(std::move(glyph), 20);
        m_icon->setColor(ColorId::Highlight);
        m_title = addChild<Label>(std::move(title));
        m_title->setFontSize(14);
        m_title->setWeight(600);
        m_title->setElide(Label::Elide::Middle);
        m_text = addChild<Label>(std::move(description));
        m_text->setFontSize(metrics::footnote);
        m_text->setColor(ColorId::DisabledText);
        m_text->setElide(Label::Elide::Middle);
        m_chevron = addChild<Icon>("chevron-right", 16);
        m_chevron->setColor(ColorId::DisabledText);
        setLayoutHints({.fillWidth = true, .preferredHeight = kActionHeight});
    }

    void setLast(bool last) { m_last = last; }
    std::function<void()> onClicked;

    bool acceptsPointer() const override { return true; }
    CursorShape cursorShape() const override { return CursorShape::Pointer; }
    SizeF sizeHint() const override { return {0, kActionHeight}; }

protected:
    void layout() override
    {
        const double height = geometry().height;
        m_icon->setGeometry({17, std::round((height - 40) / 2) + 10, 20, 20});
        m_title->setGeometry({74, 15, std::max(0.0, geometry().width - 118), 21});
        m_text->setGeometry({74, 38, std::max(0.0, geometry().width - 118), 18});
        m_chevron->setGeometry({geometry().width - 32, std::round((height - 16) / 2), 16, 16});
    }

    void paint(Painter& painter) override
    {
        const Theme& theme = Theme::current();
        if (isHovered() || m_pressed)
            painter.fillRect(localRect(), rowHighlight(m_pressed));
        painter.drawRoundedRect({18, std::round((geometry().height - 40) / 2), 40, 40},
                                {theme.mediumRadius, 0, themeCorners()}, color(CuteColor::AccentSubtle));
        if (!m_last)
            painter.drawHorizontalLine(74, geometry().height - 1,
                                       std::max(0.0, geometry().width - 74 - metrics::panelPadding),
                                       color(ColorId::Separator));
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
            onClicked();
    }

private:
    Icon* m_icon;
    Label* m_title;
    Label* m_text;
    Icon* m_chevron;
    bool m_last = false;
    bool m_pressed = false;
};

class RecentRow : public View
{
public:
    explicit RecentRow(std::string path)
        : m_path(std::move(path))
    {
        setTracksHover(true);
        m_icon = addChild<Icon>("repository", 18);
        m_icon->setColor(ColorId::DisabledText);
        m_name = addChild<Label>(repositoryNameFromPath(m_path));
        m_name->setFontSize(13);
        m_name->setWeight(500);
        m_name->setElide(Label::Elide::Middle);
        m_detail = addChild<Label>(m_path);
        m_detail->setFontSize(metrics::footnote - 0.5);
        m_detail->setColor(ColorId::DisabledText);
        m_detail->setElide(Label::Elide::Middle);
        m_chevron = addChild<Icon>("chevron-right", 14);
        m_chevron->setColor(ColorId::DisabledText);
        setToolTip(m_path);
        setLayoutHints({.fillWidth = true, .preferredHeight = kRecentHeight});
    }

    void setLast(bool last) { m_last = last; }
    std::function<void(std::string)> onClicked;

    bool acceptsPointer() const override { return true; }
    CursorShape cursorShape() const override { return CursorShape::Pointer; }
    SizeF sizeHint() const override { return {0, kRecentHeight}; }

protected:
    void layout() override
    {
        m_icon->setGeometry({17, std::round((geometry().height - 18) / 2), 18, 18});
        m_name->setGeometry({48, 8, std::max(0.0, geometry().width - 88), 19});
        m_detail->setGeometry({48, 28, std::max(0.0, geometry().width - 88), 16});
        m_chevron->setGeometry({geometry().width - 29, std::round((geometry().height - 14) / 2), 14, 14});
    }

    void paint(Painter& painter) override
    {
        if (isHovered() || m_pressed)
            painter.fillRect(localRect(), rowHighlight(m_pressed));
        if (!m_last)
            painter.drawHorizontalLine(48, geometry().height - 1,
                                       std::max(0.0, geometry().width - 48 - metrics::panelPadding),
                                       color(ColorId::Separator));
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
            onClicked(m_path);
    }

private:
    std::string m_path;
    Icon* m_icon;
    Label* m_name;
    Label* m_detail;
    Icon* m_chevron;
    bool m_last = false;
    bool m_pressed = false;
};

} // namespace

class WelcomeContent : public View
{
public:
    WelcomeContent()
    {
        setLayoutHints({.fillWidth = true});
        m_mark = addChild<BrandMark>();
        m_title = addChild<Label>("CuteGit");
        m_title->setFontSize(kTitleSize);
        m_title->setWeight(700);
        m_subtitle = addChild<Label>(tr("A fast, native Git client built with the Cutefish toolkit."));
        m_subtitle->setFontSize(13);
        m_subtitle->setColor(ColorId::DisabledText);
        m_author = addChild<Label>(tr("by Amadeo Nesi"));
        m_author->setFontSize(metrics::footnote);
        m_author->setColor(ColorId::DisabledText);

        m_startCaption = addChild<Label>(tr("Get started"));
        m_startCaption->setFontSize(10);
        m_startCaption->setWeight(600);
        m_startCaption->setLetterSpacing(0.4);
        m_startCaption->setColor(ColorId::DisabledText);
        m_actionsPanel = addChild<Panel>();
        m_actionsPanel->setLayoutHints({});
        m_add = addAction("folder", tr("Add Local Repository"),
                          tr("Open a repository that is already on this computer."));
        m_clone = addAction("download", tr("Clone a Repository"),
                            tr("Bring a repository from GitHub or another remote here."));
        m_create = addAction("plus", tr("Create New Repository"),
                             tr("Start a new Git repository from an empty folder."));
        m_gitHub = addAction("github", tr("Connect GitHub"),
                             tr("Add an account and clone from your GitHub repositories."));
        m_add->setLast(false);
        m_clone->setLast(false);
        m_create->setLast(false);
        m_gitHub->setLast(true);
        m_add->onClicked = [this] { if (onAddLocalRepository) onAddLocalRepository(); };
        m_clone->onClicked = [this] { if (onCloneRepository) onCloneRepository(); };
        m_create->onClicked = [this] { if (onCreateRepository) onCreateRepository(); };
        m_gitHub->onClicked = [this] { if (onGitHub) onGitHub(); };

        m_recentCaption = addChild<Label>(tr("Recent repositories"));
        m_recentCaption->setFontSize(10);
        m_recentCaption->setWeight(600);
        m_recentCaption->setLetterSpacing(0.4);
        m_recentCaption->setColor(ColorId::DisabledText);
        m_recentPanel = addChild<Panel>();
        m_recentPanel->setLayoutHints({});
        m_recentEmpty = addChild<Label>(tr("No repositories yet. Add one to get started."));
        m_recentEmpty->setFontSize(metrics::footnote);
        m_recentEmpty->setColor(ColorId::DisabledText);
        m_recentEmpty->setWrap(true);

        m_footer = addChild<Label>(tr("Native for Cutefish  ·  BSD-3-Clause"));
        m_footer->setFontSize(metrics::footnote - 1);
        m_footer->setColor(ColorId::DisabledText);
        m_footer->setTextAlignment(Label::TextAlignment::Center);
    }

    void setRecent(std::vector<std::string> repositories)
    {
        while (!m_recentPanel->children().empty())
            m_recentPanel->takeChild(m_recentPanel->children().front().get());
        m_recentRows.clear();
        for (size_t i = 0; i < repositories.size(); ++i) {
            RecentRow* row = m_recentPanel->addChild<RecentRow>(repositories[i]);
            row->setLast(i + 1 == repositories.size());
            row->onClicked = [this](std::string path) {
                if (onOpenRecent)
                    onOpenRecent(std::move(path));
            };
            m_recentRows.push_back(row);
        }
        m_recentEmpty->setVisible(repositories.empty());
        m_recentPanel->setVisible(!repositories.empty());
        requestLayout();
    }

    SizeF sizeHint() const override { return {kContentMaximum + 2 * kSideMargin, heightForWidth(kContentMaximum)}; }
    double heightForWidth(double width) const override
    {
        (void)width;
        double y = 48;
        y += 64 + 32;
        y += 24;
        y += 4 * kActionHeight;
        y += 30 + 24;
        const double recentRows = m_recentRows.size() * kRecentHeight;
        y += m_recentPanel->isVisible() ? recentRows : 36;
        y += 46;
        return y;
    }

    std::function<void()> onAddLocalRepository;
    std::function<void()> onCloneRepository;
    std::function<void()> onCreateRepository;
    std::function<void()> onGitHub;
    std::function<void(std::string)> onOpenRecent;

protected:
    void layout() override
    {
        const double width = geometry().width;
        const double contentWidth = contentWidthFor(width);
        const double x = std::round((width - contentWidth) / 2);
        double y = 48;
        m_mark->setGeometry({x, y, 64, 64});
        m_title->setGeometry({x + 82, y - 2, contentWidth - 82, 45});
        m_subtitle->setGeometry({x + 82, y + 37, contentWidth - 82, 18});
        m_author->setGeometry({x + 82, y + 57, contentWidth - 82, 16});
        y += 64 + 32;

        m_startCaption->setGeometry({x + 2, y, contentWidth - 4, 14});
        y += 24;
        const double actionsHeight = 4 * kActionHeight;
        m_actionsPanel->setGeometry({x, y, contentWidth, actionsHeight});
        m_add->setGeometry({0, 0, contentWidth, kActionHeight});
        m_clone->setGeometry({0, kActionHeight, contentWidth, kActionHeight});
        m_create->setGeometry({0, 2 * kActionHeight, contentWidth, kActionHeight});
        m_gitHub->setGeometry({0, 3 * kActionHeight, contentWidth, kActionHeight});
        y += actionsHeight + 30;

        m_recentCaption->setGeometry({x + 2, y, contentWidth - 4, 14});
        y += 24;
        if (m_recentPanel->isVisible()) {
            const double height = m_recentRows.size() * kRecentHeight;
            m_recentPanel->setGeometry({x, y, contentWidth, height});
            for (size_t i = 0; i < m_recentRows.size(); ++i)
                m_recentRows[i]->setGeometry({0, double(i) * kRecentHeight, contentWidth, kRecentHeight});
            m_recentEmpty->setVisible(false);
        } else {
            m_recentEmpty->setGeometry({x + 2, y + 2, contentWidth - 4, 28});
        }

        m_footer->setGeometry({x, geometry().height - 30, contentWidth, 16});
    }

private:
    WelcomeActionRow* addAction(std::string glyph, std::string title, std::string description)
    {
        return m_actionsPanel->addChild<WelcomeActionRow>(std::move(glyph), std::move(title),
                                                          std::move(description));
    }

    static double contentWidthFor(double width)
    {
        return std::max(0.0, std::min(kContentMaximum, width - 2 * kSideMargin));
    }

    BrandMark* m_mark;
    Label* m_title;
    Label* m_subtitle;
    Label* m_author;
    Label* m_startCaption;
    Panel* m_actionsPanel;
    WelcomeActionRow* m_add;
    WelcomeActionRow* m_clone;
    WelcomeActionRow* m_create;
    WelcomeActionRow* m_gitHub;
    Label* m_recentCaption;
    Panel* m_recentPanel;
    std::vector<RecentRow*> m_recentRows;
    Label* m_recentEmpty;
    Label* m_footer;
};

WelcomeView::WelcomeView()
{
    setScrollDirections(false, true);
    setVerticalBarPolicy(BarPolicy::AsNeeded);
    setVerticalBarPadding(16, 20);
    setBottomCornerRadius(Theme::current().windowRadius);
    setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_content = setContent<WelcomeContent>();
    m_content->onAddLocalRepository = [this] { if (onAddLocalRepository) onAddLocalRepository(); };
    m_content->onCloneRepository = [this] { if (onCloneRepository) onCloneRepository(); };
    m_content->onCreateRepository = [this] { if (onCreateRepository) onCreateRepository(); };
    m_content->onGitHub = [this] { if (onGitHub) onGitHub(); };
    m_content->onOpenRecent = [this](std::string path) {
        if (onOpenRecent)
            onOpenRecent(std::move(path));
    };
}

void WelcomeView::setRecentRepositories(std::vector<std::string> repositories)
{
    m_content->setRecent(std::move(repositories));
}

} // namespace cutegit
