set(CMAKE_BUILD_TYPE Release)

set(SRC_FILES
        src/SolTrack.c
)

project(SolTrack C)

add_library(SolTrack STATIC ${SRC_FILES})

target_include_directories(SolTrack PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_compile_options(SolTrack PRIVATE -pipe -funroll-all-loops)

# math.h
target_link_libraries(SolTrack PRIVATE m)
