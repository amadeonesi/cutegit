// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "views/diffview.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <utility>
#include <vector>

#include "base/strings.h"
#include "ui/color_provider.h"
#include "ui/label.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;

namespace cutegit {

namespace {

enum class LineType {
    FileHeader,
    Meta,
    Hunk,
    Added,
    Removed,
    Context,
};

struct DiffLine
{
    LineType type = LineType::Context;
    int oldLine = 0;
    int newLine = 0;
    std::string text;
};

std::vector<std::string_view> linesOf(std::string_view text)
{
    std::vector<std::string_view> lines;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string_view::npos)
            end = text.size();
        std::string_view line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r')
            line.remove_suffix(1);
        lines.push_back(line);
        start = end + 1;
    }
    return lines;
}

bool parseNumber(std::string_view text, size_t& position, int& value)
{
    while (position < text.size() && !std::isdigit(static_cast<unsigned char>(text[position])))
        ++position;
    if (position >= text.size())
        return false;
    value = 0;
    while (position < text.size() && std::isdigit(static_cast<unsigned char>(text[position]))) {
        value = value * 10 + (text[position] - '0');
        ++position;
    }
    return true;
}

bool parseHunkHeader(const std::string& text, int& oldStart, int& newStart)
{
    size_t position = 0;
    if (!parseNumber(text, position, oldStart))
        return false;
    while (position < text.size() && text[position] != '+')
        ++position;
    if (position >= text.size())
        return false;
    return parseNumber(text, position, newStart);
}

std::string fileHeaderPath(const std::string& text)
{
    const size_t marker = text.find(" b/");
    if (marker == std::string::npos)
        return text;
    std::string path = text.substr(marker + 3);
    if (path.size() >= 2 && path.front() == '"' && path.back() == '"')
        path = path.substr(1, path.size() - 2);
    return path;
}

std::string expandTabs(std::string text)
{
    std::string expanded;
    expanded.reserve(text.size());
    for (const char c : text) {
        if (c == '\t')
            expanded += "    ";
        else
            expanded += c;
    }
    return cutefish::base::strings::sanitizedUtf8(expanded);
}

std::vector<DiffLine> parseDiff(const std::string& text)
{
    constexpr size_t kMaximumLines = 2500;
    std::vector<DiffLine> result;
    result.reserve(std::min(kMaximumLines, linesOf(text).size()));

    int nextOld = 0;
    int nextNew = 0;
    bool preamble = true;
    for (std::string_view raw : linesOf(text)) {
        if (result.size() >= kMaximumLines) {
            DiffLine truncated;
            truncated.type = LineType::Meta;
            truncated.text = "... diff truncated ...";
            result.push_back(std::move(truncated));
            break;
        }
        if (raw.empty())
            continue;
        std::string line(raw);
        std::string_view view(line);
        if (view.starts_with("diff --git ")) {
            preamble = true;
            DiffLine entry;
            entry.type = LineType::FileHeader;
            entry.text = fileHeaderPath(line);
            result.push_back(std::move(entry));
            continue;
        }
        if (preamble && (view.starts_with("index ") || view.starts_with("--- ") || view.starts_with("+++ ")))
            continue;
        if (preamble
            && (view.starts_with("new file mode ") || view.starts_with("deleted file mode ")
                || view.starts_with("similarity index ") || view.starts_with("rename from ")
                || view.starts_with("rename to ") || view.starts_with("copy from ")
                || view.starts_with("copy to ") || view.starts_with("old mode ") || view.starts_with("new mode ")
                || view.starts_with("Binary files ") || view.starts_with("GIT binary patch"))) {
            DiffLine entry;
            entry.type = LineType::Meta;
            entry.text = line;
            result.push_back(std::move(entry));
            continue;
        }
        if (view.starts_with("@@")) {
            preamble = false;
            DiffLine entry;
            entry.type = LineType::Hunk;
            entry.text = line;
            int oldStart = 0;
            int newStart = 0;
            if (parseHunkHeader(line, oldStart, newStart)) {
                nextOld = oldStart;
                nextNew = newStart;
            }
            result.push_back(std::move(entry));
            continue;
        }
        if (view.starts_with('\\')) {
            preamble = false;
            DiffLine entry;
            entry.type = LineType::Meta;
            entry.text = line;
            result.push_back(std::move(entry));
            continue;
        }
        if (view.starts_with('+')) {
            preamble = false;
            DiffLine entry;
            entry.type = LineType::Added;
            entry.newLine = nextNew++;
            entry.text = expandTabs(line);
            result.push_back(std::move(entry));
            continue;
        }
        if (view.starts_with('-')) {
            preamble = false;
            DiffLine entry;
            entry.type = LineType::Removed;
            entry.oldLine = nextOld++;
            entry.text = expandTabs(line);
            result.push_back(std::move(entry));
            continue;
        }
        if (view.starts_with(' ')) {
            preamble = false;
            DiffLine entry;
            entry.type = LineType::Context;
            entry.oldLine = nextOld++;
            entry.newLine = nextNew++;
            entry.text = expandTabs(line);
            result.push_back(std::move(entry));
            continue;
        }
        DiffLine entry;
        entry.type = LineType::Meta;
        entry.text = expandTabs(line);
        result.push_back(std::move(entry));
    }
    return result;
}

