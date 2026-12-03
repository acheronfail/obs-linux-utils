# Browser Source Retry

A retry session starts when you start streaming, recording, or the replay buffer with all three outputs idle. The plugin checks every HTTP and HTTPS Browser Source in the current scene collection. Each failed check is retried one second after it finishes, with up to five seconds allowed per request.

The plugin runs OBS's **Refresh cache of current page** once for each source whose URL returns a successful page response. Starting another output while a retry session is active continues the same session. Pending checks stop when the last active output stops or the scene collection unloads.

The readiness check uses an HTTP GET without the Browser Source's cookies. JavaScript, WebSockets, and other page resources load in OBS after the refresh.

## Install

```sh
just install browser-source-retry
```

Restart OBS after installing. The plugin works with your existing Browser Source settings. The OBS log records each refresh the plugin requests.
