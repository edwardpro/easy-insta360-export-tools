# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)
project(xInstaEasyExport VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core Gui Quick QuickControls2 Multimedia Sql Widgets LinguistTools Test)
qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

set(CORE_SOURCES
    src/core/ProtobufWire.h
    src/core/MediaModel.h
    src/core/CardIndexReader.h src/core/CardIndexReader.cpp
    src/core/Scanner.h src/core/Scanner.cpp
    src/core/Grouper.h src/core/Grouper.cpp
    src/core/VirtualTimeline.h
    src/core/ProbeService.h src/core/ProbeService.cpp
    src/core/VolumeWatcher.h src/core/VolumeWatcher.cpp
    src/core/LibraryController.h src/core/LibraryController.cpp
    src/core/RecordingListModel.h src/core/RecordingListModel.cpp
    src/core/AppSettings.h src/core/AppSettings.cpp
    src/core/TaskManager.h src/core/TaskManager.cpp
    src/playback/PlaybackController.h src/playback/PlaybackController.cpp
    src/export/ExportEngine.h src/export/ExportEngine.cpp
)

qt_add_executable(xInstaEasyExport src/main.cpp ${CORE_SOURCES})

set(MAC_STYLE_FILES
    src/style/Mac/qmldir
    src/style/Mac/Button.qml
    src/style/Mac/ComboBox.qml
    src/style/Mac/TextField.qml
    src/style/Mac/TextArea.qml
    src/style/Mac/CheckBox.qml
    src/style/Mac/Switch.qml
    src/style/Mac/Slider.qml
    src/style/Mac/ProgressBar.qml
    src/style/Mac/ScrollBar.qml
    src/style/Mac/Menu.qml
    src/style/Mac/MenuItem.qml
    src/style/Mac/Dialog.qml
    src/style/Mac/ToolBar.qml
    src/style/Mac/SpinBox.qml
    src/style/Mac/Frame.qml
    src/style/Mac/GroupBox.qml
    src/style/Mac/ToolSeparator.qml
)
qt_add_resources(xInstaEasyExport "macstyle" PREFIX "/styles" BASE src/style FILES ${MAC_STYLE_FILES})

