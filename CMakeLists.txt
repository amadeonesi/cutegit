# SPDX-FileCopyrightText: 2026 Amadeo Nesi
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22)

project(cutegit VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

find_package(CutefishToolkit REQUIRED)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(CUTEFISH_WEBKIT QUIET IMPORTED_TARGET cutefish-webkit)
endif()

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/appwindow.cpp
    src/config.cpp
    src/glyphs.cpp
    src/dialogs/dialogs.cpp
    src/git/commandrunner.cpp
    src/git/gitservice.cpp
    src/github/githubclient.cpp
    src/views/changerow.cpp
    src/views/githubpanel.cpp
    src/views/changespage.cpp
    src/views/commitrow.cpp
    src/views/diffpanel.cpp
    src/views/diffview.cpp
    src/views/historypage.cpp
    src/views/repositoryview.cpp
    src/views/welcomeview.cpp
    src/widgets/actionbutton.cpp
    src/widgets/colors.cpp
    src/widgets/emptystate.cpp
    src/widgets/panel.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE src)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    CUTEGIT_VERSION="${PROJECT_VERSION}"
    CUTEGIT_ICON_PATH="${CMAKE_CURRENT_SOURCE_DIR}/icons/cutegit-256.png"
)
target_link_libraries(${PROJECT_NAME} PRIVATE Cutefish::Toolkit)
if(CUTEFISH_WEBKIT_FOUND)
    target_compile_definitions(${PROJECT_NAME} PRIVATE CUTEGIT_HAVE_WEBKIT=1)
    target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::CUTEFISH_WEBKIT)
endif()

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES cutegit.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES CuteGit2.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/1024x1024/apps RENAME cutegit.png)
foreach(size 16 24 32 48 64 128 256 512)
    install(FILES icons/cutegit-${size}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
            RENAME cutegit.png)
endforeach()
