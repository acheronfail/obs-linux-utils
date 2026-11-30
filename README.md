# OBS Linux Utils

Small plugins for OBS Studio 33 and later, developed and tested on Linux Flatpak.

[Live Reminder](#live-reminder) · [How to install](#how-to-install) · [Development](#development)

## Live Reminder

See at a glance when OBS is still streaming.

- 🔴 Turns OBS burgundy and shows a red **LIVE** banner with an elapsed timer.
- 🔔 Reminds you if you stop recording or the replay buffer while you're still live.
- 👀 Preview the look offline from **Tools → Live Reminder Preview**.

**While streaming**

[![OBS with a red LIVE banner, elapsed timer, burgundy dock headers, and the Stop Streaming button visible](docs/screenshots/live-reminder.png)](docs/screenshots/live-reminder.png)

**After stopping the replay buffer**

[![The red LIVE banner warns “Replay buffer stopped. You're still live.”](docs/screenshots/live-reminder-replay-buffer.png)](docs/screenshots/live-reminder-replay-buffer.png)

[Live Reminder documentation](plugins/live-reminder/README.md)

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
