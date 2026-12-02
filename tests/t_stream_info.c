/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | t_stream_info.c
    ::  ::          ::  ::    Created  | 2026-12-02
          ::::  ::::          Modified | 2026-12-02

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/


#include <stdio.h>
#include <string.h>

#include "errors.h"
#include "process.h"
#include "stream.h"
#include "utilities.h"

short _number_of_frames_to_read(stream_t* stream, const options_t* options);
short _check_frame_size(const stream_t* stream, const options_t* options, short* stream_too_large);

static int _test_exceeds_max_pixels(void)
{
    struct
    {
        int width, height;
        long long max_pixels;
        short want;
    } cases[] = {
        {1920, 1080, 0, 0},              // no limit
        {1920, 1080, 2073600, 0},        // exactly the limit
        {1920, 1080, 2073599, 1},        // one pixel over
        {7680, 4320, 8294400, 1},        // 8K against a 4K limit
        {100000, 100000, 2000000000, 1}, // the product does not fit in an int
    };

    int failed = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        short got = exceeds_max_pixels(cases[i].width, cases[i].height, cases[i].max_pixels);
        if (got != cases[i].want)
        {
            printf("[" ANSI_RED "KO" ANSI_RESET
                   "] (f) exceeds_max_pixels: %dx%d with max %lld | expected %d, got %d\n",
                   cases[i].width, cases[i].height, cases[i].max_pixels, cases[i].want, got);
            failed++;
        }
    }

    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) exceeds_max_pixels: test passed\n");

    return failed;
}

static int _test_format_stream_info(void)
{
    // The service parses this line: keep it in sync with internal/service on the service side.
    const char* want = "stream: width=1920 height=1080 codec=h264\n";
    char buf[128];
    int len = format_stream_info(buf, sizeof(buf), 1920, 1080, "h264");

    if (len != (int)strlen(want) || strcmp(buf, want) != 0)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET "] (f) format_stream_info: expected \"%s\", got \"%s\"\n",
               want, buf);
        return 1;
    }

    printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) format_stream_info: test passed\n");
    return 0;
}

static int _test_frames_to_read(void)
{
    struct
    {
        int fps;
        int exposure_sec;
        unsigned int want;
    } cases[] = {
        {25, 5, 125},
        {1000, MAX_EXPOSURE_SEC, MAX_FRAMES_TO_SUM},     // 86.4M frames would overflow the sums
        {1000000, MAX_EXPOSURE_SEC, MAX_FRAMES_TO_SUM},  // more than fits in an unsigned int
    };

    int failed = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        AVFormatContext* format_context = avformat_alloc_context();
        AVStream* av_stream = format_context ? avformat_new_stream(format_context, NULL) : NULL;
        if (!av_stream)
        {
            printf("[" ANSI_RED "KO" ANSI_RESET "] (f) _number_of_frames_to_read: allocation failed\n");
            avformat_free_context(format_context);
            return failed + 1;
        }

        av_stream->avg_frame_rate = (AVRational){cases[i].fps, 1};

        stream_t stream;
        memset(&stream, 0, sizeof(stream));
        stream.format_context = format_context;
        stream.video_stream_index = 0;

        options_t options;
        memset(&options, 0, sizeof(options));
        options.exposure_sec = cases[i].exposure_sec;

        short ret = _number_of_frames_to_read(&stream, &options);
        if (ret != RTN_SUCCESS || stream.number_of_frames_to_read != cases[i].want)
        {
            printf("[" ANSI_RED "KO" ANSI_RESET
                   "] (f) _number_of_frames_to_read: %d fps, %d s | expected %u frames, got %u "
                   "(return %d)\n",
                   cases[i].fps, cases[i].exposure_sec, cases[i].want,
                   stream.number_of_frames_to_read, ret);
            failed++;
        }

        avformat_free_context(format_context);
    }

    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) _number_of_frames_to_read: test passed\n");

    return failed;
}

static int _test_check_frame_size(void)
{
    stream_t stream;
    memset(&stream, 0, sizeof(stream));
    stream.codec_context = avcodec_alloc_context3(NULL);
    if (!stream.codec_context)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET "] (f) _check_frame_size: allocation failed\n");
        return 1;
    }

    stream.codec_context->width = 7680;
    stream.codec_context->height = 4320;

    options_t options;
    memset(&options, 0, sizeof(options));

    int failed = 0;
    short too_large = 0;

    options.max_pixels = 3840 * 2160;
    if (_check_frame_size(&stream, &options, &too_large) != RTN_ERROR || too_large != 1)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _check_frame_size: 8K with a 4K limit | expected a refusal, got flag %d\n",
               too_large);
        failed++;
    }

    too_large = 0;
    options.max_pixels = 7680 * 4320;
    if (_check_frame_size(&stream, &options, &too_large) != RTN_SUCCESS || too_large != 0)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _check_frame_size: 8K with an 8K limit | expected no refusal, got flag %d\n",
               too_large);
        failed++;
    }

    avcodec_free_context(&stream.codec_context);

    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) _check_frame_size: test passed\n");

    return failed;
}

int test_stream_info(void)
{
    int failed = 0;
    failed += _test_exceeds_max_pixels();
    failed += _test_format_stream_info();
    failed += _test_frames_to_read();
    failed += _test_check_frame_size();
    return failed;
}
