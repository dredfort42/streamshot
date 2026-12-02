/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | t_exposure.c
    ::  ::          ::  ::    Created  | 2026-12-02
          ::::  ::::          Modified | 2026-12-02

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include <stdio.h>
#include <string.h>

#include "process.h"
#include "utilities.h"

#define SEC 1000000LL
#define T_PIXELS 3

static uint32_t g_sums[T_PIXELS];
static uint8_t g_pixels[T_PIXELS];

static int _fail(const char* test, const char* what)
{
    printf("[" ANSI_RED "KO" ANSI_RESET "] (f) %s: %s\n", test, what);
    return 1;
}

// A process with a tiny RGB frame and empty sums, as _init_process leaves it.
static AVFrame* _init(process_t* process)
{
    memset(process, 0, sizeof(*process));
    memset(g_sums, 0, sizeof(g_sums));
    process->sum_buffer = g_sums;
    process->image_size = T_PIXELS;
    process->image_frame = av_frame_alloc();
    if (process->image_frame)
        process->image_frame->data[0] = g_pixels;
    return process->image_frame;
}

// Adds a frame whose pixels all have the given value.
static short _add(process_t* process, uint8_t value, long long now_us, int exposure,
                  unsigned int frames_to_read)
{
    memset(g_pixels, value, sizeof(g_pixels));
    return exposure_add_frame(process, now_us, exposure, frames_to_read);
}

static int _sums_are(uint32_t want)
{
    for (size_t i = 0; i < T_PIXELS; ++i)
        if (g_sums[i] != want)
            return 0;
    return 1;
}

static int _test_frame_count(void)
{
    const char* name = "exposure_add_frame: frame count";
    process_t process;
    AVFrame* frame = _init(&process);
    int failed = 0;

    // A 2 s exposure of a 1.5 fps stream: 3 frames, here all within the 2 s of real time.
    if (!_add(&process, 10, 0, 2, 3) || !_add(&process, 20, SEC / 2, 2, 3) || process.exposure_done)
        failed = _fail(name, "frames up to the count are added");
    else if (!_add(&process, 30, SEC, 2, 3) || !process.exposure_done)
        failed = _fail(name, "the last frame of the count is added and completes the exposure");
    else if (_add(&process, 40, SEC, 2, 3) || !_sums_are(60) || process.received_frames != 3)
        failed = _fail(name, "the sums hold exactly the 3 frames of the exposure");
    else if (exposure_keep_reading(&process, 60 * SEC, SEC))
        failed = _fail(name, "nothing is read after the exposure");

    av_frame_free(&frame);
    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) %s: test passed\n", name);
    return failed;
}

static int _test_real_time_cap(void)
{
    const char* name = "exposure_add_frame: real time cap";
    process_t process;
    AVFrame* frame = _init(&process);
    int failed = 0;

    // The stream declares 25 fps (50 frames in 2 s) but sends fewer: the exposure ends after 2 s.
    if (!_add(&process, 1, 10 * SEC, 2, 50) || !_add(&process, 1, 12 * SEC - 1, 2, 50))
        failed = _fail(name, "frames within 2 s of real time are added");
    else if (_add(&process, 1, 12 * SEC, 2, 50) || !process.exposure_done || !_sums_are(2))
        failed = _fail(name, "the exposure ends 2 s of real time after the first frame");

    av_frame_free(&frame);
    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) %s: test passed\n", name);
    return failed;
}

static int _test_zero_exposure(void)
{
    const char* name = "exposure_add_frame: no exposure";
    process_t process;
    AVFrame* frame = _init(&process);
    int failed = 0;

    if (!_add(&process, 7, 5 * SEC, 0, 1) || !process.exposure_done || process.received_frames != 1)
        failed = _fail(name, "the first frame alone is the snapshot");
    else if (_add(&process, 7, 5 * SEC, 0, 1) || !_sums_are(7) ||
             exposure_keep_reading(&process, 60 * SEC, 5 * SEC))
        failed = _fail(name, "nothing more is added or read");

    av_frame_free(&frame);
    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) %s: test passed\n", name);
    return failed;
}

static int _test_keep_reading(void)
{
    const char* name = "exposure_keep_reading";
    process_t process;
    AVFrame* frame = _init(&process);
    int failed = 0;

    // Before the first frame: until the I-frame deadline, which does not complete anything.
    if (!exposure_keep_reading(&process, 60 * SEC, 60 * SEC - 1))
        failed = _fail(name, "waits for the first I-frame until its deadline");
    else if (exposure_keep_reading(&process, 60 * SEC, 60 * SEC) || process.exposure_done)
        failed = _fail(name, "stops at the deadline without a complete exposure");
    else
    {
        _add(&process, 1, 1 * SEC, 5, 125);
        if (!exposure_keep_reading(&process, 60 * SEC, 6 * SEC - 1))
            failed = _fail(name, "reads on within the exposure's real time");
        else if (exposure_keep_reading(&process, 60 * SEC, 6 * SEC) || !process.exposure_done)
            failed = _fail(name, "stops when the exposure's real time is over, which completes it");
    }

    av_frame_free(&frame);
    if (!failed)
        printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) %s: test passed\n", name);
    return failed;
}

int test_exposure(void)
{
    int failed = 0;
    failed += _test_frame_count();
    failed += _test_real_time_cap();
    failed += _test_zero_exposure();
    failed += _test_keep_reading();
    return failed;
}
