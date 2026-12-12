# -*- shell-script -*- make up a mode for emacs

# To use cmake:
#
# cmake .
# make

cmake_minimum_required(VERSION 3.25)
set(CMAKE_POLICY_VERSION_MINIMUM "3.5")
project (
  libais
  DESCRIPTION "A library for parsing Automatic Identification System messages."
  LANGUAGES CXX
  VERSION 0.17
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_ASAN "Enable AddressSanitizer (ASan)" OFF)
if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address -g -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

include(CTest)
if(BUILD_TESTING)
    if(MSVC)
        # The vendored gtest uses std::tr1::tuple, which MSVC only provides in C++17 and later on request.
        add_compile_definitions(_HAS_TR1_NAMESPACE=1 _SILENCE_TR1_NAMESPACE_DEPRECATION_WARNING)
    else()
        add_compile_options(-Wno-deprecated-copy)
    endif()
    add_subdirectory(third_party/gmock)
endif()

# include_directories("${PROJECT_BINARY_DIR}/src/libais")

add_subdirectory(src)

