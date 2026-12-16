cmake_minimum_required(VERSION 3.24)

project(odyink_gui LANGUAGES C CXX)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" ODYINK_VERSION LIMIT_COUNT 1)
string(STRIP "${ODYINK_VERSION}" ODYINK_VERSION)
if(ODYINK_VERSION STREQUAL "")
	message(FATAL_ERROR "VERSION file is missing or empty: ${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/VERSION")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL_UNINSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/SDL3 EXCLUDE_FROM_ALL)

find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

add_library(imgui STATIC
	third_party/imgui/imgui.cpp
	third_party/imgui/imgui_draw.cpp
	third_party/imgui/imgui_tables.cpp
	third_party/imgui/imgui_widgets.cpp
	third_party/imgui/backends/imgui_impl_sdl3.cpp
	third_party/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
	third_party/imgui
	third_party/imgui/backends
)
target_link_libraries(imgui PUBLIC
	SDL3::SDL3
	OpenGL::GL
	${CMAKE_DL_LIBS}
)

add_library(odygui STATIC gui/common.cpp)
target_include_directories(odygui PUBLIC gui)
target_compile_definitions(odygui PUBLIC SDL_MAIN_HANDLED)
target_link_libraries(odygui PUBLIC
	imgui
	SDL3::SDL3
	OpenGL::GL
	Threads::Threads
)

file(GLOB_RECURSE libody_sources CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/libody/*.c"
)
add_library(libody STATIC ${libody_sources})
target_include_directories(libody PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/libody"
	"${CMAKE_CURRENT_SOURCE_DIR}/libody/include"
	"${CMAKE_CURRENT_SOURCE_DIR}/libody/lap/include"
)
target_compile_features(libody PRIVATE c_std_99)

function(odyink_app target gui_source output_subdir)
	add_executable(${target} "${gui_source}")
	set_target_properties(${target} PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${output_subdir}"
	)
	target_compile_definitions(${target} PRIVATE SDL_MAIN_HANDLED)
	target_compile_definitions(${target} PRIVATE
		ODYINK_VERSION="${ODYINK_VERSION}"
	)
	target_link_libraries(${target} PRIVATE
		libody
		odygui
	)
endfunction()

odyink_app(OdyinkServerGUI gui/server.cpp server)
odyink_app(OdyinkClientGUI gui/client.cpp client)
