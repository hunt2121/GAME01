cmake_minimum_required(VERSION 3.24)
project(GAME01 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# SDL3: вікно, дотики, графіка, звук. Версія зафіксована.
find_package(SDL3 3.4 CONFIG QUIET)
if(NOT SDL3_FOUND)
  include(FetchContent)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG release-3.4.22 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(SDL3)
endif()

set(GAME_SRC
  src/engine/gfx.cpp src/engine/sheet.cpp src/engine/ui.cpp src/engine/audio.cpp
  src/game/settings.cpp src/game/world.cpp src/game/game.cpp src/game/screens.cpp
  src/platform/sdl_common.cpp)

if(IOS)
  file(GLOB_RECURSE ASSET_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/assets/*)
  add_executable(GAME01 MACOSX_BUNDLE ${GAME_SRC} src/platform/main_ios.mm ios/Assets.xcassets ios/PrivacyInfo.xcprivacy ${ASSET_FILES})
  foreach(f ${ASSET_FILES})
    get_filename_component(d ${f} DIRECTORY)
    set_source_files_properties(${f} PROPERTIES MACOSX_PACKAGE_LOCATION ${d})
  endforeach()
  set_source_files_properties(ios/Assets.xcassets ios/PrivacyInfo.xcprivacy PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_source_files_properties(src/platform/main_ios.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
  target_link_libraries(GAME01 PRIVATE SDL3::SDL3-static "-framework UIKit" "-framework QuartzCore" "-framework Foundation")
  set_target_properties(GAME01 PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/ios/Info.plist
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER com.hunt2121.game01
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
    XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon
    XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
    XCODE_ATTRIBUTE_LLVM_LTO[variant=Release] YES_THIN
    XCODE_ATTRIBUTE_GCC_OPTIMIZATION_LEVEL[variant=Release] 3)
else()
  # на комп'ютері лише перевірка: сценарій і знімки екрана
  add_executable(gametest ${GAME_SRC} src/platform/main_test.cpp)
  target_link_libraries(gametest PRIVATE SDL3::SDL3-static)
  target_compile_options(gametest PRIVATE -Wall -Wextra)
  add_custom_command(TARGET gametest POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:gametest>/assets)
endif()
