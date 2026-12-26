set(APP_NAME ${PROJECT_NAME})
set(APP_VERSION ${PROJECT_VERSION})

execute_process(
  COMMAND git log -1 --format=%h
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE BUILD_NUMBER
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

configure_file(versionconfig.h.in versionconfig.h)
file(WRITE "${CMAKE_BINARY_DIR}/package-version.txt" "${APP_VERSION}")
file(WRITE "${CMAKE_BINARY_DIR}/build-label.txt" "${APP_VERSION}-qt${Qt6_VERSION}-${BUILD_NUMBER}")
include_directories(${CMAKE_CURRENT_BINARY_DIR})

find_package(Qt6 REQUIRED COMPONENTS
    Core Concurrent Core5Compat Widgets OpenGL OpenGLWidgets SerialPort
    LinguistTools Network WebSockets Help Multimedia
)

file(GLOB_RECURSE SRC_FILES *.cpp)
list(REMOVE_ITEM SRC_FILES "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
file(GLOB TS_FILES translations/*.ts)
file(GLOB UI_FILES *.ui)

qt_add_resources(RSC_FILES shaders.qrc images.qrc fonts.qrc styles.qrc)
qt_add_translation(QM_FILES ${TS_FILES})

if(WIN32)
    add_executable(candle WIN32 ${SRC_FILES} main.cpp ${RSC_FILES} ${QM_FILES} icon.rc)
    set_target_properties(candle PROPERTIES WIN32_EXECUTABLE ON)
    add_executable(candle-cli ${SRC_FILES} main.cpp ${RSC_FILES} ${QM_FILES})
    target_compile_definitions(candle-cli PRIVATE CANDLE_CONSOLE)
elseif(APPLE)
    set(APP_ICON_MACOS "${CMAKE_SOURCE_DIR}/src/candle/images/candle.icns")
    set_source_files_properties(${APP_ICON_MACOS} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    add_executable(candle ${SRC_FILES} main.cpp ${RSC_FILES} ${QM_FILES} ${APP_ICON_MACOS} icon.rc)
    set_target_properties(candle PROPERTIES
        INSTALL_RPATH "@executable_path/../Frameworks"
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "Candle"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/deploy/mac/Info.plist.in"
    )
elseif(UNIX)
    add_executable(candle ${SRC_FILES} main.cpp ${RSC_FILES} ${QM_FILES} icon.rc)
    set_target_properties(candle PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
endif()

set(CANDLE_TARGETS candle)
if(WIN32)
    list(APPEND CANDLE_TARGETS candle-cli)
endif()
foreach(target IN LISTS CANDLE_TARGETS)
    target_include_directories(${target} PRIVATE . ../customwidgets)
    target_compile_definitions(${target} PRIVATE _USE_MATH_DEFINES QT_NO_DEBUG)
    target_link_libraries(${target} PRIVATE
        customwidgets Qt6::Core Qt6::Concurrent Qt6::Core5Compat Qt6::Widgets
        Qt6::OpenGL Qt6::OpenGLWidgets Qt6::SerialPort Qt6::Network
        Qt6::WebSockets Qt6::Help Qt6::Multimedia
    )
endforeach()

# Main executable
if(APPLE)
    install(TARGETS candle BUNDLE DESTINATION .)
else()
    install(TARGETS candle RUNTIME DESTINATION .)
    if(WIN32)
        install(TARGETS candle-cli RUNTIME DESTINATION .)
    endif()
endif()

# Translations
if(APPLE)
    set(TRANSLATIONS_DESTINATION "Candle.app/Contents/MacOS/translations")
else()
    set(TRANSLATIONS_DESTINATION "translations")
endif()

install(FILES ${QM_FILES} DESTINATION ${TRANSLATIONS_DESTINATION})

# Base translations
get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
get_filename_component(QT_BIN_DIR "${QT_QMAKE_EXECUTABLE}" DIRECTORY)
set(QT_HELPGENERATOR_EXECUTABLE "${QT_BIN_DIR}/qhelpgenerator${CMAKE_EXECUTABLE_SUFFIX}")
execute_process(
    COMMAND "${QT_QMAKE_EXECUTABLE}" -query QT_INSTALL_TRANSLATIONS
    OUTPUT_VARIABLE QT_TRANSLATIONS_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

set(QT_LANGUAGES ru es fr pt zh_CN)

foreach(LANG ${QT_LANGUAGES})
    set(QT_TRANSLATION_FILE_BASE "${QT_TRANSLATIONS_DIR}/qtbase_${LANG}.qm")
    if(EXISTS "${QT_TRANSLATION_FILE_BASE}")
        install(
            FILES "${QT_TRANSLATION_FILE_BASE}"
            DESTINATION ${TRANSLATIONS_DESTINATION}
        )
    endif()
    set(QT_TRANSLATION_FILE_HELP "${QT_TRANSLATIONS_DIR}/qt_help_${LANG}.qm")
    if(EXISTS "${QT_TRANSLATION_FILE_HELP}")
        install(
            FILES "${QT_TRANSLATION_FILE_HELP}"
            DESTINATION ${TRANSLATIONS_DESTINATION}
        )
    endif()    
endforeach()

if(APPLE)
    set(GENERAL_DESTINATION "Candle.app/Contents/MacOS")
else()
    set(GENERAL_DESTINATION ".")
endif()

# Manual targets
# Translations
add_custom_target(
    lupdate
    COMMAND $<TARGET_FILE:Qt6::lupdate>
        ${SRC_FILES} ${UI_FILES}
        -locations none
        -no-obsolete
        -ts ${TS_FILES}
    VERBATIM
)

# Docs
add_custom_target(
    docs
    COMMAND "${QT_HELPGENERATOR_EXECUTABLE}"
        ${CMAKE_SOURCE_DIR}/help/candle.qhcp
        -o ${CMAKE_SOURCE_DIR}/help/candle.qhc
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    VERBATIM
)

# Install
# License
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE DESTINATION ${GENERAL_DESTINATION})

# Documentation
install(DIRECTORY ${CMAKE_SOURCE_DIR}/help DESTINATION ${GENERAL_DESTINATION} FILES_MATCHING PATTERN *.qch PATTERN *.qhc)
 
# Shared libraries
if(UNIX AND NOT APPLE)
    qt_generate_deploy_app_script(TARGET candle OUTPUT_SCRIPT deploy_script)
    install(SCRIPT ${deploy_script})
endif()
if(WIN32)
    install(CODE "
        execute_process(
            COMMAND \"${QT_BIN_DIR}/windeployqt.exe\" --release
                \"\${CMAKE_INSTALL_PREFIX}/candle.exe\"
            COMMAND_ERROR_IS_FATAL ANY
        )
    ")
endif()

# Plugins
if(APPLE)
    get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    execute_process(
        COMMAND ${QT_QMAKE_EXECUTABLE} -query QT_INSTALL_PLUGINS
        OUTPUT_VARIABLE QT_PLUGINS_DIR
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    install(DIRECTORY ${QT_PLUGINS_DIR}/sqldrivers
        DESTINATION Candle.app/Contents/PlugIns
        FILES_MATCHING PATTERN "*.dylib"
    )

    install(DIRECTORY "${QT_PLUGINS_DIR}/multimedia/"
        DESTINATION Candle.app/Contents/PlugIns/multimedia
        FILES_MATCHING PATTERN "*.dylib"
    )

    find_library(SQLITE3_LIB sqlite3)
    if(SQLITE3_LIB)
        install(FILES ${SQLITE3_LIB} DESTINATION Candle.app/Contents/Frameworks)
    endif()
endif()
