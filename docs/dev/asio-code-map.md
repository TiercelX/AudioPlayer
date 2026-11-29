# ASIO backend code map

The Windows ASIO backend lives in [src/backends/asio](../../src/backends/asio).
Start with the files for the behavior you are investigating.

| Area | Entry point |
| --- | --- |
| Player interface, playback state, and worker coordination | [windowsasioaudioplayer.h](../../src/backends/asio/windowsasioaudioplayer.h) and [windowsasioaudioplayer.cpp](../../src/backends/asio/windowsasioaudioplayer.cpp) |
| Output worker, driver callbacks, and rendering | [windowsasioaudioplayer_worker.cpp](../../src/backends/asio/windowsasioaudioplayer_worker.cpp) |
| Driver discovery | [windowsasioaudioplayer_discovery.cpp](../../src/backends/asio/windowsasioaudioplayer_discovery.cpp) |
| Sample formats | [windowsasioaudioplayer_formats.cpp](../../src/backends/asio/windowsasioaudioplayer_formats.cpp) |
| Driver session probes | [windowsasioaudioplayer_sessionprobe.cpp](../../src/backends/asio/windowsasioaudioplayer_sessionprobe.cpp) |
| Shared ASIO helpers | [windowsasioaudioplayer_utils.cpp](../../src/backends/asio/windowsasioaudioplayer_utils.cpp) |
| ASIO interface declarations | [asio_interface.h](../../src/backends/asio/asio_interface.h) |

See the [ASIO status](../bug/asio-status.md) for verification results and open
issues. The [May 2026 code map and split notes](../bug/archive/asio-code-map-history.md)
preserve the earlier line references, plans, and validation commands.
