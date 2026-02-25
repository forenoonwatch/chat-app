cmake_minimum_required(VERSION 3.26)

project(
	MDChat VERSION 1.0
	DESCRIPTION "Mildly Destitute Chat Program"
	LANGUAGES CXX C
)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party)

add_executable(mdchat "")
set_target_properties(mdchat PROPERTIES
	CXX_STANDARD 23
	CXX_STANDARD_REQUIRED ON
	CXX_EXTENSIONS OFF
	INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
	FOLDER "MDChat"
)

target_link_libraries(mdchat PRIVATE RmlUi::RmlUi glfw libcurl_static wuffs simdjson)

set(RMLUI_BACKEND_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/RmlUi/Backends")

target_sources(mdchat PRIVATE
	"${RMLUI_BACKEND_PATH}/RmlUi_Platform_GLFW.cpp"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/rmlui_backend.cpp"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/rmlui_renderer.cpp"
)

target_include_directories(mdchat PRIVATE "${RMLUI_BACKEND_PATH}")

add_custom_command(TARGET mdchat POST_BUILD
	COMMAND
		${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:mdchat> $<TARGET_FILE_DIR:mdchat>
	COMMAND_EXPAND_LISTS
)

add_subdirectory(src)
