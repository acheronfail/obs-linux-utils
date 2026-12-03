# OBS Linux Utils

Small plugins for OBS Studio 33 and later, developed and tested on Linux Flatpak.

[Live Reminder](#live-reminder) · [Browser Source Retry](#browser-source-retry) · [How to install](#how-to-install) · [Development](#development)

## Live Reminder

See at a glance when OBS is still streaming.

- 🔴 Turns OBS burgundy while streaming, with red highlights across the built-in docks.
- 👀 Preview the look offline from **Tools → Live Reminder Preview**.

**While streaming**

[![OBS streaming with burgundy docks, red selections in Scenes and Sources, and a stream timer in the status bar](docs/screenshots/live-reminder.png)](docs/screenshots/live-reminder.png)

[Live Reminder documentation](plugins/live-reminder/README.md)

## Browser Source Retry

Automatically refresh Browser Sources as their web servers come online. This is useful for overlays served by Wi-Fi devices that are still booting when you start an OBS output.

- Starts checking when streaming, recording, or the replay buffer starts. Active outputs share one retry session.
- Retries failed checks about once a second and refreshes each source once its URL responds successfully.
- Cancels pending checks when the last active output stops.

[Browser Source Retry documentation](plugins/browser-source-retry/README.md)

## How to install

Install OBS Studio 33 or later, [just](https://just.systems/), CMake 3.24 or later, and a native C++ toolchain. Quit OBS before replacing a loaded plugin.

**Install everything**

```sh
just install-all
```

**Install only Live Reminder**

```sh
just install live-reminder
```

**Install only Browser Source Retry**

```sh
just install browser-source-retry
```

Open OBS after installing.

### Linux Flatpak

The recipes use the OBS and Qt development files from your installed `com.obsproject.Studio` Flatpak. Plugins install for your user under `~/.var/app/com.obsproject.Studio/data/obs-studio/plugins`. Verified on OBS 33.0.3.

### macOS and Windows

Use Xcode's command-line tools on macOS or the Visual Studio C++ toolchain on Windows. Match the architecture of your OBS installation and set these environment variables before running `just`:

- `OBS_SDK_PREFIX` is the OBS development prefix that exports `libobs` and `obs-frontend-api`. [OBS developer guide](https://obsproject.com/kb/developer-guide)
- `OBS_QT_PREFIX` is the matching Qt 6 development prefix. [OBS dependency builds](https://github.com/obsproject/obs-deps/releases)

| Platform | Default install directory |
| --- | --- |
| macOS | `~/Library/Application Support/obs-studio/plugins` |
| Windows | `%ProgramData%\obs-studio\plugins` |

Set `OBS_PLUGINS_DIR` to an absolute path to override the install directory, for example for portable OBS on Windows or for staging. The macOS and Windows recipes still need native verification.

## Development

```sh
just build live-reminder
just dev live-reminder
just install live-reminder RelWithDebInfo
```

Build output goes under `build/<plugin>/<platform>/<config>/`. The `dev` recipe builds with debug symbols and exports `compile_commands.json` where the generator supports it.

Each plugin builds independently from its own CMake project under `plugins/`. The `install-all` recipe discovers those projects automatically.

## Related projects

For V4L2 video and USB audio capture in a single Linux OBS source, see [OBS Linux Capture Card](https://github.com/acheronfail/obs-linux-capturecard).
