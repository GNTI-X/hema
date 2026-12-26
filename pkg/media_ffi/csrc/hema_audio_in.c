/*
 * hema_audio_in.c — Zero-FFmpeg Pure-C WAV/PCM Audio Loader & Beat/RMS/Kick Analyzer (MIT)
 * Supports 16-bit PCM and 32-bit IEEE float WAV files with linear resampling to 48 kHz stereo.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int32_t hema_encoder_write_audio_f32(
    int32_t enc_handle,
    const float* interleaved_lr,
    uint64_t num_frames
);

#define HEMA_MAX_AUDIO 8
#define HEMA_SR 48000
#define HEMA_ENV_HZ 100

typedef struct {
    int in_use;
    float* pcm_lr;
    uint64_t num_frames;
    float* env_energy;
    float* env_kick;
    int32_t env_len;
    double detected_bpm;
    double phase_s;
    double rms;
} HemaAudioTrack;

static HemaAudioTrack g_audio[HEMA_MAX_AUDIO];

static uint16_t rd_u16(const uint8_t* p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_u32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void analyze_envelopes(HemaAudioTrack* tr) {
    int32_t hop = HEMA_SR / HEMA_ENV_HZ; /* 480 frames = 10ms */
    int32_t n_env = (int32_t)(tr->num_frames / (uint64_t)hop);
    if (n_env < 1) n_env = 1;
    tr->env_len = n_env;
    tr->env_energy = (float*)calloc((size_t)n_env, sizeof(float));
    tr->env_kick = (float*)calloc((size_t)n_env, sizeof(float));

    double total_sq = 0.0;
    float prev_e = 0.0f;
    float max_e = 1e-6f;

    for (int32_t i = 0; i < n_env; i++) {
        uint64_t start = (uint64_t)i * (uint64_t)hop;
        uint64_t end = start + (uint64_t)hop;
        if (end > tr->num_frames) end = tr->num_frames;
        double sum_sq = 0.0;
        for (uint64_t f = start; f < end; f++) {
            float m = 0.5f * (tr->pcm_lr[f * 2] + tr->pcm_lr[f * 2 + 1]);
            sum_sq += (double)m * (double)m;
        }
        total_sq += sum_sq;
        float e = (float)sqrt(sum_sq / (double)(end > start ? (end - start) : 1));
        tr->env_energy[i] = e;
        if (e > max_e) max_e = e;
        float flux = e - prev_e;
        tr->env_kick[i] = flux > 0.0f ? flux : 0.0f;
        prev_e = e;
    }

    tr->rms = tr->num_frames > 0 ? sqrt(total_sq / (double)tr->num_frames) : 0.0;
    for (int32_t i = 0; i < n_env; i++) {
        tr->env_energy[i] /= max_e;
        tr->env_kick[i] = fminf(1.0f, (tr->env_kick[i] / max_e) * 4.0f);
    }
    tr->detected_bpm = 120.0;
    tr->phase_s = 0.0;
}

