cmake_minimum_required(VERSION 3.24)

project(
    TamrielRenown
    VERSION 1.2.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SUITE_ROOT "C:/Users/ALLAHINASLANI MERT/.gemini/antigravity/scratch/skyrim-se-combat-suite" CACHE PATH "Path to local shared CommonLibSSE-NG / ImGui / deps checkout")
set(IMGUI_DIR "${SUITE_ROOT}/extern/deps-src/imgui" CACHE PATH "Path to Dear ImGui source directory")
set(COMMONLIB_DIR "${SUITE_ROOT}/extern/CommonLibSSE-NG" CACHE PATH "Path to CommonLibSSE-NG CMake wrapper")

find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

set(BUILD_TESTS OFF CACHE BOOL "Disable CommonLibSSE tests" FORCE)
set(ENABLE_SKYRIM_SE ON CACHE BOOL "Enable Skyrim SE 1.5.97 support" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "Enable Skyrim AE 1.6.x / 1.7.104+ support" FORCE)
set(ENABLE_SKYRIM_VR ON CACHE BOOL "Enable Skyrim VR compatibility for prebuilt CommonLibSSE-NG" FORCE)

add_subdirectory("${COMMONLIB_DIR}" "${CMAKE_BINARY_DIR}/extern/CommonLibSSE-NG" EXCLUDE_FROM_ALL)

add_library(imgui_static STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_dx11.cpp"
)
target_include_directories(imgui_static PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)
target_compile_definitions(imgui_static PUBLIC UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(imgui_static PRIVATE /W0 /MP)
endif()

set(SOURCES
    src/PCH.h
    src/Config.h
    src/Config.cpp
    src/Localization.h
    src/RenownData.h
    src/RenownManager.h
    src/RenownManager.cpp
    src/Events.h
    src/Events.cpp
    src/Serialization.h
    src/Serialization.cpp
    src/RenownUI.h
    src/RenownUI.cpp
    src/RenderBridge.h
    src/ResonanceHubBridge.h
    src/SmfUiBridge.h
    src/OverlayRenderer.h
    src/OverlayRenderer.cpp
    src/main.cpp
)

add_commonlibsse_plugin(${PROJECT_NAME}
    NAME "TamrielRenown"
    AUTHOR "TamrielRenownContributors"
    VERSION "${PROJECT_VERSION}"
    USE_ADDRESS_LIBRARY
    SOURCES ${SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/compat"
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_link_libraries(${PROJECT_NAME} PRIVATE
    imgui_static
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    d3d11.lib
    dxgi.lib
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4
        /permissive-
        /utf-8
        /Zc:__cplusplus
        /Zc:preprocessor
        /MP
        /wd4100
        /wd4201
        /wd4324
    )
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        UNICODE
        _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
endif()

target_precompile_headers(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/dist/Data/SKSE/Plugins"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_CURRENT_SOURCE_DIR}/dist/Data/SKSE/Plugins/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
    COMMENT "Staging TamrielRenown.dll into dist/Data/SKSE/Plugins/"
)
