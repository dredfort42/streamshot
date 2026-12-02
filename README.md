# Streamshot

Capture snapshots from RTSP streams with flexible output and processing options.

## Features

-   Capture a single snapshot or average over an exposure time.
-   Output to file or file descriptor.
-   Support for multiple image formats and resizing options.
-   Adjustable image quality and scaling.
-   Debug modes for troubleshooting.

## Building

```bash
make build
```

## Usage

```bash
./streamshot [OPTIONS]
```

### Options

| Option                         | Description                                                                                                                           |
| ------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------- |
| `-i, --input <string>`         | RTSP URL to connect to (required).                                                                                                    |
| `-t, --timeout <uint>`         | RTSP stream connection timeout in seconds (default: 10, max: 300).                                                                    |
| `-o, --output-file <string>`   | Output file path. If omitted, no file is saved.                                                                                       |
| `-O, --output-fd <uint>`       | Output file descriptor (min: 3).                                                                                                      |
| `-e, --exposure <uint>`        | Exposure time in seconds (max: 86400). If omitted, snapshot is from the first I-frame; otherwise, averages frames over this time.     |
| `-f, --output-format <string>` | Output image format: `jpg`, `png`, `ppm` (default: `jpg`).                                                                            |
| `-s, --scale <float>`          | Image scale factor (0.1 to 10).                                                                                                       |
|                                | If `--scale` is set, then `--resize-height` and `--resize-width` are ignored.                                                         |
| `-h, --resize-height <uint>`   | Resize to fit specified height, maintaining aspect ratio (min: 108, max: 10800).                                                      |
| `-w, --resize-width <uint>`    | Resize to fit specified width, maintaining aspect ratio (min: 192, max: 19200).                                                       |
|                                | If both `--resize-height` and `--resize-width` are set image is resized to fit within these dimensions with maintaining aspect ratio. |
| `-q, --image-quality <uint>`   | Image quality (min: 0, max: 100, default: 95).                                                                                        |
| `    --max-pixels <uint>`      | Refuse a stream whose frame has more pixels (default: 0, no limit), before the frame buffers are allocated.                           |
| `-d, --debug`                  | Enable debug mode to print additional information.                                                                                    |
| `    --debug-step <uint>`      | Save debug file every N steps (default: 100, requires debug mode).                                                                    |
| `    --debug-dir <string>`     | Directory for debug files (default: `./debug_files`, requires debug mode).                                                            |
| `-h, --help`                   | Show help message and exit.                                                                                                           |
| `-v, --version`                | Show version information and exit.                                                                                                    |

### Notes

-   If neither `--output-file` nor `--output-fd` is specified, no output file is saved.
-   If `--scale`, `--resize-height`, and `--resize-width` are all omitted, the image is not resized.
-   Once the stream is open, the worker reports its frame size and codec on stderr in one line, `stream: width=<int> height=<int> codec=<name>` (for example `stream: width=1920 height=1080 codec=h264`). The streamshoter service reads it to learn how much memory a stream needs.
-   Exit codes: `0` — success; `1` — error; `3` — the stream's frame has more pixels than `--max-pixels`.
-   The exposure starts with the first I-frame and takes `--exposure` × the stream's declared frame rate frames, but never longer than `--exposure` seconds of real time. All frames in it are averaged: a camera that sends fewer frames than it declares (at night, for example) or a slow network gives fewer frames to average, not a longer read.
-   The output image is limited to 3840x2160: if `--scale`, `--resize-height` or `--resize-width` would produce a larger image, it is shrunk to fit within 3840x2160 with maintaining aspect ratio. For a stream larger than 3840x2160 the limit is the stream's own size: it is not upscaled, but can still be downscaled.

## Example

```bash
./streamshot -i rtsp://my_stream.local/main --timeout=10 --output-file output.jpg --exposure 5 --output-format jpg --scale 1.0 --resize-height 480 --resize-width 640 --image-quality=95 --debug
```

This command captures a snapshot from the specified RTSP stream with a 5-second exposure, saves it as a JPEG file (`output.jpg`), resizes it to fit 480px height and 640px width, sets quality to 95, and enables debug output.
