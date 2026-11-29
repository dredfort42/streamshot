/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | t_context.c
    ::  ::          ::  ::    Created  | 2026-11-29
          ::::  ::::          Modified | 2026-11-29

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include <stdio.h>
#include <string.h>

#include "errors.h"
#include "stream.h"
#include "utilities.h"

short _init_sws_context(stream_t* stream, const options_t* options);

static int test_init_sws_context(int width, int height, enum AVPixelFormat format, short expected)
{
    options_t options;
    memset(&options, 0, sizeof(options));

    stream_t stream;
    memset(&stream, 0, sizeof(stream));
    stream.format_context = avformat_alloc_context();
    AVStream* av_stream =
        stream.format_context ? avformat_new_stream(stream.format_context, NULL) : NULL;
    if (!av_stream)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) test_init_sws_context: failed to allocate format context\n");
        avformat_free_context(stream.format_context);
        return 1;
    }

    av_stream->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    av_stream->codecpar->width = width;
    av_stream->codecpar->height = height;
    av_stream->codecpar->format = format;
    stream.video_stream_index = 0;

    short result = _init_sws_context(&stream, &options);
    sws_freeContext(stream.sws_context);
    avformat_free_context(stream.format_context);

    if (result != expected)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _init_sws_context: %dx%d format %d test failed | expected %d, got %d\n",
               width, height, format, expected, result);
        return 1;
    }

    printf("[" ANSI_GREEN "OK" ANSI_RESET
           "] (f) _init_sws_context: %dx%d format %d test passed | expected %d\n",
           width, height, format, expected);
    return 0;
}

int test_context(void)
{
    int failed = 0;
    failed += test_init_sws_context(640, 360, AV_PIX_FMT_YUV420P, RTN_SUCCESS);
    failed += test_init_sws_context(0, 0, AV_PIX_FMT_YUV420P, RTN_ERROR);
    failed += test_init_sws_context(640, 360, AV_PIX_FMT_NONE, RTN_ERROR);
    return failed;
}
