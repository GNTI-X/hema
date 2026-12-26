/*
 * hema_encoder.c — Zero-FFmpeg, Zero-GPL Permissive Media Encoder for Hema
 * Video: Cisco OpenH264 (BSD-2-Clause)
 * Audio: VisualOn AAC-LC (Apache-2.0)
 * Container: Hema ISO-BMFF MP4 Muxer (MIT)
 * Color: Pure-C BT.709 BGRA -> I420 converter (MIT)
 */
#include "hema_mp4_muxer.h"

#include <wels/codec_api.h>
#include <vo-aacenc/voAAC.h>
#include <vo-aacenc/cmnMemory.h>

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int hema_internal_get_surface_pixels(
    int32_t handle,
    uint8_t** out_data,
    int32_t* out_w,
    int32_t* out_h,
    int32_t* out_stride
);

#define HEMA_MAX_ENCODERS 8
#define HEMA_RING_SLOTS 4

typedef struct {
    uint8_t* bgra;
    size_t cap;
    int32_t w;
    int32_t h;
    int32_t stride;
} HemaQueuedFrame;

typedef struct {
    int in_use;
    HemaMp4Muxer mux;
    pthread_mutex_t mux_mtx;

    /* OpenH264 Video */
    ISVCEncoder* h264;
    int32_t out_w;
    int32_t out_h;
    int32_t fps;
    int64_t v_pts;
    uint8_t* yuv_buf;
    uint8_t* nalu_scratch;
    size_t nalu_scratch_cap;

    /* VisualOn AAC-LC Audio */
    int has_audio;
    VO_AUDIO_CODECAPI aac_api;
    VO_HANDLE aac_handle;
    VO_MEM_OPERATOR mem_op;
    int16_t aac_pcm_buf[1024 * 2];
    int32_t aac_pcm_fill; /* frames (stereo pairs) */
    uint8_t aac_out_buf[8192];

    /* Background video encode worker */
    HemaQueuedFrame ring[HEMA_RING_SLOTS];
    int ring_head;
    int ring_tail;
    int ring_count;
    int worker_stop;
    int worker_err;
    int worker_started;
    pthread_t worker_thread;
    pthread_mutex_t ring_mtx;
    pthread_cond_t ring_not_empty;
    pthread_cond_t ring_not_full;
} HemaEncoder;

static HemaEncoder g_encoders[HEMA_MAX_ENCODERS];
static int32_t g_encode_threads = 0;

int32_t hema_encoder_set_threads(int32_t n) {
    if (n < 0) n = 0;
    if (n > 64) n = 64;
    g_encode_threads = n;
    return g_encode_threads;
}

static inline uint8_t clamp_u8_i32(int32_t v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return (uint8_t)v;
}

/* Pure-C BGRA (Cairo ARGB32 little-endian) -> I420 (YUV420P) BT.709 converter */
static void bgra_to_i420(
    const uint8_t* src, int32_t sw, int32_t sh, int32_t stride,
    uint8_t* y_plane, uint8_t* u_plane, uint8_t* v_plane,
    int32_t dw, int32_t dh
) {
    int32_t half_w = dw / 2;
    for (int32_t y = 0; y < dh; y++) {
        int32_t sy = (dh == sh) ? y : (y * sh) / dh;
        const uint8_t* row = src + (size_t)sy * (size_t)stride;
        uint8_t* yrow = y_plane + (size_t)y * (size_t)dw;
        for (int32_t x = 0; x < dw; x++) {
            int32_t sx = (dw == sw) ? x : (x * sw) / dw;
            const uint8_t* p = row + sx * 4;
            int32_t b = p[0], g = p[1], r = p[2];
            int32_t Y = ((47 * r + 157 * g + 16 * b + 128) >> 8) + 16;
            yrow[x] = clamp_u8_i32(Y);
        }
    }

    for (int32_t cy = 0; cy < dh / 2; cy++) {
        int32_t sy0 = (dh == sh) ? (cy * 2) : ((cy * 2) * sh) / dh;
        int32_t sy1 = (sy0 + 1 < sh) ? (sy0 + 1) : sy0;
        const uint8_t* row0 = src + (size_t)sy0 * (size_t)stride;
        const uint8_t* row1 = src + (size_t)sy1 * (size_t)stride;
        uint8_t* urow = u_plane + (size_t)cy * (size_t)half_w;
        uint8_t* vrow = v_plane + (size_t)cy * (size_t)half_w;
        for (int32_t cx = 0; cx < half_w; cx++) {
            int32_t sx0 = (dw == sw) ? (cx * 2) : ((cx * 2) * sw) / dw;
            int32_t sx1 = (sx0 + 1 < sw) ? (sx0 + 1) : sx0;
            const uint8_t* p00 = row0 + sx0 * 4;
            const uint8_t* p01 = row0 + sx1 * 4;
            const uint8_t* p10 = row1 + sx0 * 4;
            const uint8_t* p11 = row1 + sx1 * 4;
            int32_t b = (p00[0] + p01[0] + p10[0] + p11[0] + 2) >> 2;
            int32_t g = (p00[1] + p01[1] + p10[1] + p11[1] + 2) >> 2;
            int32_t r = (p00[2] + p01[2] + p10[2] + p11[2] + 2) >> 2;
            int32_t U = ((-26 * r - 87 * g + 112 * b + 128) >> 8) + 128;
            int32_t V = ((112 * r - 102 * g - 10 * b + 128) >> 8) + 128;
            urow[cx] = clamp_u8_i32(U);
            vrow[cx] = clamp_u8_i32(V);
        }
    }
}

