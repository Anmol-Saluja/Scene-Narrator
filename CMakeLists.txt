cmake_minimum_required(VERSION 3.21)
project(SceneNarrator VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Network Quick Multimedia Test)

# Core library: everything except main(), so tests link the same code the app uses.
add_library(narrator_core STATIC
    src/sceneparser.h src/sceneparser.cpp
    src/scenemodel.h src/scenemodel.cpp
    src/sseparser.h src/sseparser.cpp
    src/aiclient.h src/aiclient.cpp
    src/ttsclient.h src/ttsclient.cpp
    src/appsettings.h src/appsettings.cpp
)
target_include_directories(narrator_core PUBLIC src)
target_link_libraries(narrator_core PUBLIC Qt6::Core Qt6::Network Qt6::Multimedia Qt6::Gui)

qt_add_executable(scene-narrator src/main.cpp)
qt_add_qml_module(scene-narrator
    URI SceneNarrator
    VERSION 1.0
    QML_FILES qml/Main.qml
)
target_link_libraries(scene-narrator PRIVATE narrator_core Qt6::Quick)
set_target_properties(scene-narrator PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)

enable_testing()
foreach(t sceneparser sseparser aiclient)
    add_executable(tst_${t} tests/tst_${t}.cpp)
    target_link_libraries(tst_${t} PRIVATE narrator_core Qt6::Test)
    add_test(NAME ${t} COMMAND tst_${t})
endforeach()
