include(FetchContent)

# External folder name
set(EXTERNAL_FOLDER "MDChat/External")


# ZLib
set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_SHARED ON CACHE BOOL "" FORCE)
set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(ZLIB_CONF_WRITTEN OFF CACHE BOOL "" FORCE)
set(ZLIB_INSTALL OFF CACHE BOOL "" FORCE)
set(ZLIB_INSTALL_COMPAT_DLL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
	zlib
	SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/zlib"
	OVERRIDE_FIND_PACKAGE
)

FetchContent_MakeAvailable(zlib)

# Curl
set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
set(BUILD_LIBCURL_DOCS OFF CACHE BOOL "" FORCE)
set(BUILD_MISC_DOCS OFF CACHE BOOL "" FORCE)
set(CURL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(CURL_ENABLE_EXPORT_TARGET OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

if (WIN32)
	set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
	set(CURL_USE_SCHANNEL ON CACHE BOOL "" FORCE)
	set(CURL_USE_PKGCONFIG OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory(curl)

# GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(glfw)

# FreeType

set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)

# Temp until I figure out how HB interacts with RmlUi
set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)

FetchContent_Declare(
	Freetype
	SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/freetype"
	OVERRIDE_FIND_PACKAGE
)

FetchContent_MakeAvailable(Freetype)

add_library(Freetype::Freetype ALIAS freetype)

# RmlUi
if (MSVC)
	set(RMLUI_SAMPLES ON CACHE BOOL "" FORCE)
endif()

add_subdirectory(RmlUi)

# Wuffs
add_library(wuffs STATIC)
target_sources(wuffs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/wuffs.cpp")
target_include_directories(wuffs PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/wuffs-mirror-release-c/release/c")

# simdjson
set(SIMDJSON_CXX_STANDARD 23 CACHE STRING "" FORCE)
set(SIMDJSON_EXCEPTIONS OFF CACHE BOOL "" FORCE)
add_subdirectory(simdjson)

set_target_properties(update_mappings PROPERTIES FOLDER "${EXTERNAL_FOLDER}/GLFW")
set_target_properties(glfw PROPERTIES FOLDER "${EXTERNAL_FOLDER}/GLFW")
set_target_properties(freetype PROPERTIES FOLDER "${EXTERNAL_FOLDER}")
set_target_properties(freetype PROPERTIES FOLDER "${EXTERNAL_FOLDER}")
set_target_properties(rmlui_core PROPERTIES FOLDER "${EXTERNAL_FOLDER}")
set_target_properties(rmlui_debugger PROPERTIES FOLDER "${EXTERNAL_FOLDER}")
set_target_properties(zlib PROPERTIES FOLDER "${EXTERNAL_FOLDER}/zlib")
set_target_properties(zlibstatic PROPERTIES FOLDER "${EXTERNAL_FOLDER}/zlib")
set_target_properties(libcurl_object PROPERTIES FOLDER "${EXTERNAL_FOLDER}/curl")
set_target_properties(libcurl_static PROPERTIES FOLDER "${EXTERNAL_FOLDER}/curl")
set_target_properties(curl-ca-bundle PROPERTIES FOLDER "${EXTERNAL_FOLDER}/curl")
set_target_properties(curl-ca-firefox PROPERTIES FOLDER "${EXTERNAL_FOLDER}/curl")
set_target_properties(simdjson PROPERTIES FOLDER "${EXTERNAL_FOLDER}")