static int encode_bgra_frame(HemaEncoder* enc, const uint8_t* bgra, int32_t sw, int32_t sh, int32_t stride) {
    int32_t w = enc->out_w;
    int32_t h = enc->out_h;
    size_t y_sz = (size_t)w * (size_t)h;
    size_t uv_sz = y_sz / 4;

    uint8_t* y_plane = enc->yuv_buf;
    uint8_t* u_plane = enc->yuv_buf + y_sz;
    uint8_t* v_plane = enc->yuv_buf + y_sz + uv_sz;

    bgra_to_i420(bgra, sw, sh, stride, y_plane, u_plane, v_plane, w, h);

    SSourcePicture pic;
    memset(&pic, 0, sizeof(pic));
    pic.iPicWidth = w;
    pic.iPicHeight = h;
    pic.iColorFormat = videoFormatI420;
    pic.iStride[0] = w;
    pic.iStride[1] = w / 2;
    pic.iStride[2] = w / 2;
    pic.pData[0] = y_plane;
    pic.pData[1] = u_plane;
    pic.pData[2] = v_plane;
    pic.uiTimeStamp = (long long)(enc->v_pts * 1000 / (enc->fps > 0 ? enc->fps : 60));

    SFrameBSInfo bs_info;
    memset(&bs_info, 0, sizeof(bs_info));
    int rv = (*enc->h264)->EncodeFrame(enc->h264, &pic, &bs_info);
    enc->v_pts++;
    if (rv != cmResultSuccess) return -1;
    if (bs_info.eFrameType == videoFrameTypeSkip) return 0;

    /* Concatenate all encoded layer NALUs into scratch buffer */
    size_t total = 0;
    for (int li = 0; li < bs_info.iLayerNum; li++) {
        SLayerBSInfo* layer = &bs_info.sLayerInfo[li];
        for (int ni = 0; ni < layer->iNalCount; ni++) {
            total += (size_t)layer->pNalLengthInByte[ni];
        }
    }
    if (total == 0) return 0;

    if (total > enc->nalu_scratch_cap) {
        size_t ncap = total + 65536;
        uint8_t* nb = (uint8_t*)realloc(enc->nalu_scratch, ncap);
        if (!nb) return -2;
        enc->nalu_scratch = nb;
        enc->nalu_scratch_cap = ncap;
    }

    size_t pos = 0;
    for (int li = 0; li < bs_info.iLayerNum; li++) {
        SLayerBSInfo* layer = &bs_info.sLayerInfo[li];
        size_t lsz = 0;
        for (int ni = 0; ni < layer->iNalCount; ni++) {
            lsz += (size_t)layer->pNalLengthInByte[ni];
        }
        memcpy(enc->nalu_scratch + pos, layer->pBsBuf, lsz);
        pos += lsz;
    }

    uint8_t is_key = (bs_info.eFrameType == videoFrameTypeIDR || bs_info.eFrameType == videoFrameTypeI) ? 1 : 0;
    pthread_mutex_lock(&enc->mux_mtx);
    int wr = hema_mp4_write_video_nalus(&enc->mux, enc->nalu_scratch, pos, is_key);
    pthread_mutex_unlock(&enc->mux_mtx);
    return wr;
}

