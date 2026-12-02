// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "git/commandrunner.h"

#include <algorithm>
#include <chrono>
#include <utility>

#include "base/process.h"

#include <unistd.h>

using cutefish::base::Process;

namespace cutegit {

namespace {

// Process replaces the child's environment with the entries given to it, so
// carry the inherited environment and let the explicit entries override it.
std::vector<std::string> mergedEnvironment(const std::vector<std::string>& overrides)
{
    if (overrides.empty())
        return {};
    const auto keyOf = [](std::string_view entry) {
        const size_t equals = entry.find('=');
        return equals == std::string_view::npos ? entry : entry.substr(0, equals);
    };
    std::vector<std::string> merged;
    for (char** entry = environ; entry && *entry; ++entry) {
        const std::string_view value(*entry);
        const std::string_view key = keyOf(value);
        const bool overridden = std::any_of(overrides.begin(), overrides.end(),
                                            [&key, &keyOf](const std::string& candidate) {
                                                return keyOf(candidate) == key;
                                            });
        if (!overridden)
            merged.emplace_back(value);
    }
    merged.insert(merged.end(), overrides.begin(), overrides.end());
    return merged;
}

} // namespace

CommandRunner::CommandRunner(cutefish::base::EventLoop* loop)
    : m_loop(loop)
{
}

CommandRunner::~CommandRunner() = default;

void CommandRunner::collectFinished()
{
    auto finished = std::remove_if(m_processes.begin(), m_processes.end(),
                                   [](const std::unique_ptr<Process>& process) { return !process->isRunning(); });
    m_processes.erase(finished, m_processes.end());
}

void CommandRunner::run(std::string program, std::vector<std::string> arguments, std::string workingDirectory,
                        std::vector<std::string> environment, Callback callback,
                        std::function<void(std::string_view)> standardOutput,
                        std::function<void(std::string_view)> standardError,
                        std::string standardInput)
{
    if (!m_inCallback)
        collectFinished();
    auto process = std::make_unique<Process>(m_loop);
    Process* raw = process.get();
    raw->setWorkingDirectory(std::move(workingDirectory));
    if (!environment.empty())
        raw->setEnvironment(mergedEnvironment(environment));
    if (!standardInput.empty())
        raw->setStandardInput(std::move(standardInput));
    raw->onStandardOutput = std::move(standardOutput);
    raw->onStandardError = std::move(standardError);
    raw->onFinished = [this, raw, callback](int exitCode, bool crashed) {
        CommandResult result;
        result.started = true;
        result.exitCode = exitCode;
        result.crashed = crashed;
        result.output = raw->standardOutput();
        result.error = raw->standardError();
        m_inCallback = true;
        if (callback)
            callback(std::move(result));
        m_inCallback = false;
    };

    if (!raw->start(program, arguments)) {
        CommandResult result;
        result.error = "Could not start " + program + ".";
        m_processes.push_back(std::move(process));
        if (callback)
            callback(std::move(result));
        return;
    }
    m_processes.push_back(std::move(process));
}

CommandResult CommandRunner::runSync(std::string program, std::vector<std::string> arguments,
                                     std::string workingDirectory, std::vector<std::string> environment,
                                     int timeoutMs)
{
    Process process(m_loop);
    process.setWorkingDirectory(std::move(workingDirectory));
    if (!environment.empty())
        process.setEnvironment(mergedEnvironment(environment));
    CommandResult result;
    process.onFinished = [&result](int exitCode, bool crashed) {
        result.exitCode = exitCode;
        result.crashed = crashed;
    };
    if (!process.start(program, arguments)) {
        result.error = "Could not start " + program + ".";
        return result;
    }
    result.started = true;
    if (!process.waitForFinished(std::chrono::milliseconds(timeoutMs))) {
        process.terminate();
        process.waitForFinished(std::chrono::milliseconds(1000));
        result.error = "The command did not finish.";
        result.exitCode = -1;
        return result;
    }
    result.output = process.standardOutput();
    result.error = process.standardError();
    return result;
}

} // namespace cutegit
