// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ui/scroll_view.h"

namespace cutegit {
class WelcomeContent;
}

namespace cutegit {

// The first screen: the CuteGit mark, the three ways to start, and the
// repositories opened recently.
class WelcomeView : public cutefish::ui::ScrollView
{
public:
    WelcomeView();

    void setRecentRepositories(std::vector<std::string> repositories);

    std::function<void()> onAddLocalRepository;
    std::function<void()> onCloneRepository;
    std::function<void()> onCreateRepository;
    std::function<void()> onGitHub;
    std::function<void(std::string path)> onOpenRecent;

private:
    WelcomeContent* m_content;
};

} // namespace cutegit
