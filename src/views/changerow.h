// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>

#include "git/gitservice.h"
#include "ui/view.h"

namespace cutefish::ui {
class Icon;
class Label;
}
namespace cutegit {
enum class CuteColor : uint16_t;
}

namespace cutegit {

// One changed path in the Changes list: a staging box, a status letter, the
// file name and its directory. A press on the box stages or unstages it; a
// press elsewhere selects the file for the diff.
class ChangeRow : public cutefish::ui::View
{
public:
    explicit ChangeRow(Change change);

    void setSelected(bool selected);
    bool isSelected() const { return m_selected; }
    void setLast(bool last);
    void setDetailsVisible(bool visible);
    bool isDetailsVisible() const { return m_detailsVisible; }

    void sizeToWidth(double width);
    cutefish::ui::SizeF sizeHint() const override;
    bool acceptsPointer() const override { return true; }
    bool acceptsFocus() const override { return true; }
    cutefish::ui::CursorShape cursorShape() const override { return cutefish::ui::CursorShape::Pointer; }

    std::function<void()> onSelected;
    std::function<void()> onToggled;

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;
    void hoverChanged() override;
    void focusIn(cutefish::ui::FocusReason reason) override;
    void focusOut() override;
    void pointerPress(const cutefish::ui::PointerEvent& event) override;
    void pointerRelease(const cutefish::ui::PointerEvent& event) override;
    bool keyPress(const cutefish::ui::KeyEvent& event) override;

private:
    cutefish::ui::Color statusColor() const;
    char statusLetter() const;
    void updateSubtitle();

    Change m_change;
    bool m_selected = false;
    bool m_last = false;
    bool m_detailsVisible = true;
    bool m_pressed = false;
    cutefish::ui::Icon* m_check;
    cutefish::ui::Label* m_status;
    cutefish::ui::Label* m_name;
    cutefish::ui::Label* m_detail;
};

} // namespace cutegit
