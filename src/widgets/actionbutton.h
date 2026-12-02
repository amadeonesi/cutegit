// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <string>

#include "ui/view.h"

namespace cutefish::ui {
class Icon;
class Label;
}

namespace cutegit {

// A compact button with an optional glyph: a filled plate, an accent plate,
// or a quiet text action. It is the app's one button shape besides the
// toolkit's dialog buttons.
class ActionButton : public cutefish::ui::View
{
public:
    enum class Variant {
        Secondary,
        Primary,
        Ghost,
        Destructive,
    };

    explicit ActionButton(std::string text = {}, std::string glyph = {},
                          Variant variant = Variant::Secondary);
    ~ActionButton() override;

    void setText(std::string text);
    void setGlyph(std::string glyph);
    void setVariant(Variant variant);
    // The shorter height used inside a panel's header.
    void setCompact(bool compact);
    bool isCompact() const { return m_compact; }

    cutefish::ui::SizeF sizeHint() const override;
    bool acceptsPointer() const override { return true; }
    bool acceptsFocus() const override { return true; }

    std::function<void()> onClicked;

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;
    void enabledChanged() override;
    void focusIn(cutefish::ui::FocusReason reason) override;
    void focusOut() override;
    void pointerEnter() override;
    void pointerLeave() override;
    void pointerPress(const cutefish::ui::PointerEvent& event) override;
    void pointerRelease(const cutefish::ui::PointerEvent& event) override;
    bool keyPress(const cutefish::ui::KeyEvent& event) override;
    bool keyRelease(const cutefish::ui::KeyEvent& event) override;

private:
    void updateColors();

    cutefish::ui::Label* m_label;
    cutefish::ui::Icon* m_icon;
    Variant m_variant;
    bool m_compact = false;
    bool m_hovered = false;
    bool m_pressed = false;
};

} // namespace cutegit
