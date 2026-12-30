project(SolarPosition LANGUAGES C)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(
        SolTrack_repository
        GIT_REPOSITORY https://github.com/MarcvdSluys/SolTrack.git
        GIT_TAG master
)

FetchContent_GetProperties(SolTrack_repository)

if (NOT SolTrack_repository_POPULATED)
    FetchContent_Populate(SolTrack_repository)
endif ()

add_library(
        SolTrack STATIC
        "${soltrack_repository_SOURCE_DIR}/SolTrack.c"
        "${soltrack_repository_SOURCE_DIR}/SolTrack_RiseSet.c"
)

target_include_directories(
        SolTrack PUBLIC
        ${soltrack_repository_SOURCE_DIR}
)

set_target_properties(SolTrack PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_options(SolTrack PRIVATE -Wall -Wextra -Wnon-gcc)
