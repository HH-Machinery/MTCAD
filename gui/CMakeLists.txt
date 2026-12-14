find_package(Vulkan REQUIRED)

if(SDL_STATIC)
    set(MTCAD_SDL3_TARGET SDL3::SDL3-static)
else()
    set(MTCAD_SDL3_TARGET SDL3::SDL3)
endif()

# ImCore. Uses the first_party/ImCore submodule.
if(EXISTS "${CMAKE_SOURCE_DIR}/first_party/ImCore/CMakeLists.txt")
    set(MTCAD_IMCORE_DEFAULT_DIR "${CMAKE_SOURCE_DIR}/first_party/ImCore")
else()
    message(FATAL_ERROR "ImCore submodule not found")
endif()
set(MTCAD_IMCORE_DIR "${MTCAD_IMCORE_DEFAULT_DIR}" CACHE PATH "ImCore source directory")

set(IMCORE_IMGUI_DIR ${MTCAD_IMGUI_DIR} CACHE PATH "" FORCE)
set(IMCORE_STB_DIR ${CMAKE_SOURCE_DIR}/third_party/stb CACHE PATH "" FORCE)
set(IMCORE_SDL3_TARGET ${MTCAD_SDL3_TARGET} CACHE STRING "" FORCE)
add_subdirectory(${MTCAD_IMCORE_DIR} ${CMAKE_BINARY_DIR}/imcore)

# ImGui add-ons that are specific to MTCAD
add_library(mtcad_imgui_extras STATIC
    ${CMAKE_SOURCE_DIR}/third_party/imguizmo/src/ImGuizmo.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui_toggle/imgui_toggle.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui_toggle/imgui_toggle_palette.cpp
    #${CMAKE_SOURCE_DIR}/third_party/imgui_toggle/imgui_toggle_presets.cpp # For pre defined looks
    ${CMAKE_SOURCE_DIR}/third_party/imgui_toggle/imgui_toggle_renderer.cpp
)

configure_file(
    ${CMAKE_SOURCE_DIR}/gui/src/version.h.in
    ${CMAKE_SOURCE_DIR}/gui/src//version.h
)

target_include_directories(mtcad_imgui_extras
    PUBLIC
        ${CMAKE_SOURCE_DIR}/third_party/imgui_toggle
        ${CMAKE_SOURCE_DIR}/third_party/imguizmo/src
)

target_link_libraries(mtcad_imgui_extras
    PUBLIC
        imcore_imgui
)

add_executable(mtcad
    src/main.cpp
    src/version.cpp
    src/runtime/settings_io.cpp
    src/runtime/icon_bootstrap.cpp
    src/tools/tool_manager.cpp
    src/tools/tools_init.cpp
    src/tools/sketch/create/line_tool.cpp
    src/tools/sketch/create/rectangle_tool.cpp
    src/tools/sketch/create/circle_tool.cpp
    src/managers/path_manager.cpp
    src/windows/settings_window.cpp
    src/windows/extrude_window.cpp
    src/windows/tool_window.cpp
    src/windows/toolbar_window.cpp
    src/windows/viewport_window.cpp
)

target_compile_definitions(mtcad
    PRIVATE
        MTKERNEL_USE_DLL
)

target_include_directories(mtcad
    PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/stb
        ${CMAKE_SOURCE_DIR}/third_party/imgui_toggle
        ${CMAKE_SOURCE_DIR}/third_party/imguizmo/src
)

target_link_libraries(mtcad
    PRIVATE
        mtkernel
        imcore
        mtcad_imgui_extras
        Vulkan::Vulkan
        ${MTCAD_SDL3_TARGET}
)

set_target_properties(mtcad PROPERTIES
    OUTPUT_NAME mtcad
    INSTALL_RPATH "$ORIGIN"
    INSTALL_RPATH_USE_LINK_RPATH TRUE
)

if(CMAKE_CONFIGURATION_TYPES)
    set(MTCAD_OUTPUT_CONFIG "$<LOWER_CASE:$<CONFIG>>")
else()
    if(CMAKE_BUILD_TYPE)
        string(TOLOWER "${CMAKE_BUILD_TYPE}" MTCAD_OUTPUT_CONFIG)
    else()
        # Single-config generators default to this staging folder when no
        # explicit CMAKE_BUILD_TYPE is provided.
        set(MTCAD_OUTPUT_CONFIG "release")
    endif()
endif()

set(MTCAD_RELEASE_OUTPUT_DIR "${CMAKE_SOURCE_DIR}/${MTCAD_OUTPUT_CONFIG}")
set(MTCAD_RELEASE_ASSETS_DIR "${MTCAD_RELEASE_OUTPUT_DIR}/assets")

add_custom_command(TARGET mtcad POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${MTCAD_RELEASE_OUTPUT_DIR}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${MTCAD_RELEASE_ASSETS_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:mtcad>" "${MTCAD_RELEASE_OUTPUT_DIR}/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:mtkernel>" "${MTCAD_RELEASE_OUTPUT_DIR}/"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/gui/assets" "${MTCAD_RELEASE_ASSETS_DIR}"
    VERBATIM
)

if(WIN32)
    add_custom_command(TARGET mtcad POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:mtcad> "${MTCAD_RELEASE_OUTPUT_DIR}/"
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
endif()