static void* hema_video_worker_main(void* arg) {
    HemaEncoder* enc = (HemaEncoder*)arg;
    for (;;) {
        pthread_mutex_lock(&enc->ring_mtx);
        while (enc->ring_count == 0 && !enc->worker_stop) {
            pthread_cond_wait(&enc->ring_not_empty, &enc->ring_mtx);
        }
        if (enc->ring_count == 0 && enc->worker_stop) {
            pthread_mutex_unlock(&enc->ring_mtx);
            break;
        }
        HemaQueuedFrame q = enc->ring[enc->ring_head];
        enc->ring[enc->ring_head].bgra = NULL;
        enc->ring[enc->ring_head].cap = 0;
        enc->ring_head = (enc->ring_head + 1) % HEMA_RING_SLOTS;
        enc->ring_count--;
        pthread_cond_signal(&enc->ring_not_full);
        pthread_mutex_unlock(&enc->ring_mtx);

        if (q.bgra) {
            int rc = encode_bgra_frame(enc, q.bgra, q.w, q.h, q.stride);
            free(q.bgra);
            if (rc != 0) {
                pthread_mutex_lock(&enc->ring_mtx);
                enc->worker_err = rc;
                pthread_mutex_unlock(&enc->ring_mtx);
            }
        }
    }
    return NULL;
}

static void hema_drain_video_worker(HemaEncoder* enc) {
    if (!enc->worker_started) return;
    pthread_mutex_lock(&enc->ring_mtx);
    enc->worker_stop = 1;
    pthread_cond_broadcast(&enc->ring_not_empty);
    pthread_mutex_unlock(&enc->ring_mtx);
    pthread_join(enc->worker_thread, NULL);
    enc->worker_started = 0;
}

