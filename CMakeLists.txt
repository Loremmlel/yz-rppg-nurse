cmake_minimum_required(VERSION 4.1)
project(nurse)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)


find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Network
        WebSockets
        REQUIRED)

file(GLOB_RECURSE SRC_FILES
        "src/*.cpp"
        "src/*.h"
)
set(RESOURCES "resources/resources.qrc")

add_executable(nurse ${SRC_FILES} ${RESOURCES})
target_link_libraries(nurse
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Network
        Qt::WebSockets
)

if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(QT_INSTALL_PATH "${CMAKE_PREFIX_PATH}")
    if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
        set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
            set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        endif ()
    endif ()

    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_INSTALL_PATH}/bin")
    if (WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --no-opengl-sw
                --no-translations
                "$<TARGET_FILE:${PROJECT_NAME}>"
                COMMENT "Running windeployqt to copy dependencies..."
        )
    else ()
        message(WARNING "windeployqt not found, skipping deployment step.")
    endif ()
endif ()
