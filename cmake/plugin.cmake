cmake_minimum_required(VERSION 3.24)

get_filename_component(repo "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT CONFIG MATCHES "^[A-Za-z0-9_]+$")
    message(FATAL_ERROR "Invalid CMake build configuration: ${CONFIG}")
endif()

if(ALL_PLUGINS)
    file(GLOB plugin_projects LIST_DIRECTORIES FALSE "${repo}/plugins/*/CMakeLists.txt")
    if(NOT plugin_projects)
        message(FATAL_ERROR "No plugins found in ${repo}/plugins.")
    endif()
else()
    set(plugin_projects "${repo}/plugins/${PLUGIN}/CMakeLists.txt")
    if(NOT PLUGIN MATCHES "^[a-z0-9]+(-[a-z0-9]+)*$" OR NOT EXISTS "${plugin_projects}")
        message(FATAL_ERROR "Unknown plugin: ${PLUGIN}")
    endif()
endif()

set(obs_prefix "$ENV{OBS_SDK_PREFIX}")
set(qt_prefix "$ENV{OBS_QT_PREFIX}")
set(plugins_dir "$ENV{OBS_PLUGINS_DIR}")
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    set(platform flatpak)
    find_program(flatpak flatpak REQUIRED)
    execute_process(
        COMMAND "${flatpak}" info --show-location com.obsproject.Studio
        OUTPUT_VARIABLE flatpak_location OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )
    set(flatpak_prefix "${flatpak_location}/files")
    if(NOT obs_prefix)
        set(obs_prefix "${flatpak_prefix}")
    endif()
    if(NOT qt_prefix)
        set(qt_prefix "${flatpak_prefix}")
    endif()
    if(NOT plugins_dir)
        set(plugins_dir "$ENV{HOME}/.var/app/com.obsproject.Studio/data/obs-studio/plugins")
    endif()
elseif(CMAKE_HOST_APPLE)
    set(platform macos)
    if(NOT plugins_dir)
        set(plugins_dir "$ENV{HOME}/Library/Application Support/obs-studio/plugins")
    endif()
elseif(CMAKE_HOST_WIN32)
    set(platform windows)
    if(NOT plugins_dir AND DEFINED ENV{ProgramData})
        set(plugins_dir "$ENV{ProgramData}/obs-studio/plugins")
    endif()
else()
    message(FATAL_ERROR "Unsupported host: ${CMAKE_HOST_SYSTEM_NAME}")
endif()

if(NOT obs_prefix OR NOT qt_prefix)
    message(FATAL_ERROR "Set OBS_SDK_PREFIX and OBS_QT_PREFIX to the matching OBS and Qt development prefixes.")
endif()
if(INSTALL AND NOT plugins_dir)
    message(FATAL_ERROR "Set OBS_PLUGINS_DIR to the OBS plugin directory.")
endif()

file(TO_CMAKE_PATH "${obs_prefix}" obs_prefix)
file(TO_CMAKE_PATH "${qt_prefix}" qt_prefix)
file(TO_CMAKE_PATH "${plugins_dir}" plugins_dir)

foreach(plugin_project IN LISTS plugin_projects)
    get_filename_component(source_dir "${plugin_project}" DIRECTORY)
    get_filename_component(plugin_name "${source_dir}" NAME)
    set(build_dir "${repo}/build/${plugin_name}/${platform}/${CONFIG}")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${source_dir}" -B "${build_dir}"
            "-DCMAKE_PREFIX_PATH=${obs_prefix};${qt_prefix}"
            "-DCMAKE_BUILD_TYPE=${CONFIG}"
            -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
        COMMAND_ERROR_IS_FATAL ANY
    )
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build "${build_dir}" --config "${CONFIG}" --parallel
        COMMAND_ERROR_IS_FATAL ANY
    )
    if(INSTALL)
        execute_process(
            COMMAND "${CMAKE_COMMAND}" --install "${build_dir}" --config "${CONFIG}" --prefix "${plugins_dir}"
            COMMAND_ERROR_IS_FATAL ANY
        )
    endif()
endforeach()
