cmake_minimum_required(VERSION 3.16)
project(PrintMasina VERSION 1.1.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets PrintSupport Pdf PdfWidgets Network LinguistTools)

qt_add_executable(PrintMasina
    main.cpp
    apptranslations.cpp apptranslations.h
    mainwindow.cpp mainwindow.h mainwindow.ui
    printprogressdialog.cpp printprogressdialog.h
    pdfprinter.cpp pdfprinter.h
    settingsmanager.cpp settingsmanager.h
    platformintegration.cpp platformintegration.h
    singleinstance.cpp singleinstance.h
    resources.qrc
)

target_compile_definitions(PrintMasina PRIVATE PRINTMASINA_VERSION="${PROJECT_VERSION}")
target_link_libraries(PrintMasina PRIVATE Qt6::Widgets Qt6::PrintSupport Qt6::Pdf Qt6::PdfWidgets Qt6::Network)

if(MSVC)
    target_compile_options(PrintMasina PRIVATE /utf-8)
endif()

if(WIN32)
    enable_language(RC)
    target_sources(PrintMasina PRIVATE app.rc windowsshell.cpp windowsshell.h)
    target_link_libraries(PrintMasina PRIVATE shell32 ole32 uuid)
endif()

set_target_properties(PrintMasina PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER org.mywire.runon.PrintMasina
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS PrintMasina BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
    install(FILES packaging/org.mywire.runon.PrintMasina.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/printmasina.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
endif()

file(GLOB TS_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/i18n/PrintMasina_*.ts"
)
if(TS_FILES)
    qt_add_translation(translation_catalogs ${TS_FILES})
    qt_add_resources(PrintMasina translations
        PREFIX "/i18n"
        BASE "${CMAKE_CURRENT_BINARY_DIR}"
        FILES ${translation_catalogs}
    )
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/printmasina")
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME printmasina)
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Batch PDF printing")
    set(CPACK_PACKAGE_CONTACT "PrintMašina maintainers")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "cups-client, qt6-translations-l10n")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    include(CPack)
endif()
