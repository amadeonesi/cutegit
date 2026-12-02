// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <string>

#include "ui/view.h"

namespace cutefish::ui {
class Icon;
class Label;
}

namespace cutegit {

// A quiet centred glyph, title and explanation, for a panel with nothing to
// show yet.
class EmptyState : public cutefish::ui::View
{
public:
    EmptyState(std::string glyph = {}, std::string title = {}, std::string text = {});

    void setMessage(std::string title, std::string text = {});
    void setGlyph(std::string glyph);

protected:
    void layout() override;

private:
    cutefish::ui::Icon* m_icon;
    cutefish::ui::Label* m_title;
    cutefish::ui::Label* m_text;
};

} // namespace cutegit
