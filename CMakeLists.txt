cmake_minimum_required(VERSION 4.4)
project(madjson)

set(CMAKE_CXX_STANDARD 20)

add_library(madjson STATIC src/madjson.cpp
        src/tokenizer.cpp
        src/tokenizer.hpp
        src/json_nodes.cpp
        include/json_nodes.hpp
        src/parser.cpp
        src/parser.hpp)

target_include_directories(madjson PUBLIC include)

install(TARGETS madjson ARCHIVE DESTINATION lib)
install(FILES include/madjson.h DESTINATION include)

get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(MINGW_ROOT_DIR "${MINGW_BIN_DIR}" DIRECTORY)

add_custom_command(TARGET madjson POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:madjson>" "${MINGW_ROOT_DIR}/lib/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/include/madjson.h" "${MINGW_ROOT_DIR}/include/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/include/json_nodes.hpp" "${MINGW_ROOT_DIR}/include/"
        COMMENT "Installing madjson to ${MINGW_ROOT_DIR}")

target_include_directories(madjson PRIVATE src)