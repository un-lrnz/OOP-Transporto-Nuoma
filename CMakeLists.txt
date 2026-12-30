cmake_minimum_required(VERSION 3.16)
project(TransportoNuoma VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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
    add_executable(TransportoNuomaGUI WIN32 src/qt_main.cpp src/DuomenuBaze.cpp)
    target_link_libraries(TransportoNuomaGUI PRIVATE nuoma_core Qt6::Widgets Qt6::Network)
endif()
