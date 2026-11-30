set windows-shell := ["cmd.exe", "/d", "/c"]

default:
    @just --list

# Build one plugin against the OBS development files for the current platform.
build plugin="live-reminder" config="Release":
    cmake "-DPLUGIN={{ plugin }}" "-DCONFIG={{ config }}" -P cmake/plugin.cmake

# Build with debug symbols for iteration and export compile_commands.json where supported.
dev plugin="live-reminder":
    cmake "-DPLUGIN={{ plugin }}" -DCONFIG=RelWithDebInfo -P cmake/plugin.cmake

# Build and install one plugin. Restart OBS to load it.
install plugin="live-reminder" config="Release":
    cmake "-DPLUGIN={{ plugin }}" "-DCONFIG={{ config }}" -DINSTALL=ON -P cmake/plugin.cmake

# Build and install every plugin under plugins/.
install-all config="Release":
    cmake "-DCONFIG={{ config }}" -DINSTALL=ON -DALL_PLUGINS=ON -P cmake/plugin.cmake
