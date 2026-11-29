cmake_minimum_required(VERSION 3.21)

project(BrowserCtrl VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "BrowserCtrl currently supports Windows only.")
endif()

if(NOT DEFINED CEF_ROOT)
  if(DEFINED ENV{CEF_ROOT})
    set(CEF_ROOT "$ENV{CEF_ROOT}")
  else()
    message(FATAL_ERROR
      "CEF_ROOT is not set. Configure with -DCEF_ROOT=<path-to-extracted-CEF-distribution>.")
  endif()
endif()

get_filename_component(CEF_ROOT "${CEF_ROOT}" ABSOLUTE)

if(NOT EXISTS "${CEF_ROOT}/CMakeLists.txt" OR
   NOT EXISTS "${CEF_ROOT}/include/cef_app.h" OR
   NOT EXISTS "${CEF_ROOT}/libcef_dll")
  message(FATAL_ERROR
    "CEF_ROOT does not look like a CEF binary distribution: ${CEF_ROOT}")
endif()

# CEF's own CMake project defines the libcef_dll_wrapper target.
add_subdirectory("${CEF_ROOT}" "${CMAKE_BINARY_DIR}/cef")

add_executable(BrowserCtrl WIN32
  src/main.cpp
  src/client_app.cpp
  src/client_handler.cpp
)

target_compile_features(BrowserCtrl PRIVATE cxx_std_17)
target_compile_definitions(BrowserCtrl PRIVATE
  UNICODE
  _UNICODE
  NOMINMAX
  WIN32_LEAN_AND_MEAN
)

target_include_directories(BrowserCtrl PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CEF_ROOT}"
)

target_link_libraries(BrowserCtrl PRIVATE
  libcef
  libcef_dll_wrapper
  comctl32
)

# CEF distributions expose these variables through their CMake project.
if(DEFINED CEF_STANDARD_LIBS)
  target_link_libraries(BrowserCtrl PRIVATE ${CEF_STANDARD_LIBS})
endif()

if(MSVC)
  target_compile_options(BrowserCtrl PRIVATE /W4 /permissive-)
endif()
