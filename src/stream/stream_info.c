/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | stream_info.c
    ::  ::          ::  ::    Created  | 2026-12-02
          ::::  ::::          Modified | 2026-12-02

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include <stdio.h>

#include "stream.h"

/**
 * @brief Checks whether a frame has more pixels than allowed.
 *
 * @param width       Frame width in pixels.
 * @param height      Frame height in pixels.
 * @param max_pixels  Maximum number of pixels in a frame; 0 means no limit.
 *
 * @return 1 if the frame has more pixels than max_pixels, 0 otherwise.
 */
short exceeds_max_pixels(int width, int height, long long max_pixels)
{
    return max_pixels > 0 && (long long)width * height > max_pixels;
}

/**
 * @brief Formats the line that reports the stream's frame size and codec on stderr.
 *
 * The streamshoter service reads this line to learn how much memory a stream needs, so its format
 * is part of the worker's interface: "stream: width=<int> height=<int> codec=<name>\n".
 *
 * @param buf     Destination buffer.
 * @param size    Size of the destination buffer.
 * @param width   Frame width in pixels.
 * @param height  Frame height in pixels.
 * @param codec   Codec name, such as "h264" or "hevc".
 *
 * @return The length of the line, as snprintf returns it; a negative value on error.
 */
int format_stream_info(char* buf, size_t size, int width, int height, const char* codec)
{
    return snprintf(buf, size, "stream: width=%d height=%d codec=%s\n", width, height,
                    codec ? codec : "unknown");
}
