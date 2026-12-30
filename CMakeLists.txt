cmake_minimum_required(VERSION 3.16)
project(TransportoNuoma VERSION 0.2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(nuoma_core
    src/Transportas.cpp
    src/Automobilis.cpp
    src/Elektromobilis.cpp
    src/Motociklas.cpp
    src/Dviratis.cpp
    src/Rezervacija.cpp
)
target_include_directories(nuoma_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_executable(TransportoNuoma src/main.cpp)
target_link_libraries(TransportoNuoma PRIVATE nuoma_core)
enable_testing()
add_executable(test_model tests/test_model.cpp)
target_link_libraries(test_model PRIVATE nuoma_core)
add_test(NAME modelio_testai COMMAND test_model)

option(NUOMA_QT "Kompiliuoti grafini langa" OFF)
if(NUOMA_QT)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
    set(CMAKE_AUTORCC ON)
    add_executable(TransportoNuomaGUI WIN32 src/qt_main.cpp src/DuomenuBaze.cpp
        src/NuomosSistema.cpp src/PagrindinisLangas.cpp resources/resources.qrc)
    target_link_libraries(TransportoNuomaGUI PRIVATE nuoma_core Qt6::Widgets Qt6::Network)
    add_test(NAME qt_lango_testas COMMAND TransportoNuomaGUI --self-test)
    set_tests_properties(qt_lango_testas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_executable(test_gui tests/test_gui.cpp src/PagrindinisLangas.cpp src/NuomosSistema.cpp resources/resources.qrc)
    target_link_libraries(test_gui PRIVATE nuoma_core Qt6::Widgets Qt6::Network)
    add_test(NAME navigacija COMMAND test_gui)
    add_test(NAME navigacija_mazas COMMAND test_gui mazas)
    set_tests_properties(navigacija PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    set_tests_properties(navigacija_mazas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1.25")
endif()
