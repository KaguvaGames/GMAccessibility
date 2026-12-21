set(SRC_DIR ${CMAKE_CURRENT_LIST_DIR})

# =============================================================================
# GameMaker iOS integration (optional)
# =============================================================================
set(EXT_GM_XCODEPROJ_OVERRIDE "/ABS/PATH/TO/GAME.xcodeproj" CACHE STRING "" FORCE)
set(EXT_GM_APP_TARGET_OVERRIDE "" CACHE STRING "" FORCE)

# =============================================================================
# Public headers for Apple XCFramework packaging
# =============================================================================
set(EXT_PUBLIC_HEADERS_IOS
    "${CMAKE_SOURCE_DIR}/src/ios/${PROJECT_NAME}_ios.h;${CMAKE_SOURCE_DIR}/code_gen/ios/${PROJECT_NAME}Internal_ios.h"
    CACHE STRING "Semicolon-separated list of public headers to embed in the iOS xcframework")

set(EXT_PUBLIC_HEADERS_TVOS
    "${CMAKE_SOURCE_DIR}/src/tvos/${PROJECT_NAME}_tvos.h;${CMAKE_SOURCE_DIR}/code_gen/tvos/${PROJECT_NAME}Internal_tvos.h"
    CACHE STRING "Semicolon-separated list of public headers to embed in the tvOS xcframework")

# =============================================================================
# Sources: one core (src/core) on every platform, and one file of src/platform each. Android is Java, HTML5 is JavaScript.
# =============================================================================
file(GLOB TARGET_SRCS CONFIGURE_DEPENDS "${SRC_DIR}/native/*.cpp" "${SRC_DIR}/core/*.cpp" "${SRC_DIR}/platform/*.cpp")
if(WIN32)
  target_link_libraries(${PROJECT_NAME} PRIVATE uiautomationcore ole32 oleaut32 user32 advapi32)
  if(MSVC)
    # no paths of the build machine in the DLL
    target_link_options(${PROJECT_NAME} PRIVATE "/PDBALTPATH:%_PDB%")
    target_compile_options(${PROJECT_NAME} PRIVATE "/d1trimfile:${CMAKE_SOURCE_DIR}\\")
  endif()
elseif(APPLE)
  file(GLOB _APPLE CONFIGURE_DEPENDS "${SRC_DIR}/platform/ac_apple_*.mm")
  if(CMAKE_OSX_SYSROOT MATCHES "iphone")
    file(GLOB _IOS CONFIGURE_DEPENDS "${SRC_DIR}/ios/*.mm")
    list(APPEND TARGET_SRCS ${_APPLE} ${_IOS} "${SRC_DIR}/platform/ac_platform_ios.mm")
  else()
    list(APPEND TARGET_SRCS ${_APPLE} "${SRC_DIR}/platform/ac_platform_mac.mm")
    target_link_libraries(${PROJECT_NAME} PRIVATE "-framework Cocoa" "-framework AVFoundation" "-framework MediaAccessibility")
  endif()
  set_source_files_properties(${TARGET_SRCS} PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
elseif(UNIX)
  # libdbus-1 and libspeechd are loaded while the game runs, so nothing is missing on a desktop without them
  target_link_libraries(${PROJECT_NAME} PRIVATE pthread dl)
endif()
if(NOT MSVC)
  target_compile_options(${PROJECT_NAME} PRIVATE "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.")
endif()

target_sources(${PROJECT_NAME} PRIVATE ${TARGET_SRCS})
target_include_directories(${PROJECT_NAME} PRIVATE "${SRC_DIR}" "${SRC_DIR}/native" "${SRC_DIR}/core" "${SRC_DIR}/platform")
