/*******************************************************************

        ::          ::        +--------+-----------------------+
          ::      ::          | Author | Dmitry Novikov        |
        ::::::::::::::        | Email  | dredfort.42@gmail.com |
      ::::  ::::::  ::::      +--------+-----------------------+
    ::::::::::::::::::::::
    ::  ::::::::::::::  ::    File     | exposure.c
    ::  ::          ::  ::    Created  | 2026-12-02
          ::::  ::::          Modified | 2026-12-02

    GitHub:   https://github.com/dredfort42
    LinkedIn: https://linkedin.com/in/novikov-da

*******************************************************************/

#include "process.h"

/**
 * @brief Adds a decoded frame to the sums if it belongs to the exposure.
 *
 * The exposure starts with the first frame added (the first I-frame). It ends after frames_to_read
 * frames (exposure_sec times the frame rate the stream declares, one frame for no exposure), but
 * never lasts longer than exposure_sec seconds of real time: a camera that sends fewer frames than
 * it declares (at night, for example) or a slow network gives fewer frames to average, not a
 * longer read.
 *
 * @param process         Pointer to the process_t structure holding the exposure state, the sums
 *                        and, in image_frame, the frame converted to RGB.
 * @param now_us          The time the frame was decoded, in microseconds.
 * @param exposure_sec    The exposure time in seconds.
 * @param frames_to_read  The number of frames that makes the exposure, at most MAX_FRAMES_TO_SUM.
 *
 * @return 1 if the frame was added to the sums, 0 if the exposure is over.
 */
short exposure_add_frame(process_t* process, long long now_us, int exposure_sec,
                         unsigned int frames_to_read)
{
    if (process->exposure_done)
        return 0;

    if (process->received_frames > 0 && now_us >= process->exposure_ends_at)
    {
        process->exposure_done = 1;
        return 0;
    }

    if (process->received_frames == 0)
        process->exposure_ends_at = now_us + (long long)exposure_sec * 1000000;

    for (size_t i = 0; process->image_frame->data[0] && i < process->image_size; ++i)
        process->sum_buffer[i] += process->image_frame->data[0][i];

    process->received_frames++;
    if (process->received_frames >= frames_to_read)
        process->exposure_done = 1;

    return 1;
}

/**
 * @brief Tells whether to read more of the stream.
 *
 * Before the first frame it waits until first_frame_deadline_us; after it, until the exposure's
 * real time is over, which completes the exposure.
 *
 * @param process                  Pointer to the process_t structure holding the exposure state.
 * @param first_frame_deadline_us  Deadline for the first I-frame, in microseconds.
 * @param now_us                   The current time, in microseconds.
 *
 * @return 1 to read more, 0 to stop.
 */
short exposure_keep_reading(process_t* process, long long first_frame_deadline_us, long long now_us)
{
    if (process->exposure_done)
        return 0;

    if (process->received_frames == 0)
        return now_us < first_frame_deadline_us;

    if (now_us >= process->exposure_ends_at)
    {
        process->exposure_done = 1;
        return 0;
    }

    return 1;
}
