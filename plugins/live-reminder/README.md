# Live Reminder

Live Reminder is a C++ and Qt Widgets plugin for OBS Studio 33 and later.
See the [repository installation instructions](../../README.md#how-to-install).

When a stream starts, OBS gets a full-width red **LIVE** banner, an elapsed
timer, and burgundy window and dock accents. The cue stays visible through
stream shutdown and clears when OBS reports that streaming has stopped.

While live, the plugin adds a red tray indicator where the desktop supports
one. If recording or the replay buffer stops while you're still streaming,
the banner shows a reminder and the plugin asks the desktop to show a
notification.

To try the appearance while offline, select **Tools → Live Reminder Preview**.
The preview is marked **PREVIEW** and resets each time you enable it. A real
stream takes over the banner, resets its timer, and disables the preview
toggle until the stream ends.