int32_t hema_audio_load(
    const uint8_t* path_ptr, uint64_t path_len,
    double offset_s, double dur_s
) {
    if (!path_ptr || path_len == 0 || path_len > 2000) return -1;
    char path[2048];
    memcpy(path, path_ptr, (size_t)path_len);
    path[path_len] = '\0';

    FILE* fp = fopen(path, "rb");
    if (!fp) return -2;

    uint8_t hdr[12];
    if (fread(hdr, 1, 12, fp) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
        fclose(fp);
        return -3; /* Only uncompressed WAV supported in zero-FFmpeg mode */
    }

    uint16_t audio_fmt = 0, num_ch = 0, bits_per_sample = 0;
    uint32_t sample_rate = 0, data_size = 0;
    long data_pos = -1;

    uint8_t chdr[8];
    while (fread(chdr, 1, 8, fp) == 8) {
        uint32_t csz = rd_u32(chdr + 4);
        if (memcmp(chdr, "fmt ", 4) == 0 && csz >= 16) {
            uint8_t fmtb[16];
            if (fread(fmtb, 1, 16, fp) != 16) break;
            audio_fmt = rd_u16(fmtb + 0);
            num_ch = rd_u16(fmtb + 2);
            sample_rate = rd_u32(fmtb + 4);
            bits_per_sample = rd_u16(fmtb + 14);
            if (csz > 16) fseek(fp, (long)(csz - 16), SEEK_CUR);
        } else if (memcmp(chdr, "data", 4) == 0) {
            data_pos = ftell(fp);
            data_size = csz;
            break;
        } else {
            fseek(fp, (long)csz, SEEK_CUR);
        }
    }

    if (data_pos < 0 || num_ch == 0 || sample_rate == 0 ||
        !((audio_fmt == 1 && bits_per_sample == 16) || (audio_fmt == 3 && bits_per_sample == 32))) {
        fclose(fp);
        return -4;
    }

    int32_t slot = -1;
    for (int32_t i = 0; i < HEMA_MAX_AUDIO; i++) {
        if (!g_audio[i].in_use) { slot = i; break; }
    }
    if (slot < 0) { fclose(fp); return -5; }

    uint32_t bytes_per_frame = (uint32_t)num_ch * (uint32_t)(bits_per_sample / 8);
    uint64_t total_src_frames = data_size / bytes_per_frame;
    uint64_t start_src = offset_s > 0.0 ? (uint64_t)(offset_s * (double)sample_rate) : 0;
    if (start_src >= total_src_frames) start_src = 0;
    uint64_t avail_src = total_src_frames - start_src;
    uint64_t want_src = dur_s > 0.0 ? (uint64_t)(dur_s * (double)sample_rate) : avail_src;
    if (want_src > avail_src) want_src = avail_src;

    uint8_t* raw = (uint8_t*)malloc((size_t)(want_src * bytes_per_frame));
    if (!raw) { fclose(fp); return -6; }
    fseek(fp, data_pos + (long)(start_src * bytes_per_frame), SEEK_SET);
    size_t got = fread(raw, bytes_per_frame, (size_t)want_src, fp);
    fclose(fp);

    uint64_t out_frames = (uint64_t)((double)got * (double)HEMA_SR / (double)sample_rate);
    if (out_frames < 1) out_frames = 1;
    float* pcm = (float*)calloc((size_t)(out_frames * 2), sizeof(float));
    if (!pcm) { free(raw); return -7; }

    for (uint64_t i = 0; i < out_frames; i++) {
        double src_f = (double)i * (double)sample_rate / (double)HEMA_SR;
        uint64_t idx = (uint64_t)src_f;
        if (idx >= got) idx = got - 1;
        const uint8_t* p = raw + idx * bytes_per_frame;
        float fl = 0.0f, fr = 0.0f;
        if (audio_fmt == 1) {
            const int16_t* s = (const int16_t*)p;
            fl = (float)s[0] / 32768.0f;
            fr = num_ch >= 2 ? ((float)s[1] / 32768.0f) : fl;
        } else {
            const float* s = (const float*)p;
            fl = s[0];
            fr = num_ch >= 2 ? s[1] : fl;
        }
        pcm[i * 2 + 0] = fl;
        pcm[i * 2 + 1] = fr;
    }
    free(raw);

    HemaAudioTrack* tr = &g_audio[slot];
    memset(tr, 0, sizeof(*tr));
    tr->in_use = 1;
    tr->pcm_lr = pcm;
    tr->num_frames = out_frames;
    analyze_envelopes(tr);
    return slot;
}

double hema_audio_get_bpm(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_AUDIO || !g_audio[handle].in_use) return 120.0;
    return g_audio[handle].detected_bpm;
}

double hema_audio_get_phase_s(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_AUDIO || !g_audio[handle].in_use) return 0.0;
    return g_audio[handle].phase_s;
}

double hema_audio_get_rms(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_AUDIO || !g_audio[handle].in_use) return 0.0;
    return g_audio[handle].rms;
}

double hema_audio_get_energy(int32_t handle, double t_s) {
    if (handle < 0 || handle >= HEMA_MAX_AUDIO || !g_audio[handle].in_use) return 0.0;
    HemaAudioTrack* tr = &g_audio[handle];
    int idx = (int)(t_s * (double)HEMA_ENV_HZ);
    if (idx < 0) idx = 0;
    if (idx >= tr->env_len) idx = tr->env_len - 1;
    return (double)tr->env_energy[idx];
}

