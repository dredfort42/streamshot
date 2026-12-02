/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | process.c
    ::  ::          ::  ::    Created  | 2025-06-16
          ::::  ::::          Modified | 2026-12-02

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include "process.h"

#include <unistd.h>

#include "errors.h"
#include "libavutil/imgutils.h"
#include "stream.h"
#include "utilities.h"

/**
 * @brief Initializes a process_t structure for video frame processing.
 *
 * This function allocates and initializes all necessary resources for processing
 * video frames from the given stream, including AVPacket, AVFrame structures,
 * image buffer, and sum buffer. It performs validation on input arguments and
 * handles allocation failures gracefully by cleaning up any partially allocated
 * resources. The function also sets up the image frame with the correct width,
 * height, and pixel format, and prepares the buffer for RGB24 image data.
 *
 * @param stream   Pointer to the stream_t structure containing codec context and stream index.
 * @param options  Pointer to the options_t structure containing configuration options.
 *
 * @return Pointer to the initialized process_t structure on success, or NULL on failure.
 */
process_t* _init_process(const stream_t* stream, const options_t* options)
{
    if (!stream || !stream->codec_context || stream->video_stream_index < 0 || !options)
    {
        write_msg_to_fd(STDERR_FILENO, "(f) _init_process | " ERROR_INVALID_ARGUMENTS "\n");
        return NULL;
    }

    process_t* process = (process_t*)malloc(sizeof(process_t));
    if (!process)
    {
        write_msg_to_fd(STDERR_FILENO, "(f) _init_process | " ERROR_FAILED_TO_ALLOCATE_MEMORY "\n");
        return NULL;
    }

    process->av_packet = NULL;
    process->video_frame = NULL;
    process->image_frame = NULL;
    process->buffer = NULL;
    process->sum_buffer = NULL;
    process->image_size = 0;
    process->received_frames = 0;
    process->exposure_ends_at = 0;
    process->exposure_done = 0;
    process->got_first_i_frame = 0;
    process->stream_read_status = 0;

    process->av_packet = av_packet_alloc();
    if (!process->av_packet)
    {
        write_msg_to_fd(STDERR_FILENO, "(f) _init_process | " ERROR_FAILED_TO_ALLOCATE_PACKET "\n");
        goto error;
    }

    process->video_frame = av_frame_alloc();
    if (!process->video_frame)
    {
        write_msg_to_fd(STDERR_FILENO,
                        "(f) _init_process | " ERROR_FAILED_TO_ALLOCATE_VIDEO_FRAME "\n");
        goto error;
    }

    process->image_frame = av_frame_alloc();
    if (!process->image_frame)
    {
        write_msg_to_fd(STDERR_FILENO,
                        "(f) _init_process | " ERROR_FAILED_TO_ALLOCATE_IMAGE_FRAME "\n");
        goto error;
    }

    process->image_frame->width = stream->codec_context->width;
    process->image_frame->height = stream->codec_context->height;

    int size = av_image_get_buffer_size(AV_PIX_FMT_RGB24, process->image_frame->width,
                                        process->image_frame->height, 1);
    if (size < 0)
    {
        write_msg_to_fd(STDERR_FILENO, "(f) _init_process | " ERROR_FAILED_TO_GET_IMAGE_SIZE "\n");
        goto error;
    }

    process->image_size = (size_t)size;

    process->buffer = (uint8_t*)av_malloc(process->image_size * sizeof(uint8_t));
    if (!process->buffer)
    {
        write_msg_to_fd(STDERR_FILENO, "(f) _init_process | " ERROR_FAILED_TO_ALLOCATE_BUFFER "\n");
        goto error;
    }

    if ((ssize_t)process->image_size !=
        (ssize_t)av_image_fill_arrays(
            process->image_frame->data, process->image_frame->linesize, process->buffer,
            AV_PIX_FMT_RGB24, stream->codec_context->width, stream->codec_context->height, 1))
    {
        write_msg_to_fd(STDERR_FILENO,
                        "(f) _init_process | " ERROR_FAILED_TO_FILL_IMAGE_ARRAYS "\n");
        goto error;
    }

    process->sum_buffer = (uint32_t*)calloc(process->image_size, sizeof(uint32_t));
    if (!process->sum_buffer)
    {
        write_msg_to_fd(STDERR_FILENO,
                        "(f) _init_process | " ERROR_FAILED_TO_ALLOCATE_SUM_BUFFER "\n");
        goto error;
    }

    process->received_frames = 0;
    process->got_first_i_frame = 0;
    process->stream_read_status = 0;

    if (options->debug)
        printf(ANSI_BLUE "Debug:" ANSI_RESET
                         " Initialized processing structures for video stream index: %d\n",
               stream->video_stream_index);

    return process;

error:
    free_process(process);
    return NULL;
}

/**
 * @brief Frees all resources associated with a process_t structure.
 *
 * This function releases memory and resources allocated for the given process,
 * including AVPacket, AVFrame, and custom buffers. It safely handles NULL pointers
 * and ensures that all internal allocations are properly freed before freeing the
 * process structure itself.
 *
 * @param process Pointer to the process_t structure to be freed. If NULL, the function does
 * nothing.
 */
void free_process(process_t* process)
{
    if (!process)
        return;

    if (process->av_packet)
        av_packet_free(&process->av_packet);
    if (process->video_frame)
        av_frame_free(&process->video_frame);
    if (process->image_frame)
        av_frame_free(&process->image_frame);
    if (process->buffer)
        av_free(process->buffer);
    if (process->sum_buffer)
        free(process->sum_buffer);

    free(process);
    process = NULL;
}