Color lineNumberColor(LineType type)
{
    switch (type) {
    case LineType::Added:
        return withAlpha(CuteColor::DiffAddedText, 0.55).resolve();
    case LineType::Removed:
        return withAlpha(CuteColor::DiffRemovedText, 0.55).resolve();
    case LineType::Hunk:
        return withAlpha(CuteColor::DiffHunkText, 0.55).resolve();
    default:
        return Theme::current().disabledText;
    }
}

Color lineTextColor(LineType type)
{
    switch (type) {
    case LineType::Added:
        return color(CuteColor::DiffAddedText);
    case LineType::Removed:
        return color(CuteColor::DiffRemovedText);
    case LineType::Hunk:
        return color(CuteColor::DiffHunkText);
    case LineType::Meta:
        return Theme::current().disabledText;
    case LineType::FileHeader:
        return Theme::current().text;
    case LineType::Context:
        return Theme::current().text;
    }
    return Theme::current().text;
}

double rowHeight(LineType type)
{
    switch (type) {
    case LineType::FileHeader:
        return 28;
    case LineType::Hunk:
        return 23;
    default:
        return 21;
    }
}

class DiffLineView : public View
{
public:
    explicit DiffLineView(DiffLine line)
        : m_type(line.type)
        , m_text(std::move(line.text))
        , m_height(rowHeight(m_type))
    {
        setClipsChildren(true);
        if (m_type == LineType::Added || m_type == LineType::Removed || m_type == LineType::Context)
            setLineNumbers(line.oldLine, line.newLine);
        createLabels();
        setTracksHover(true);
    }

    double height() const { return m_height; }
    double codeWidth() const { return m_code ? m_code->sizeHint().width : 0; }

    void setWidth(double width)
    {
        if (width == geometry().width)
            return;
        setGeometry({0, geometry().y, width, m_height});
    }

protected:
    void layout() override
    {
        const double width = geometry().width;
        if (m_type == LineType::FileHeader) {
            m_code->setGeometry({14, 0, std::max(0.0, width - 28), m_height});
            return;
        }
        if (m_type == LineType::Hunk || m_type == LineType::Meta) {
            m_code->setGeometry({14, 0, std::max(0.0, width - 28), m_height});
            return;
        }
        if (m_old)
            m_old->setGeometry({4, 0, 32, m_height});
        if (m_new)
            m_new->setGeometry({42, 0, 32, m_height});
        m_code->setGeometry({82, 0, std::max(0.0, width - 94), m_height});
    }