set_source_files_properties(src/ui/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(xInstaEasyExport
    URI InstaImport
    VERSION 1.0
    QML_FILES
        src/ui/Main.qml
        src/ui/Theme.qml
        src/ui/GroupList.qml
        src/ui/PlayerPane.qml
        src/ui/TimelineBar.qml
        src/ui/ExportDialog.qml
        src/ui/SettingsDialog.qml
        src/ui/TaskDrawer.qml
)

qt_add_translations(xInstaEasyExport
    TS_FILES
        translations/app_en.ts
        translations/app_fr.ts
        translations/app_zh_CN.ts
        translations/app_ja.ts
        translations/app_zh_TW.ts
)

target_include_directories(xInstaEasyExport PRIVATE src)
target_link_libraries(xInstaEasyExport PRIVATE
    Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Sql Qt6::Widgets)

if(APPLE)
    set_source_files_properties(packaging/AppIcon.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources)
    target_sources(xInstaEasyExport PRIVATE packaging/AppIcon.icns)
    set_target_properties(xInstaEasyExport PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "xInstaEasyExport"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.xinsta.easyexport"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE "AppIcon.icns"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/Info.plist.in"
    )
elseif(WIN32)
    target_sources(xInstaEasyExport PRIVATE packaging/appicon.rc)
    set_target_properties(xInstaEasyExport PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Linux / generic install rules (used by AppImage & distro packaging)
include(GNUInstallDirs)
install(TARGETS xInstaEasyExport
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE DESTINATION .)
if(UNIX AND NOT APPLE)
    install(FILES packaging/xInstaEasyExport.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/AppIcon.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps
            RENAME xInstaEasyExport.png)
endif()

# ---- unit tests (core only, no GUI) ----
enable_testing()
qt_add_executable(tst_core
    tests/tst_core.cpp
    src/core/MediaModel.h
    src/core/CardIndexReader.cpp
    src/core/Scanner.cpp
    src/core/Grouper.cpp
    src/core/ProbeService.cpp
    src/export/ExportEngine.cpp
    src/core/AppSettings.cpp
)
target_include_directories(tst_core PRIVATE src)
target_link_libraries(tst_core PRIVATE Qt6::Core Qt6::Test Qt6::Multimedia Qt6::Sql)
add_test(NAME tst_core COMMAND tst_core)

# manual headless playback check (needs a real media file argument)
qt_add_executable(tst_playback tests/tst_playback.cpp
    src/core/MediaModel.h src/playback/PlaybackController.h src/playback/PlaybackController.cpp)
target_include_directories(tst_playback PRIVATE src)
target_link_libraries(tst_playback PRIVATE Qt6::Core Qt6::Gui Qt6::Multimedia)

qt_add_executable(tst_gapless tests/tst_gapless.cpp
    src/core/MediaModel.h src/playback/PlaybackController.h src/playback/PlaybackController.cpp)
target_include_directories(tst_gapless PRIVATE src)
target_link_libraries(tst_gapless PRIVATE Qt6::Core Qt6::Gui Qt6::Multimedia)

qt_add_executable(tst_export tests/tst_export.cpp
    src/core/MediaModel.h src/export/ExportEngine.h src/export/ExportEngine.cpp
    src/core/Scanner.h src/core/Scanner.cpp src/core/ProbeService.h src/core/ProbeService.cpp)
target_include_directories(tst_export PRIVATE src)
target_link_libraries(tst_export PRIVATE Qt6::Core Qt6::Multimedia)

qt_add_executable(tst_delete tests/tst_delete.cpp
    src/core/MediaModel.h
    src/core/LibraryController.h src/core/LibraryController.cpp
    src/core/RecordingListModel.h src/core/RecordingListModel.cpp
    src/core/CardIndexReader.h src/core/CardIndexReader.cpp
    src/core/Scanner.h src/core/Scanner.cpp
    src/core/Grouper.h src/core/Grouper.cpp
    src/core/ProbeService.h src/core/ProbeService.cpp
    src/core/VolumeWatcher.h src/core/VolumeWatcher.cpp
    src/core/AppSettings.h src/core/AppSettings.cpp)
target_include_directories(tst_delete PRIVATE src)
target_link_libraries(tst_delete PRIVATE Qt6::Core Qt6::Sql)

# drives the real QML delete flow end-to-end (menu -> dialog -> delete -> refresh)
qt_add_executable(tst_qml_flow tests/tst_qml_flow.cpp ${CORE_SOURCES})
qt_add_resources(tst_qml_flow "macstyle_test" PREFIX "/styles" BASE src/style FILES ${MAC_STYLE_FILES})
target_include_directories(tst_qml_flow PRIVATE src)
target_link_libraries(tst_qml_flow PRIVATE
    Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Sql Qt6::Widgets Qt6::Test)
set_target_properties(tst_qml_flow PROPERTIES
    QT_QML_MODULE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/InstaImportTest")
qt_add_qml_module(tst_qml_flow
    URI InstaImportTest
    VERSION 1.0
    QML_FILES
        src/ui/Main.qml
        src/ui/Theme.qml
        src/ui/GroupList.qml
        src/ui/PlayerPane.qml
        src/ui/TimelineBar.qml
        src/ui/ExportDialog.qml
        src/ui/SettingsDialog.qml
        src/ui/TaskDrawer.qml
)
set_source_files_properties(src/ui/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# UI screenshot capture tool (demo media + grabWindow, no screen-recording permission)
qt_add_executable(tst_screenshots tests/tst_screenshots.cpp ${CORE_SOURCES})
qt_add_resources(tst_screenshots "macstyle_shots" PREFIX "/styles" BASE src/style FILES ${MAC_STYLE_FILES})
target_include_directories(tst_screenshots PRIVATE src)
target_link_libraries(tst_screenshots PRIVATE
    Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Sql Qt6::Widgets Qt6::Test)
set_target_properties(tst_screenshots PROPERTIES
    QT_QML_MODULE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/InstaImportShot")
qt_add_qml_module(tst_screenshots
    URI InstaImportShot
    VERSION 1.0
    QML_FILES
        src/ui/Main.qml
        src/ui/Theme.qml
        src/ui/GroupList.qml
        src/ui/PlayerPane.qml
        src/ui/TimelineBar.qml
        src/ui/ExportDialog.qml
        src/ui/SettingsDialog.qml
        src/ui/TaskDrawer.qml
)