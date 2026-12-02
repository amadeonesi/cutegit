// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "appwindow.h"
#include "glyphs.h"

#include <cstdio>
#include <string>

#include "base/i18n.h"
#include "ui/application.h"

using namespace cutefish;

namespace {

struct Arguments
{
    std::string repository;
    bool welcomeOnly = false;
    bool quit = false;
};

int parseArguments(int argc, char** argv, Arguments& arguments)
{
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "-h" || argument == "--help" || argument == "-?") {
            std::printf("Usage: %s [options] [repository]\n"
                        "CuteGit, a native Git client for Cutefish\n\n"
                        "Options:\n"
                        "  -h, --help       Displays help on commandline options.\n"
                        "  -v, --version    Displays version information.\n"
                        "      --welcome    Opens the welcome screen instead of the last repository.\n",
                        argv[0]);
            arguments.quit = true;
            return 0;
        }
        if (argument == "-v" || argument == "--version") {
            std::printf("cutegit %s\n", CUTEGIT_VERSION);
            arguments.quit = true;
            return 0;
        }
        if (argument == "--welcome") {
            arguments.welcomeOnly = true;
            continue;
        }
        if (!argument.empty() && argument.front() == '-') {
            std::fprintf(stderr, "Unknown option '%s'.\n", argument.substr(argument.find_first_not_of('-')).c_str());
            arguments.quit = true;
            return 1;
        }
        if (!arguments.repository.empty()) {
            std::fprintf(stderr, "Give one repository path at most.\n");
            arguments.quit = true;
            return 1;
        }
        arguments.repository = argument;
    }
    return 0;
}

} // namespace

int main(int argc, char** argv)
{
    Arguments arguments;
    const int status = parseArguments(argc, argv, arguments);
    if (arguments.quit)
        return status;

    ui::Application app(argc, argv);
    app.setApplicationId("cutegit");
    i18n::setDomain("cutegit");
    cutegit::glyphs::registerGlyphs();

    cutegit::AppWindow window;
    window.start(arguments.repository, arguments.welcomeOnly);
    return app.run();
}
