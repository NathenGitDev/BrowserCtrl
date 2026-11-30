cmake_minimum_required(VERSION 3.21)

project(BrowserCtrl VERSION 0.3.0 LANGUAGES CXX)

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

# The official CEF binary distribution supplies this project and wrapper target.
add_subdirectory("${CEF_ROOT}" "${CMAKE_BINARY_DIR}/cef")

add_executable(BrowserCtrl WIN32
  src/main.cpp
  src/gui/browser_window.cpp
  src/gui/address_utils.cpp
  src/gui/list_view_utils.cpp
  src/gui/password_manager_window.cpp
  src/gui/settings_window.cpp
  src/gui/ui_theme.cpp
  src/client_app.cpp
  src/client_handler.cpp
  src/adblock/adblocker.cpp
  src/adblock/adblock_store.cpp
  src/adblock/adblock_rules.cpp
  src/profile/browser_store.cpp
  src/profile/profile_paths.cpp
  src/passwords/password_vault.cpp
  src/passwords/password_generator.cpp
  src/settings/browser_settings.cpp
  src/settings/settings_validation.cpp
  src/privacy/privacy_context.cpp
  src/privacy/privacy_policy.cpp
  src/extensions/extension_manager.cpp
  src/extensions/extension_validation.cpp
  src/engine/browser_layout.cpp
  src/engine/browser_window_config.cpp
  src/tabs/vertical_tabs.cpp
  src/tabs/vertical_tabs_model.cpp
  src/vpn/system_vpn.cpp
  src/vpn/windows_vpn_provider.cpp
)

set_target_properties(BrowserCtrl PROPERTIES OUTPUT_NAME "Northstar")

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
  dwmapi
  uxtheme
  shlwapi
  rpcrt4
  shell32
  ole32
  rasapi32
  rasdlg
  crypt32
  bcrypt
)

if(DEFINED CEF_STANDARD_LIBS)
  target_link_libraries(BrowserCtrl PRIVATE ${CEF_STANDARD_LIBS})
endif()

if(MSVC)
  target_compile_options(BrowserCtrl PRIVATE /W4 /permissive-)
endif()

# Stage the matching CEF runtime and shared resources beside the executable.
add_custom_command(TARGET BrowserCtrl POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_directory
          "${CEF_ROOT}/$<IF:$<CONFIG:Debug>,Debug,Release>"
          "$<TARGET_FILE_DIR:BrowserCtrl>"
  COMMAND "${CMAKE_COMMAND}" -E copy_directory
          "${CEF_ROOT}/Resources"
          "$<TARGET_FILE_DIR:BrowserCtrl>"
  VERBATIM
)

set_property(TARGET BrowserCtrl PROPERTY
  VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:BrowserCtrl>")
