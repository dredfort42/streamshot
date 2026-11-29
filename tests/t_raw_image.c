/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | t_raw_image.c
    ::  ::          ::  ::    Created  | 2026-11-29
          ::::  ::::          Modified | 2026-11-29

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include <stdio.h>
#include <string.h>

#include "errors.h"
#include "process.h"
#include "stream.h"
#include "utilities.h"

#define T_WIDTH 4
#define T_HEIGHT 2
#define T_SIZE (T_WIDTH * T_HEIGHT * RGB_BYTES_PER_PIXEL)
#define T_FRAMES 2

image_t* _init_raw_image(const process_t* process, const stream_t* stream,
                         const options_t* options);

int test_raw_image(void)
{
    unsigned long long sum_buffer[T_SIZE];
    for (size_t i = 0; i < T_SIZE; ++i) sum_buffer[i] = i * T_FRAMES;

    process_t process;
    memset(&process, 0, sizeof(process));
    process.image_frame = av_frame_alloc();
    process.image_size = T_SIZE;
    process.sum_buffer = sum_buffer;

    // The codec context reports a different size, as after a resolution change mid-stream.
    stream_t stream;
    memset(&stream, 0, sizeof(stream));
    stream.codec_context = avcodec_alloc_context3(NULL);
    stream.number_of_frames_to_read = T_FRAMES;

    options_t options;
    memset(&options, 0, sizeof(options));

    image_t* image = NULL;
    int failed = 0;
    if (!process.image_frame || !stream.codec_context)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET "] (f) test_raw_image: memory allocation failed\n");
        failed = 1;
        goto end;
    }

    process.image_frame->width = T_WIDTH;
    process.image_frame->height = T_HEIGHT;
    stream.codec_context->width = T_WIDTH * 2;
    stream.codec_context->height = T_HEIGHT * 2;

    image = _init_raw_image(&process, &stream, &options);
    failed = !image || image->width != T_WIDTH || image->height != T_HEIGHT ||
             image->size != T_SIZE;
    for (size_t i = 0; !failed && i < T_SIZE; ++i) failed = image->data[i] != i;

    if (failed)
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _init_raw_image: image frame size test failed | expected %dx%d average\n",
               T_WIDTH, T_HEIGHT);
    else
        printf("[" ANSI_GREEN "OK" ANSI_RESET
               "] (f) _init_raw_image: image frame size test passed | expected %dx%d average\n",
               T_WIDTH, T_HEIGHT);

end:
    free_image(image);
    av_frame_free(&process.image_frame);
    avcodec_free_context(&stream.codec_context);
    return failed;
}
