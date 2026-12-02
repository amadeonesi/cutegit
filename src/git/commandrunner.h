// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cutefish::base {
class EventLoop;
class Process;
}

namespace cutegit {

struct CommandResult
{
    bool started = false;
    int exitCode = -1;
    bool crashed = false;
    std::string output;
    std::string error;

    bool ok() const { return started && !crashed && exitCode == 0; }
};

// Runs short programs for the window without blocking its event loop. Git is
// only ever launched with an argument vector; nothing is passed to a shell.
class CommandRunner
{
public:
    using Callback = std::function<void(CommandResult)>;

    explicit CommandRunner(cutefish::base::EventLoop* loop);
    ~CommandRunner();

    CommandRunner(const CommandRunner&) = delete;
    CommandRunner& operator=(const CommandRunner&) = delete;

    void run(std::string program, std::vector<std::string> arguments, std::string workingDirectory,
             std::vector<std::string> environment, Callback callback,
             std::function<void(std::string_view)> standardOutput = {},
             std::function<void(std::string_view)> standardError = {},
             std::string standardInput = {});
    CommandResult runSync(std::string program, std::vector<std::string> arguments, std::string workingDirectory,
                          std::vector<std::string> environment, int timeoutMs = 5000);

private:
    void collectFinished();

    cutefish::base::EventLoop* m_loop;
    std::vector<std::unique_ptr<cutefish::base::Process>> m_processes;
    bool m_inCallback = false;
};

} // namespace cutegit