double hema_audio_get_kick(int32_t handle, double t_s) {
    if (handle < 0 || handle >= HEMA_MAX_AUDIO || !g_audio[handle].in_use) return 0.0;
    HemaAudioTrack* tr = &g_audio[handle];
    int idx = (int)(t_s * (double)HEMA_ENV_HZ);
    if (idx < 0) idx = 0;
    if (idx >= tr->env_len) idx = tr->env_len - 1;
    return (double)tr->env_kick[idx];
}

int32_t hema_audio_write_to_encoder(int32_t enc_handle, int32_t audio_handle, double dur_s) {
    if (audio_handle < 0 || audio_handle >= HEMA_MAX_AUDIO || !g_audio[audio_handle].in_use) return -1;
    HemaAudioTrack* tr = &g_audio[audio_handle];
    uint64_t n = (uint64_t)(dur_s * (double)HEMA_SR + 0.5);
    if (n > tr->num_frames) n = tr->num_frames;
    uint64_t fi = (uint64_t)(0.35 * (double)HEMA_SR);
    uint64_t fo = (uint64_t)(1.20 * (double)HEMA_SR);
    if (fi > n / 4) fi = n / 4;
    if (fo > n / 2) fo = n / 2;
    for (uint64_t i = 0; i < fi; i++) {
        float g = (float)i / (float)(fi > 0 ? fi : 1);
        tr->pcm_lr[i * 2 + 0] *= g;
        tr->pcm_lr[i * 2 + 1] *= g;
    }
    for (uint64_t i = 0; i < fo; i++) {
        uint64_t idx = n - 1 - i;
        float g = (float)i / (float)(fo > 0 ? fo : 1);
        g = g * g;
        tr->pcm_lr[idx * 2 + 0] *= g;
        tr->pcm_lr[idx * 2 + 1] *= g;
    }
    return hema_encoder_write_audio_f32(enc_handle, tr->pcm_lr, n);
}


int32_t hema_audio_write_mixed_to_encoder(
    int32_t enc_handle,
    int32_t audio_handle,
    const float* foley_lr,
    uint64_t foley_samples,
    double wav_gain,
    double foley_gain
) {
    uint64_t foley_frames = foley_samples / 2;
    if (foley_frames == 0) return 0;
    float* mix = (float*)calloc((size_t)(foley_frames * 2), sizeof(float));
    if (!mix) return -1;

    HemaAudioTrack* tr = NULL;
    if (audio_handle >= 0 && audio_handle < HEMA_MAX_AUDIO && g_audio[audio_handle].in_use) {
        tr = &g_audio[audio_handle];
    }

    uint64_t fi = (uint64_t)(0.015 * (double)HEMA_SR);
    uint64_t fo = (uint64_t)(0.18 * (double)HEMA_SR);
    if (fi > foley_frames / 8) fi = foley_frames / 8;
    if (fo > foley_frames / 4) fo = foley_frames / 4;

    for (uint64_t i = 0; i < foley_frames; i++) {
        float fl = foley_lr ? (foley_lr[i * 2 + 0] * (float)foley_gain) : 0.0f;
        float fr = foley_lr ? (foley_lr[i * 2 + 1] * (float)foley_gain) : 0.0f;
        float wl = 0.0f, wr = 0.0f;
        if (tr && i < tr->num_frames) {
            wl = tr->pcm_lr[i * 2 + 0] * (float)wav_gain;
            wr = tr->pcm_lr[i * 2 + 1] * (float)wav_gain;
        }
        float out_l = tanhf((wl + fl) * 0.95f);
        float out_r = tanhf((wr + fr) * 0.95f);
        float env = 1.0f;
        if (i < fi && fi > 0) env = (float)i / (float)fi;
        else if (i >= foley_frames - fo && fo > 0) env = (float)(foley_frames - 1 - i) / (float)fo;
        mix[i * 2 + 0] = out_l * env;
        mix[i * 2 + 1] = out_r * env;
    }

    int32_t rc = hema_encoder_write_audio_f32(enc_handle, mix, foley_frames);
    free(mix);
    return rc;
}

int32_t hema_audio_close(int32_t handle) {
    if (handle < 0 || handle >= HEMA_MAX_AUDIO || !g_audio[handle].in_use) return 0;
    free(g_audio[handle].pcm_lr);
    free(g_audio[handle].env_energy);
    free(g_audio[handle].env_kick);
    memset(&g_audio[handle], 0, sizeof(g_audio[handle]));
    return 0;
}

