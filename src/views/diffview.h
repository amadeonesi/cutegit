// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <string>

#include "ui/scroll_view.h"

namespace cutegit {

// A read-only unified diff: coloured additions and deletions, line numbers,
// hunk headings and file headings, scrolled in both directions.
class DiffView : public cutefish::ui::ScrollView
{
public:
    DiffView();

    void setDiff(std::string text);
    void clear();
    size_t lineCount() const { return m_lineCount; }

private:
    class Content;
    Content* m_content;
    size_t m_lineCount = 0;
};

} // namespace cutegit
