/*
 * hema_video_in.c — Zero-FFmpeg Video-In ABI Stub (MIT License)
 * Keeps Hema 100% free of FFmpeg / GPL dependencies.
 */
#include <stdint.h>

int32_t hema_video_open(const uint8_t* path, uint64_t path_len) {
    (void)path;
    (void)path_len;
    return -1;
}

int32_t hema_video_draw_frame(
    int32_t surf_handle, int32_t vid_handle, double time_s,
    double x, double y, double w, double h, double radius, double alpha
) {
    (void)surf_handle; (void)vid_handle; (void)time_s;
    (void)x; (void)y; (void)w; (void)h; (void)radius; (void)alpha;
    return -1;
}

int32_t hema_video_close(int32_t vid_handle) {
    (void)vid_handle;
    return 0;
}
