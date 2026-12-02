// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <optional>

#include "ui/color_mixer.h"
#include "ui/color_provider.h"
#include "ui/view.h"

namespace cutegit {

// A rounded panel on the page, in the theme's second background, with a
// hairline edge. Children are clipped to its corners.
class Panel : public cutefish::ui::View
{
public:
    Panel();

    // Unset: the theme's second background.
    void setFill(std::optional<cutefish::ui::ColorRecipe> fill);

protected:
    void paint(cutefish::ui::Painter& painter) override;

private:
    std::optional<cutefish::ui::ColorRecipe> m_fill;
};

} // namespace cutegit
