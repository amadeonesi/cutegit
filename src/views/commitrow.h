// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>

#include "git/gitservice.h"
#include "ui/view.h"

namespace cutefish::ui {
class Label;
}

namespace cutegit {

// One commit in the History list, with its summary, author, date and short
// hash.
class CommitRow : public cutefish::ui::View
{
public:
    explicit CommitRow(Commit commit);

    void setSelected(bool selected);
    bool isSelected() const { return m_selected; }
    void setLast(bool last);

    cutefish::ui::SizeF sizeHint() const override;
    bool acceptsPointer() const override { return true; }
    bool acceptsFocus() const override { return true; }
    cutefish::ui::CursorShape cursorShape() const override { return cutefish::ui::CursorShape::Pointer; }

    std::function<void()> onSelected;

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;
    void hoverChanged() override;
    void pointerPress(const cutefish::ui::PointerEvent& event) override;
    void pointerRelease(const cutefish::ui::PointerEvent& event) override;
    bool keyPress(const cutefish::ui::KeyEvent& event) override;

private:
    Commit m_commit;
    bool m_selected = false;
    bool m_last = false;
    bool m_pressed = false;
    cutefish::ui::Label* m_subject;
    cutefish::ui::Label* m_meta;
    cutefish::ui::Label* m_hash;
};

} // namespace cutegit
