// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <string>

#include "widgets/panel.h"

namespace cutefish::ui {
class Label;
class RoundImageButton;
}
namespace cutegit {
class WebPageView;
}

namespace cutegit {

// A right-hand drawer with a small embedded github.com page. The window
// keeps an opaque background; the drawer and its toolbar use the app's glass
// surfaces.
class GitHubPanel : public Panel
{
public:
    GitHubPanel();
    ~GitHubPanel() override;

    void open(std::string url = {});
    void closePanel();
    bool isShowing() const { return isVisible(); }

    void goBack();
    void goForward();
    void reload();
    void openExternal();

    std::function<void()> onCloseRequested;
    std::function<void()> onAccountsRequested;
    std::function<void()> onOpenExternalRequested;

protected:
    void layout() override;
    void paint(cutefish::ui::Painter& painter) override;

private:
    void ensureWebView();
    void updateNavigation(std::string title, std::string url, std::string error);

    cutefish::ui::Label* m_title;
    cutefish::ui::Label* m_url;
    cutefish::ui::RoundImageButton* m_back;
    cutefish::ui::RoundImageButton* m_forward;
    cutefish::ui::RoundImageButton* m_reload;
    cutefish::ui::RoundImageButton* m_accounts;
    cutefish::ui::RoundImageButton* m_external;
    cutefish::ui::RoundImageButton* m_close;
    WebPageView* m_web = nullptr;
    std::string m_urlText = "https://github.com";
};

} // namespace cutegit