int32_t hema_encoder_open(
    const uint8_t* path, uint64_t path_len,
    int32_t out_w, int32_t out_h, int32_t fps,
    int32_t bitrate_kbps, int32_t enable_audio
) {
    int32_t slot = -1;
    for (int32_t i = 0; i < HEMA_MAX_ENCODERS; i++) {
        if (!g_encoders[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return -1;
    if (!path || path_len == 0 || path_len > 2000) return -2;

    char cpath[2048];
    memcpy(cpath, path, (size_t)path_len);
    cpath[path_len] = '\0';

    HemaEncoder* enc = &g_encoders[slot];
    memset(enc, 0, sizeof(*enc));
    enc->out_w = (out_w & ~1);
    enc->out_h = (out_h & ~1);
    enc->fps = fps > 0 ? fps : 60;
    enc->has_audio = enable_audio ? 1 : 0;

    if (hema_mp4_open(&enc->mux, cpath, enc->out_w, enc->out_h, enc->fps, enc->has_audio, 48000, 2) != 0) {
        return -3;
    }

    /* Initialize OpenH264 (BSD-2-Clause) */
    if (WelsCreateSVCEncoder(&enc->h264) != 0 || !enc->h264) {
        hema_mp4_close(&enc->mux);
        return -4;
    }

    int log_level = WELS_LOG_QUIET;
    (*enc->h264)->SetOption(enc->h264, ENCODER_OPTION_TRACE_LEVEL, &log_level);

    SEncParamExt param;
    memset(&param, 0, sizeof(param));
    (*enc->h264)->GetDefaultParams(enc->h264, &param);
    param.iUsageType = CAMERA_VIDEO_REAL_TIME;
    param.iPicWidth = enc->out_w;
    param.iPicHeight = enc->out_h;
    param.fMaxFrameRate = (float)enc->fps;
    param.iRCMode = RC_QUALITY_MODE;
    param.iTargetBitrate = (bitrate_kbps > 0 ? bitrate_kbps : 6500) * 1000;
    param.iMaxBitrate = param.iTargetBitrate * 2;
    param.iMaxQp = 24;
    param.iMinQp = 14;
    param.uiIntraPeriod = (unsigned int)(enc->fps * 2);
    param.bEnableFrameSkip = false;
    param.bEnableDenoise = false;
    param.bEnableSceneChangeDetect = true;
    param.eSpsPpsIdStrategy = CONSTANT_ID;
    param.iMultipleThreadIdc = (unsigned short)(g_encode_threads > 0 ? g_encode_threads : 4);
    param.iSpatialLayerNum = 1;
    param.sSpatialLayers[0].iVideoWidth = enc->out_w;
    param.sSpatialLayers[0].iVideoHeight = enc->out_h;
    param.sSpatialLayers[0].fFrameRate = (float)enc->fps;
    param.sSpatialLayers[0].iSpatialBitrate = param.iTargetBitrate;
    param.sSpatialLayers[0].iMaxSpatialBitrate = param.iMaxBitrate;
    param.sSpatialLayers[0].sSliceArgument.uiSliceMode = SM_SINGLE_SLICE;

    if ((*enc->h264)->InitializeExt(enc->h264, &param) != cmResultSuccess) {
        WelsDestroySVCEncoder(enc->h264);
        hema_mp4_close(&enc->mux);
        return -5;
    }

    size_t yuv_sz = (size_t)enc->out_w * (size_t)enc->out_h * 3 / 2;
    enc->yuv_buf = (uint8_t*)malloc(yuv_sz);
    if (!enc->yuv_buf) {
        (*enc->h264)->Uninitialize(enc->h264);
        WelsDestroySVCEncoder(enc->h264);
        hema_mp4_close(&enc->mux);
        return -6;
    }

    /* Initialize VisualOn AAC-LC (Apache-2.0) */
    if (enc->has_audio) {
        voGetAACEncAPI(&enc->aac_api);
        enc->mem_op.Alloc = cmnMemAlloc;
        enc->mem_op.Copy = cmnMemCopy;
        enc->mem_op.Free = cmnMemFree;
        enc->mem_op.Set = cmnMemSet;
        enc->mem_op.Check = cmnMemCheck;

        VO_CODEC_INIT_USERDATA ud;
        memset(&ud, 0, sizeof(ud));
        ud.memflag = VO_IMF_USERMEMOPERATOR;
        ud.memData = &enc->mem_op;

        if (enc->aac_api.Init(&enc->aac_handle, VO_AUDIO_CodingAAC, &ud) != VO_ERR_NONE) {
            enc->has_audio = 0;
        } else {
            AACENC_PARAM ap;
            ap.sampleRate = 48000;
            ap.bitRate = 192000;
            ap.nChannels = 2;
            ap.adtsUsed = 0; /* Raw AAC-LC frames for MP4 */
            enc->aac_api.SetParam(enc->aac_handle, VO_PID_AAC_ENCPARAM, &ap);
        }
    }

    pthread_mutex_init(&enc->mux_mtx, NULL);
    pthread_mutex_init(&enc->ring_mtx, NULL);
    pthread_cond_init(&enc->ring_not_empty, NULL);
    pthread_cond_init(&enc->ring_not_full, NULL);

    enc->in_use = 1;
    if (pthread_create(&enc->worker_thread, NULL, hema_video_worker_main, enc) == 0) {
        enc->worker_started = 1;
    }
    return slot;
}

int32_t hema_encoder_write_surface(int32_t enc_handle, int32_t surface_handle) {
    if (enc_handle < 0 || enc_handle >= HEMA_MAX_ENCODERS || !g_encoders[enc_handle].in_use) return -1;
    HemaEncoder* enc = &g_encoders[enc_handle];

    uint8_t* bgra = NULL;
    int32_t sw = 0, sh = 0, stride = 0;
    if (hema_internal_get_surface_pixels(surface_handle, &bgra, &sw, &sh, &stride) != 0) return -2;

    if (!enc->worker_started) {
        return encode_bgra_frame(enc, bgra, sw, sh, stride);
    }

    size_t bytes = (size_t)stride * (size_t)sh;
    uint8_t* copy = (uint8_t*)malloc(bytes);
    if (!copy) return -3;
    memcpy(copy, bgra, bytes);

    pthread_mutex_lock(&enc->ring_mtx);
    while (enc->ring_count >= HEMA_RING_SLOTS) {
        pthread_cond_wait(&enc->ring_not_full, &enc->ring_mtx);
    }
    int err = enc->worker_err;
    enc->ring[enc->ring_tail].bgra = copy;
    enc->ring[enc->ring_tail].cap = bytes;
    enc->ring[enc->ring_tail].w = sw;
    enc->ring[enc->ring_tail].h = sh;
    enc->ring[enc->ring_tail].stride = stride;
    enc->ring_tail = (enc->ring_tail + 1) % HEMA_RING_SLOTS;
    enc->ring_count++;
    pthread_cond_signal(&enc->ring_not_empty);
    pthread_mutex_unlock(&enc->ring_mtx);
    return err;
}

static void flush_aac_block(HemaEncoder* enc) {
    VO_CODECBUFFER in_buf;
    VO_CODECBUFFER out_buf;
    VO_AUDIO_OUTPUTINFO out_info;
    memset(&in_buf, 0, sizeof(in_buf));
    memset(&out_buf, 0, sizeof(out_buf));
    memset(&out_info, 0, sizeof(out_info));

    in_buf.Buffer = (unsigned char*)enc->aac_pcm_buf;
    in_buf.Length = 1024 * 2 * sizeof(int16_t);
    enc->aac_api.SetInputData(enc->aac_handle, &in_buf);

    out_buf.Buffer = enc->aac_out_buf;
    out_buf.Length = sizeof(enc->aac_out_buf);
    if (enc->aac_api.GetOutputData(enc->aac_handle, &out_buf, &out_info) == VO_ERR_NONE && out_buf.Length > 0) {
        pthread_mutex_lock(&enc->mux_mtx);
        hema_mp4_write_audio_frame(&enc->mux, out_buf.Buffer, (uint32_t)out_buf.Length);
        pthread_mutex_unlock(&enc->mux_mtx);
    }
    enc->aac_pcm_fill = 0;
}

int32_t hema_encoder_write_audio_f32(
    int32_t enc_handle,
    const float* interleaved_lr,
    uint64_t num_frames
) {
    if (enc_handle < 0 || enc_handle >= HEMA_MAX_ENCODERS || !g_encoders[enc_handle].in_use) return -1;
    HemaEncoder* enc = &g_encoders[enc_handle];
    if (!enc->has_audio || !interleaved_lr || num_frames == 0) return 0;

    for (uint64_t i = 0; i < num_frames; i++) {
        float fl = interleaved_lr[i * 2 + 0];
        float fr = interleaved_lr[i * 2 + 1];
        if (fl > 1.0f) fl = 1.0f; else if (fl < -1.0f) fl = -1.0f;
        if (fr > 1.0f) fr = 1.0f; else if (fr < -1.0f) fr = -1.0f;
        enc->aac_pcm_buf[enc->aac_pcm_fill * 2 + 0] = (int16_t)(fl * 32767.0f);
        enc->aac_pcm_buf[enc->aac_pcm_fill * 2 + 1] = (int16_t)(fr * 32767.0f);
        enc->aac_pcm_fill++;
        if (enc->aac_pcm_fill >= 1024) {
            flush_aac_block(enc);
        }
    }
    return 0;
}

int32_t hema_encoder_close(int32_t enc_handle) {
    if (enc_handle < 0 || enc_handle >= HEMA_MAX_ENCODERS || !g_encoders[enc_handle].in_use) return -1;
    HemaEncoder* enc = &g_encoders[enc_handle];

    hema_drain_video_worker(enc);

    if (enc->has_audio) {
        if (enc->aac_pcm_fill > 0) {
            memset(enc->aac_pcm_buf + enc->aac_pcm_fill * 2, 0, (size_t)(1024 - enc->aac_pcm_fill) * 2 * sizeof(int16_t));
            flush_aac_block(enc);
        }
        if (enc->aac_handle) {
            enc->aac_api.Uninit(enc->aac_handle);
            enc->aac_handle = NULL;
        }
    }

    if (enc->h264) {
        (*enc->h264)->Uninitialize(enc->h264);
        WelsDestroySVCEncoder(enc->h264);
        enc->h264 = NULL;
    }

    hema_mp4_close(&enc->mux);

    free(enc->yuv_buf);
    free(enc->nalu_scratch);
    pthread_mutex_destroy(&enc->mux_mtx);
    pthread_mutex_destroy(&enc->ring_mtx);
    pthread_cond_destroy(&enc->ring_not_empty);
    pthread_cond_destroy(&enc->ring_not_full);
    memset(enc, 0, sizeof(*enc));
    return 0;
}