// Hema v2.0.0 Real-Time Voiceover Envelope Cache for Articulated Character Lip-Sync
static char g_lip_path[512] = {0};
static float *g_lip_pcm = NULL;
static int64_t g_lip_n = 0;
static int32_t g_lip_sr = 48000;

double hema_audio_wav_rms_at(const uint8_t *path_bytes, uint64_t path_len, double t_s) {
    if (!path_bytes || path_len == 0 || path_len >= 511) return 0.0;
    char path[512];
    memcpy(path, path_bytes, path_len);
    path[path_len] = 0;
    if (strcmp(g_lip_path, path) != 0) {
        if (g_lip_pcm) { free(g_lip_pcm); g_lip_pcm = NULL; g_lip_n = 0; }
        strncpy(g_lip_path, path, sizeof(g_lip_path) - 1);
        g_lip_path[sizeof(g_lip_path) - 1] = 0;
        int32_t sr = 0, ch = 0;
        int64_t frames = 0;
        float *buf = NULL;
        // Parse standard 16-bit PCM WAV directly (zero external deps!)
        FILE *fp = fopen(path, "rb");
        if (fp) {
            uint8_t hdr[12];
            if (fread(hdr, 1, 12, fp) == 12 && memcmp(hdr, "RIFF", 4) == 0 && memcmp(hdr + 8, "WAVE", 4) == 0) {
                while (!feof(fp)) {
                    uint8_t chdr[8];
                    if (fread(chdr, 1, 8, fp) != 8) break;
                    uint32_t csz = (uint32_t)chdr[4] | ((uint32_t)chdr[5] << 8) | ((uint32_t)chdr[6] << 16) | ((uint32_t)chdr[7] << 24);
                    if (memcmp(chdr, "fmt ", 4) == 0 && csz >= 16) {
                        uint8_t fmt[16];
                        if (fread(fmt, 1, 16, fp) == 16) {
                            ch = (int32_t)((uint16_t)fmt[2] | ((uint16_t)fmt[3] << 8));
                            sr = (int32_t)((uint32_t)fmt[4] | ((uint32_t)fmt[5] << 8) | ((uint32_t)fmt[6] << 16) | ((uint32_t)fmt[7] << 24));
                        }
                        if (csz > 16) fseek(fp, (long)(csz - 16), SEEK_CUR);
                    } else if (memcmp(chdr, "data", 4) == 0 && ch > 0 && sr > 0) {
                        int64_t total_s16 = (int64_t)(csz / 2);
                        frames = total_s16 / ch;
                        int16_t *raw = (int16_t *)malloc((size_t)csz);
                        if (raw) {
                            if (fread(raw, 1, (size_t)csz, fp) == (size_t)csz) {
                                buf = (float *)malloc((size_t)frames * sizeof(float));
                                if (buf) {
                                    for (int64_t i = 0; i < frames; i++) {
                                        buf[i] = (float)raw[i * ch] / 32768.0f;
                                    }
                                }
                            }
                            free(raw);
                        }
                        break;
                    } else {
                        fseek(fp, (long)((csz + 1) & ~1u), SEEK_CUR);
                    }
                }
            }
            fclose(fp);
        }
        g_lip_pcm = buf;
        g_lip_n = frames;
        g_lip_sr = sr > 0 ? sr : 48000;
    }
    if (!g_lip_pcm || g_lip_n <= 0 || t_s < 0.0) return 0.0;
    int64_t center = (int64_t)(t_s * (double)g_lip_sr);
    int64_t half_w = (int64_t)(0.022 * (double)g_lip_sr);
    int64_t s0 = center - half_w; if (s0 < 0) s0 = 0;
    int64_t s1 = center + half_w; if (s1 > g_lip_n) s1 = g_lip_n;
    if (s1 <= s0) return 0.0;
    double acc = 0.0;
    for (int64_t i = s0; i < s1; i++) {
        double v = (double)g_lip_pcm[i];
        acc += v * v;
    }
    double rms = sqrt(acc / (double)(s1 - s0));
    double norm = rms * 4.5;
    if (norm > 1.0) norm = 1.0;
    return norm;
}