    void paint(Painter& painter) override
    {
        switch (m_type) {
        case LineType::Added:
            painter.fillRect(localRect(), color(CuteColor::DiffAddedBackground));
            break;
        case LineType::Removed:
            painter.fillRect(localRect(), color(CuteColor::DiffRemovedBackground));
            break;
        case LineType::Hunk:
            painter.fillRect(localRect(), color(CuteColor::DiffHunkBackground));
            break;
        case LineType::FileHeader:
            painter.fillRect(localRect(), color(CuteColor::DiffHeaderBackground));
            break;
        default:
            break;
        }
        if (m_type == LineType::Added || m_type == LineType::Removed || m_type == LineType::Context)
            painter.drawVerticalLine(78, 0, m_height, color(ColorId::Separator));
    }

private:
    void setLineNumbers(int oldLine, int newLine)
    {
        if (oldLine > 0) {
            m_old = addChild<Label>(std::to_string(oldLine));
            m_old->setFontSize(metrics::code);
            m_old->setTextAlignment(Label::TextAlignment::Right);
            m_old->setVerticallyCentered(true);
            m_old->setColor(lineNumberColor(m_type));
        }
        if (newLine > 0) {
            m_new = addChild<Label>(std::to_string(newLine));
            m_new->setFontSize(metrics::code);
            m_new->setTextAlignment(Label::TextAlignment::Right);
            m_new->setVerticallyCentered(true);
            m_new->setColor(lineNumberColor(m_type));
        }
    }

    void createLabels()
    {
        const Theme& theme = Theme::current();
        m_code = addChild<Label>(m_text);
        m_code->setFontSize(metrics::diff);
        m_code->setFontFamily(theme.fixedFontFamily.empty() ? "monospace" : theme.fixedFontFamily);
        m_code->setFontFeatures({{"tnum", 1}});
        m_code->setWrap(false);
        m_code->setElide(Label::Elide::None);
        m_code->setVerticallyCentered(true);
        m_code->setColor(lineTextColor(m_type));
        if (m_type == LineType::FileHeader) {
            m_code->setWeight(600);
            m_code->setFontSize(metrics::footnote);
        } else if (m_type == LineType::Meta) {
            m_code->setFontSize(metrics::footnote);
        } else if (m_type == LineType::Hunk) {
            m_code->setWeight(600);
        }
    }

    LineType m_type;
    std::string m_text;
    double m_height;
    Label* m_old = nullptr;
    Label* m_new = nullptr;
    Label* m_code = nullptr;
};

} // namespace

class DiffView::Content : public View
{
public:
    Content()
    {
        setLayoutHints({.fillWidth = true});
    }

    void setLines(std::vector<DiffLine> lines)
    {
        while (!children().empty())
            takeChild(children().front().get());
        m_rows.clear();
        m_maxWidth = 360;
        for (DiffLine& line : lines) {
            auto* row = addChild<DiffLineView>(std::move(line));
            const double code = row->codeWidth();
            m_maxWidth = std::max(m_maxWidth, 110 + code + 18);
            m_rows.push_back(row);
        }
        requestLayout();
    }

    SizeF sizeHint() const override { return {m_maxWidth, totalHeight()}; }
    double heightForWidth(double) const override { return totalHeight(); }

protected:
    void layout() override
    {
        double y = 0;
        const double width = geometry().width;
        for (DiffLineView* row : m_rows) {
            row->setGeometry({0, y, width, row->height()});
            y += row->height();
        }
    }

private:
    double totalHeight() const
    {
        double height = 0;
        for (const DiffLineView* row : m_rows)
            height += row->height();
        return height;
    }

    std::vector<DiffLineView*> m_rows;
    double m_maxWidth = 360;
};

DiffView::DiffView()
{
    setScrollDirections(true, true);
    setVerticalBarPolicy(BarPolicy::AsNeeded);
    setVerticalBarPadding(4, 4);
    setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_content = setContent<Content>();
}

void DiffView::setDiff(std::string text)
{
    std::vector<DiffLine> lines = parseDiff(text);
    m_lineCount = lines.empty() ? 0 : lines.size();
    m_content->setLines(std::move(lines));
    setScrollPosition({0, 0});
    requestLayout();
}

void DiffView::clear()
{
    m_content->setLines({});
    m_lineCount = 0;
    setScrollPosition({0, 0});
    requestLayout();
}

} // namespace cutegit
