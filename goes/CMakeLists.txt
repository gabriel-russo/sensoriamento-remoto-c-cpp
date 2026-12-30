cmake_minimum_required(VERSION 3.20.0)

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

project(goes
        VERSION 0.1.0
        DESCRIPTION "Processamento de dados GOES com GDAL e netCDF"
        LANGUAGES C CXX
)

option(GOES_BUILD_APP "Compila o executavel goes" ON)
option(GOES_BUILD_TESTS "Compila os testes" OFF)

include(GNUInstallDirs)

## Dependencias externas -------------------------------------------------------
find_package(GDAL CONFIG)
find_package(netCDF CONFIG)

find_package(PkgConfig REQUIRED)
pkg_check_modules(NETCDF_CXX4 REQUIRED IMPORTED_TARGET netcdf-cxx4)

## Dependências estáticas -----------------------------------------------------
add_subdirectory(libs/SolTrack)

## Biblioteca principal --------------------------------------------------------
add_library(executable STATIC
        src/goes/goes.cpp
        src/utils/io.cpp
)

target_include_directories(executable
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/includes>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/libs>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(executable
        PUBLIC
        GDAL::GDAL
        netCDF::netcdf
        PkgConfig::NETCDF_CXX4
        SolTrack
)

target_compile_features(executable PUBLIC cxx_std_17)
target_compile_options(executable PRIVATE -Weverything -Wextra -std=c++17 -Wno-c++98-compat -Wno-unsafe-buffer-usage)

## Executavel ------------------------------------------------------------------
add_executable(goes src/main.cpp)
target_link_libraries(goes PRIVATE executable)
set_target_properties(goes PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

## Testes ----------------------------------------------------------------------
if (GOES_BUILD_TESTS)
    enable_testing()
    #    add_subdirectory(tests)
endif ()

## Instalacao ------------------------------------------------------------------
#install(TARGETS goes_core
#        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
#        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
#        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
#)
#
#install(DIRECTORY includes/goes
#        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
#        FILES_MATCHING
#        PATTERN "*.hpp"
#        PATTERN "*.hpp.in" EXCLUDE
#)
#
#install(FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/goes/version.hpp"
#        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/goes"
#)
