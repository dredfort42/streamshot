/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | t_scale_image.c
    ::  ::          ::  ::    Created  | 2026-11-29
          ::::  ::::          Modified | 2026-11-29

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "errors.h"
#include "options.h"
#include "process.h"
#include "utilities.h"

short _get_scaled_size(int src_width, int src_height, float scale_factor, int* dst_width,
                       int* dst_height);
short _scale_image(image_t* raw_image, const options_t* options);

static int test_scaled_size(int src_width, int src_height, float scale_factor, int expected_width,
                            int expected_height)
{
    int width = 0;
    int height = 0;
    if (_get_scaled_size(src_width, src_height, scale_factor, &width, &height) ||
        width != expected_width || height != expected_height)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _get_scaled_size: %dx%d * %.1f -> %dx%d | expected %dx%d\n",
               src_width, src_height, scale_factor, width, height, expected_width,
               expected_height);
        return 1;
    }

    printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) _get_scaled_size: %dx%d * %.1f -> %dx%d\n",
           src_width, src_height, scale_factor, width, height);
    return 0;
}

static int test_invalid_arguments(void)
{
    int width = 0;
    int height = 0;
    if (_get_scaled_size(0, 1080, 1.0f, &width, &height) != RTN_ERROR ||
        _get_scaled_size(1920, 0, 1.0f, &width, &height) != RTN_ERROR ||
        _get_scaled_size(1920, 1080, 1.0f, NULL, &height) != RTN_ERROR ||
        _get_scaled_size(1920, 1080, 1.0f, &width, NULL) != RTN_ERROR)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _get_scaled_size: invalid arguments test failed | expected error\n");
        return 1;
    }

    printf("[" ANSI_GREEN "OK" ANSI_RESET
           "] (f) _get_scaled_size: invalid arguments test passed | expected error\n");
    return 0;
}

static int test_scale_image_limit(int src_width, int src_height, float scale_factor,
                                  int expected_width, int expected_height)
{
    size_t size = (size_t)src_width * src_height * RGB_BYTES_PER_PIXEL;
    image_t* image = (image_t*)malloc(sizeof(image_t));
    uint8_t* data = (uint8_t*)calloc(size, sizeof(uint8_t));
    if (!image || !data)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) test_scale_image_limit: memory allocation failed\n");
        free(image);
        free(data);
        return 1;
    }

    image->data = data;
    image->size = size;
    image->width = src_width;
    image->height = src_height;

    options_t options;
    memset(&options, 0, sizeof(options));
    options.scale_factor = scale_factor;
    options.image_quality = DEFAULT_IMAGE_QUALITY;

    if (_scale_image(image, &options) || image->width != expected_width ||
        image->height != expected_height ||
        image->size != (size_t)expected_width * expected_height * RGB_BYTES_PER_PIXEL)
    {
        printf("[" ANSI_RED "KO" ANSI_RESET
               "] (f) _scale_image: %dx%d * %.1f -> %dx%d | expected %dx%d\n",
               src_width, src_height, options.scale_factor, image->width, image->height,
               expected_width, expected_height);
        free_image(image);
        return 1;
    }

    printf("[" ANSI_GREEN "OK" ANSI_RESET "] (f) _scale_image: %dx%d * %.1f -> %dx%d\n",
           src_width, src_height, options.scale_factor, image->width, image->height);
    free_image(image);
    return 0;
}

int test_scale_image(void)
{
    int failed = 0;
    failed += test_scaled_size(1280, 720, 2.0f, 2560, 1440);
    failed += test_scaled_size(1920, 1080, 0.5f, 960, 540);
    failed += test_scaled_size(1920, 1080, 10.0f, 3840, 2160);
    failed += test_scaled_size(1440, 1080, 10.0f, 2880, 2160);
    failed += test_scaled_size(2560, 1080, 10.0f, 3840, 1620);
    failed += test_scaled_size(3840, 2160, 2.0f, 3840, 2160);
    failed += test_scaled_size(4000, 3000, 1.0f, 4000, 3000);
    failed += test_scaled_size(4000, 3000, 2.0f, 4000, 3000);
    failed += test_scaled_size(4000, 3000, 0.5f, 2000, 1500);
    failed += test_invalid_arguments();
    failed += test_scale_image_limit(960, 540, MAX_SCALE_FACTOR, 3840, 2160);
    failed += test_scale_image_limit(1920, 50, 4.0f, 3840, 100); // narrow: below the minimum after the limit
    return failed;
}
