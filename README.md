# SRT to RTMP Relay

A small C++ relay that accepts an SRT publisher, mirrors MPEG-TS packets to any matching SRT readers, and supervises an `ffmpeg` process to push the stream to RTMP.

## What it does

- Listens for SRT connections.
- Treats the first connection for a stream id as the publisher.
- Treats later connections with the same stream id as readers.
- Aligns incoming MPEG-TS data to 188-byte TS packets.
- Keeps a small TS prebuffer so new readers can start quickly.
- Starts `ffmpeg` to relay the same stream to an RTMP endpoint.

## Project layout

```text
.
├── CMakeLists.txt
├── include/srt_rtmp_relay
│   ├── AppContext.h
│   ├── Config.h
│   ├── Constants.h
│   ├── FfmpegSupervisor.h
│   ├── Logger.h
│   ├── RelayServer.h
│   ├── Session.h
│   ├── SrtHelpers.h
│   └── TSAligner.h
└── src
    ├── AppContext.cpp
    ├── Config.cpp
    ├── FfmpegSupervisor.cpp
    ├── Logger.cpp
    ├── RelayServer.cpp
    ├── SrtHelpers.cpp
    ├── TSAligner.cpp
    └── main.cpp
```

## Dependencies

- C++17 compiler
- CMake 3.16+
- libsrt development package
- ffmpeg available on `PATH`

On Debian/Ubuntu:

```bash
sudo apt update
sudo apt install -y build-essential cmake libsrt-openssl-dev ffmpeg
```

## Build

```bash
cmake -S . -B build
cmake --build build -j
```

## Run

```bash
RTMP_BASE="rtmp://127.0.0.1/live" ./build/srt-rtmp-relay
```

Optional environment variables:

| Variable | Default | Description |
| --- | --- | --- |
| `SRT_PORT` | `10000` | SRT listen port |
| `RTMP_BASE` | `rtmp://127.0.0.1/live` | RTMP base URL. The stream key is appended to this. |

## Example

Publisher stream id:

```text
live/my-stream-key
```

RTMP output:

```text
rtmp://127.0.0.1/live/my-stream-key
```

## Notes

This is deliberately split into small units so the relay logic, ffmpeg supervision, SRT helpers, logging, config, and MPEG-TS packet alignment are easy to review independently.
