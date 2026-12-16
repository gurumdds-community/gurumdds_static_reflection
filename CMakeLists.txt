cmake_minimum_required(VERSION 3.30)
project(gurumdds_static_reflection LANGUAGES CXX)

find_path(GURUMDDS_INCLUDE_DIR NAMES gurumdds/dds.h REQUIRED)
find_library(GURUMDDS_LIBRARY NAMES gurumdds REQUIRED)

add_library(gurumdds_static_reflection STATIC)
set_target_properties(gurumdds_static_reflection PROPERTIES
    CXX_EXTENSIONS OFF
)
target_compile_features(gurumdds_static_reflection PUBLIC cxx_std_26)
target_compile_options(gurumdds_static_reflection PUBLIC
    $<$<CXX_COMPILER_ID:GNU>:-freflection>
)
target_include_directories(gurumdds_static_reflection PRIVATE "${GURUMDDS_INCLUDE_DIR}")
target_link_libraries(gurumdds_static_reflection PUBLIC "${GURUMDDS_LIBRARY}")

target_sources(gurumdds_static_reflection PUBLIC
    FILE_SET CXX_MODULES
    FILES src/primitive.cppm
)
