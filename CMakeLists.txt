cmake_minimum_required(VERSION 3.16)

if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
  message(FATAL_ERROR "gpulite currently supports macOS only (Metal / IOKit).")
endif()

project(gpulite VERSION 0.1.0 LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 17)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# CONFIGURE_DEPENDS: re-scan when files are added, without re-running cmake by hand.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp" "src/*.mm")

add_executable(gpulite main.cpp ${SOURCES})

target_include_directories(gpulite PRIVATE src)

target_compile_options(gpulite PRIVATE
  -Wall -Wextra
  # Objective-C++ needs ARC, otherwise every Metal object/buffer is leaked
  # (the benchmark would leak ~540 MB per run).
  $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>
)

target_link_libraries(gpulite
  "-framework Metal"
  "-framework Foundation"
  "-framework IOKit"
  "-framework CoreFoundation"
)

install(TARGETS gpulite DESTINATION bin)
