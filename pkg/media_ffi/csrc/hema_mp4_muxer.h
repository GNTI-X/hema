/*
 * hema_mp4_muxer.h — Minimal, Zero-Dependency ISO-BMFF MP4 Muxer (MIT License)
 * Writes standards-compliant MP4 (isom/iso2/avc1/mp41) with H.264 (avc1/avcC)
 * and AAC-LC (mp4a/esds) tracks using 64-bit chunk offsets (co64).
 */
#ifndef HEMA_MP4_MUXER_H
#define HEMA_MP4_MUXER_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t offset;
    uint32_t size;
    uint8_t is_keyframe;
} HemaMp4Sample;

typedef struct {
    FILE* fp;
    int32_t width;
    int32_t height;
    int32_t fps;
    int32_t has_audio;
    int32_t audio_sr;
    int32_t audio_ch;

    uint64_t mdat_header_pos;
    uint64_t mdat_data_start;

    uint8_t sps[256];
    uint32_t sps_len;
    uint8_t pps[256];
    uint32_t pps_len;

    HemaMp4Sample* v_samples;
    uint32_t v_count;
    uint32_t v_cap;

    HemaMp4Sample* a_samples;
    uint32_t a_count;
    uint32_t a_cap;
} HemaMp4Muxer;

typedef struct {
    uint8_t* data;
    size_t len;
    size_t cap;
} HemaBuf;

static void hbuf_init(HemaBuf* b) {
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static void hbuf_free(HemaBuf* b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static void hbuf_reserve(HemaBuf* b, size_t extra) {
    if (b->len + extra <= b->cap) return;
    size_t ncap = b->cap ? b->cap * 2 : 4096;
    while (ncap < b->len + extra) ncap *= 2;
    uint8_t* nd = (uint8_t*)realloc(b->data, ncap);
    if (!nd) return;
    b->data = nd;
    b->cap = ncap;
}

static void hbuf_u8(HemaBuf* b, uint8_t v) {
    hbuf_reserve(b, 1);
    b->data[b->len++] = v;
}

static void hbuf_u16(HemaBuf* b, uint16_t v) {
    hbuf_reserve(b, 2);
    b->data[b->len++] = (uint8_t)((v >> 8) & 0xFF);
    b->data[b->len++] = (uint8_t)(v & 0xFF);
}

static void hbuf_u32(HemaBuf* b, uint32_t v) {
    hbuf_reserve(b, 4);
    b->data[b->len++] = (uint8_t)((v >> 24) & 0xFF);
    b->data[b->len++] = (uint8_t)((v >> 16) & 0xFF);
    b->data[b->len++] = (uint8_t)((v >> 8) & 0xFF);
    b->data[b->len++] = (uint8_t)(v & 0xFF);
}

static void hbuf_u64(HemaBuf* b, uint64_t v) {
    hbuf_u32(b, (uint32_t)(v >> 32));
    hbuf_u32(b, (uint32_t)(v & 0xFFFFFFFFu));
}

static void hbuf_bytes(HemaBuf* b, const void* src, size_t n) {
    if (n == 0) return;
    hbuf_reserve(b, n);
    memcpy(b->data + b->len, src, n);
    b->len += n;
}

static void hbuf_zeros(HemaBuf* b, size_t n) {
    if (n == 0) return;
    hbuf_reserve(b, n);
    memset(b->data + b->len, 0, n);
    b->len += n;
}

static void hbuf_fourcc(HemaBuf* b, const char* cc) {
    hbuf_bytes(b, cc, 4);
}

static size_t hbuf_box_begin(HemaBuf* b, const char* fourcc) {
    size_t pos = b->len;
    hbuf_u32(b, 0);
    hbuf_fourcc(b, fourcc);
    return pos;
}

static void hbuf_box_end(HemaBuf* b, size_t pos) {
    uint32_t sz = (uint32_t)(b->len - pos);
    b->data[pos + 0] = (uint8_t)((sz >> 24) & 0xFF);
    b->data[pos + 1] = (uint8_t)((sz >> 16) & 0xFF);
    b->data[pos + 2] = (uint8_t)((sz >> 8) & 0xFF);
    b->data[pos + 3] = (uint8_t)(sz & 0xFF);
}

static int hema_mp4_open(
    HemaMp4Muxer* m, const char* path,
    int32_t w, int32_t h, int32_t fps,
    int32_t has_audio, int32_t audio_sr, int32_t audio_ch
) {
    memset(m, 0, sizeof(*m));
    m->fp = fopen(path, "wb");
    if (!m->fp) return -1;
    m->width = w;
    m->height = h;
    m->fps = fps > 0 ? fps : 60;
    m->has_audio = has_audio;
    m->audio_sr = audio_sr > 0 ? audio_sr : 48000;
    m->audio_ch = audio_ch > 0 ? audio_ch : 2;

    /* ftyp box */
    HemaBuf ftyp;
    hbuf_init(&ftyp);
    size_t p = hbuf_box_begin(&ftyp, "ftyp");
    hbuf_fourcc(&ftyp, "isom");
    hbuf_u32(&ftyp, 0x00000200u);
    hbuf_fourcc(&ftyp, "isom");
    hbuf_fourcc(&ftyp, "iso2");
    hbuf_fourcc(&ftyp, "avc1");
    hbuf_fourcc(&ftyp, "mp41");
    hbuf_box_end(&ftyp, p);
    fwrite(ftyp.data, 1, ftyp.len, m->fp);
    hbuf_free(&ftyp);

    /* 64-bit extended-size mdat header (16 bytes) */
    m->mdat_header_pos = (uint64_t)ftell(m->fp);
    uint8_t mdat_hdr[16] = {
        0, 0, 0, 1, 'm', 'd', 'a', 't',
        0, 0, 0, 0, 0, 0, 0, 0
    };
    fwrite(mdat_hdr, 1, 16, m->fp);
    m->mdat_data_start = (uint64_t)ftell(m->fp);
    return 0;
}

static void hema_mp4_push_v_sample(HemaMp4Muxer* m, uint64_t offset, uint32_t size, uint8_t is_key) {
    if (m->v_count >= m->v_cap) {
        uint32_t nc = m->v_cap ? m->v_cap * 2 : 1024;
        HemaMp4Sample* ns = (HemaMp4Sample*)realloc(m->v_samples, (size_t)nc * sizeof(HemaMp4Sample));
        if (!ns) return;
        m->v_samples = ns;
        m->v_cap = nc;
    }
    m->v_samples[m->v_count].offset = offset;
    m->v_samples[m->v_count].size = size;
    m->v_samples[m->v_count].is_keyframe = is_key;
    m->v_count++;
}

static void hema_mp4_push_a_sample(HemaMp4Muxer* m, uint64_t offset, uint32_t size) {
    if (m->a_count >= m->a_cap) {
        uint32_t nc = m->a_cap ? m->a_cap * 2 : 1024;
        HemaMp4Sample* ns = (HemaMp4Sample*)realloc(m->a_samples, (size_t)nc * sizeof(HemaMp4Sample));
        if (!ns) return;
        m->a_samples = ns;
        m->a_cap = nc;
    }
    m->a_samples[m->a_count].offset = offset;
    m->a_samples[m->a_count].size = size;
    m->a_samples[m->a_count].is_keyframe = 1;
    m->a_count++;
}

/* Strip Annex-B start code (00 00 01 or 00 00 00 01) and write 4-byte AVCC length-prefixed NALUs */
static int hema_mp4_write_video_nalus(
    HemaMp4Muxer* m,
    const uint8_t* annexb_buf,
    size_t len,
    uint8_t is_keyframe
) {
    if (!m->fp || !annexb_buf || len == 0) return 0;

    uint64_t sample_offset = (uint64_t)ftell(m->fp);
    uint32_t total_written = 0;

    size_t i = 0;
    while (i < len) {
        /* Find start code */
        size_t sc_len = 0;
        if (i + 3 < len && annexb_buf[i] == 0 && annexb_buf[i + 1] == 0 && annexb_buf[i + 2] == 0 && annexb_buf[i + 3] == 1) {
            sc_len = 4;
        } else if (i + 2 < len && annexb_buf[i] == 0 && annexb_buf[i + 1] == 0 && annexb_buf[i + 2] == 1) {
            sc_len = 3;
        } else {
            i++;
            continue;
        }

        size_t nalu_start = i + sc_len;
        size_t next = nalu_start;
        while (next < len) {
            if (next + 3 < len && annexb_buf[next] == 0 && annexb_buf[next + 1] == 0 && annexb_buf[next + 2] == 0 && annexb_buf[next + 3] == 1) break;
            if (next + 2 < len && annexb_buf[next] == 0 && annexb_buf[next + 1] == 0 && annexb_buf[next + 2] == 1) break;
            next++;
        }

        size_t nalu_len = next - nalu_start;
        if (nalu_len > 0) {
            uint8_t nalu_type = annexb_buf[nalu_start] & 0x1Fu;
            if (nalu_type == 7 && m->sps_len == 0 && nalu_len <= sizeof(m->sps)) {
                memcpy(m->sps, annexb_buf + nalu_start, nalu_len);
                m->sps_len = (uint32_t)nalu_len;
            } else if (nalu_type == 8 && m->pps_len == 0 && nalu_len <= sizeof(m->pps)) {
                memcpy(m->pps, annexb_buf + nalu_start, nalu_len);
                m->pps_len = (uint32_t)nalu_len;
            }
            if (nalu_type == 5) {
                is_keyframe = 1;
            }
            /* Skip SPS/PPS from mdat samples since they live in avcC */
            if (nalu_type != 7 && nalu_type != 8) {
                uint8_t len_be[4] = {
                    (uint8_t)((nalu_len >> 24) & 0xFF),
                    (uint8_t)((nalu_len >> 16) & 0xFF),
                    (uint8_t)((nalu_len >> 8) & 0xFF),
                    (uint8_t)(nalu_len & 0xFF)
                };
                fwrite(len_be, 1, 4, m->fp);
                fwrite(annexb_buf + nalu_start, 1, nalu_len, m->fp);
                total_written += 4u + (uint32_t)nalu_len;
            }
        }
        i = next;
    }

    if (total_written > 0) {
        hema_mp4_push_v_sample(m, sample_offset, total_written, is_keyframe);
    }
    return 0;
}

static int hema_mp4_write_audio_frame(HemaMp4Muxer* m, const uint8_t* raw_aac, uint32_t len) {
    if (!m->fp || !raw_aac || len == 0) return 0;
    uint64_t off = (uint64_t)ftell(m->fp);
    fwrite(raw_aac, 1, len, m->fp);
    hema_mp4_push_a_sample(m, off, len);
    return 0;
}

static void write_identity_matrix(HemaBuf* b) {
    hbuf_u32(b, 0x00010000u); hbuf_u32(b, 0); hbuf_u32(b, 0);
    hbuf_u32(b, 0); hbuf_u32(b, 0x00010000u); hbuf_u32(b, 0);
    hbuf_u32(b, 0); hbuf_u32(b, 0); hbuf_u32(b, 0x40000000u);
}

static int hema_mp4_close(HemaMp4Muxer* m) {
    if (!m->fp) return 0;

    uint64_t mdat_end = (uint64_t)ftell(m->fp);
    uint64_t mdat_total_size = mdat_end - m->mdat_header_pos;

    /* Patch 64-bit mdat size at mdat_header_pos + 8 */
    fseek(m->fp, (long)(m->mdat_header_pos + 8), SEEK_SET);
    uint8_t sz64[8] = {
        (uint8_t)((mdat_total_size >> 56) & 0xFF),
        (uint8_t)((mdat_total_size >> 48) & 0xFF),
        (uint8_t)((mdat_total_size >> 40) & 0xFF),
        (uint8_t)((mdat_total_size >> 32) & 0xFF),
        (uint8_t)((mdat_total_size >> 24) & 0xFF),
        (uint8_t)((mdat_total_size >> 16) & 0xFF),
        (uint8_t)((mdat_total_size >> 8) & 0xFF),
        (uint8_t)(mdat_total_size & 0xFF)
    };
    fwrite(sz64, 1, 8, m->fp);
    fseek(m->fp, 0, SEEK_END);

    uint32_t movie_timescale = 1000;
    uint32_t v_timescale = (uint32_t)m->fps * 1000u;
    uint32_t v_sample_delta = 1000u;
    uint64_t v_dur_ts = (uint64_t)m->v_count * (uint64_t)v_sample_delta;
    uint32_t movie_dur_ms = m->fps > 0 ? (uint32_t)((uint64_t)m->v_count * 1000u / (uint64_t)m->fps) : 0u;

    uint32_t a_timescale = (uint32_t)m->audio_sr;
    uint32_t a_sample_delta = 1024u;
    uint64_t a_dur_ts = (uint64_t)m->a_count * (uint64_t)a_sample_delta;
    uint32_t a_dur_ms = m->audio_sr > 0 ? (uint32_t)(a_dur_ts * 1000u / (uint64_t)m->audio_sr) : 0u;
    if (a_dur_ms > movie_dur_ms) movie_dur_ms = a_dur_ms;

    HemaBuf moov;
    hbuf_init(&moov);
    size_t p_moov = hbuf_box_begin(&moov, "moov");

    /* mvhd */
    size_t p_mvhd = hbuf_box_begin(&moov, "mvhd");
    hbuf_u32(&moov, 0); /* version=0, flags=0 */
    hbuf_u32(&moov, 0); /* creation_time */
    hbuf_u32(&moov, 0); /* modification_time */
    hbuf_u32(&moov, movie_timescale);
    hbuf_u32(&moov, movie_dur_ms);
    hbuf_u32(&moov, 0x00010000u); /* rate 1.0 */
    hbuf_u16(&moov, 0x0100u);     /* volume 1.0 */
    hbuf_zeros(&moov, 10);
    write_identity_matrix(&moov);
    hbuf_zeros(&moov, 24);
    hbuf_u32(&moov, (m->has_audio && m->a_count > 0) ? 3u : 2u); /* next_track_id */
    hbuf_box_end(&moov, p_mvhd);

    /* ==================== VIDEO TRACK (track_id = 1) ==================== */
    size_t p_vtrak = hbuf_box_begin(&moov, "trak");
    {
        size_t p_tkhd = hbuf_box_begin(&moov, "tkhd");
        hbuf_u32(&moov, 0x00000003u); /* version=0, flags=enabled|in_movie */
        hbuf_u32(&moov, 0);
        hbuf_u32(&moov, 0);
        hbuf_u32(&moov, 1); /* track_id */
        hbuf_u32(&moov, 0);
        hbuf_u32(&moov, movie_dur_ms);
        hbuf_zeros(&moov, 8);
        hbuf_u16(&moov, 0);
        hbuf_u16(&moov, 0);
        hbuf_u16(&moov, 0);
        hbuf_u16(&moov, 0);
        write_identity_matrix(&moov);
        hbuf_u32(&moov, (uint32_t)m->width << 16);
        hbuf_u32(&moov, (uint32_t)m->height << 16);
        hbuf_box_end(&moov, p_tkhd);

        size_t p_mdia = hbuf_box_begin(&moov, "mdia");
        {
            size_t p_mdhd = hbuf_box_begin(&moov, "mdhd");
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, v_timescale);
            hbuf_u32(&moov, (uint32_t)v_dur_ts);
            hbuf_u16(&moov, 0x55C4u); /* und */
            hbuf_u16(&moov, 0);
            hbuf_box_end(&moov, p_mdhd);

            size_t p_hdlr = hbuf_box_begin(&moov, "hdlr");
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, 0);
            hbuf_fourcc(&moov, "vide");
            hbuf_zeros(&moov, 12);
            hbuf_bytes(&moov, "Hema Video\0", 11);
            hbuf_box_end(&moov, p_hdlr);

            size_t p_minf = hbuf_box_begin(&moov, "minf");
            {
                size_t p_vmhd = hbuf_box_begin(&moov, "vmhd");
                hbuf_u32(&moov, 1);
                hbuf_zeros(&moov, 8);
                hbuf_box_end(&moov, p_vmhd);

                size_t p_dinf = hbuf_box_begin(&moov, "dinf");
                size_t p_dref = hbuf_box_begin(&moov, "dref");
                hbuf_u32(&moov, 0);
                hbuf_u32(&moov, 1);
                size_t p_url = hbuf_box_begin(&moov, "url ");
                hbuf_u32(&moov, 1);
                hbuf_box_end(&moov, p_url);
                hbuf_box_end(&moov, p_dref);
                hbuf_box_end(&moov, p_dinf);

                size_t p_stbl = hbuf_box_begin(&moov, "stbl");
                {
                    /* stsd -> avc1 -> avcC */
                    size_t p_stsd = hbuf_box_begin(&moov, "stsd");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, 1);
                    size_t p_avc1 = hbuf_box_begin(&moov, "avc1");
                    hbuf_zeros(&moov, 6);
                    hbuf_u16(&moov, 1); /* data_reference_index */
                    hbuf_zeros(&moov, 16);
                    hbuf_u16(&moov, (uint16_t)m->width);
                    hbuf_u16(&moov, (uint16_t)m->height);
                    hbuf_u32(&moov, 0x00480000u);
                    hbuf_u32(&moov, 0x00480000u);
                    hbuf_u32(&moov, 0);
                    hbuf_u16(&moov, 1);
                    hbuf_zeros(&moov, 32);
                    hbuf_u16(&moov, 0x0018u);
                    hbuf_u16(&moov, 0xFFFFu);

                    size_t p_avcc = hbuf_box_begin(&moov, "avcC");
                    uint8_t prof = m->sps_len >= 4 ? m->sps[1] : 0x42u;
                    uint8_t compat = m->sps_len >= 4 ? m->sps[2] : 0xC0u;
                    uint8_t level = m->sps_len >= 4 ? m->sps[3] : 0x2Au;
                    hbuf_u8(&moov, 1); /* configurationVersion */
                    hbuf_u8(&moov, prof);
                    hbuf_u8(&moov, compat);
                    hbuf_u8(&moov, level);
                    hbuf_u8(&moov, 0xFFu); /* 4-byte NALU lengths */
                    hbuf_u8(&moov, 0xE1u); /* 1 SPS */
                    hbuf_u16(&moov, (uint16_t)m->sps_len);
                    hbuf_bytes(&moov, m->sps, m->sps_len);
                    hbuf_u8(&moov, 1); /* 1 PPS */
                    hbuf_u16(&moov, (uint16_t)m->pps_len);
                    hbuf_bytes(&moov, m->pps, m->pps_len);
                    hbuf_box_end(&moov, p_avcc);

                    hbuf_box_end(&moov, p_avc1);
                    hbuf_box_end(&moov, p_stsd);

                    /* stts */
                    size_t p_stts = hbuf_box_begin(&moov, "stts");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, 1);
                    hbuf_u32(&moov, m->v_count);
                    hbuf_u32(&moov, v_sample_delta);
                    hbuf_box_end(&moov, p_stts);

                    /* stss (sync samples / keyframes) */
                    uint32_t kf_count = 0;
                    for (uint32_t i = 0; i < m->v_count; i++) {
                        if (m->v_samples[i].is_keyframe) kf_count++;
                    }
                    if (kf_count > 0) {
                        size_t p_stss = hbuf_box_begin(&moov, "stss");
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, kf_count);
                        for (uint32_t i = 0; i < m->v_count; i++) {
                            if (m->v_samples[i].is_keyframe) hbuf_u32(&moov, i + 1u);
                        }
                        hbuf_box_end(&moov, p_stss);
                    }

                    /* stsc (1 sample per chunk) */
                    size_t p_stsc = hbuf_box_begin(&moov, "stsc");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, 1);
                    hbuf_u32(&moov, 1);
                    hbuf_u32(&moov, 1);
                    hbuf_u32(&moov, 1);
                    hbuf_box_end(&moov, p_stsc);

                    /* stsz */
                    size_t p_stsz = hbuf_box_begin(&moov, "stsz");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, m->v_count);
                    for (uint32_t i = 0; i < m->v_count; i++) {
                        hbuf_u32(&moov, m->v_samples[i].size);
                    }
                    hbuf_box_end(&moov, p_stsz);

                    /* co64 */
                    size_t p_co64 = hbuf_box_begin(&moov, "co64");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, m->v_count);
                    for (uint32_t i = 0; i < m->v_count; i++) {
                        hbuf_u64(&moov, m->v_samples[i].offset);
                    }
                    hbuf_box_end(&moov, p_co64);
                }
                hbuf_box_end(&moov, p_stbl);
            }
            hbuf_box_end(&moov, p_minf);
        }
        hbuf_box_end(&moov, p_mdia);
    }
    hbuf_box_end(&moov, p_vtrak);

    /* ==================== AUDIO TRACK (track_id = 2) ==================== */
    if (m->has_audio && m->a_count > 0) {
        size_t p_atrak = hbuf_box_begin(&moov, "trak");
        {
            size_t p_tkhd = hbuf_box_begin(&moov, "tkhd");
            hbuf_u32(&moov, 0x00000003u);
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, 2);
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, a_dur_ms);
            hbuf_zeros(&moov, 8);
            hbuf_u16(&moov, 0);
            hbuf_u16(&moov, 0);
            hbuf_u16(&moov, 0x0100u); /* volume 1.0 */
            hbuf_u16(&moov, 0);
            write_identity_matrix(&moov);
            hbuf_u32(&moov, 0);
            hbuf_u32(&moov, 0);
            hbuf_box_end(&moov, p_tkhd);

            size_t p_mdia = hbuf_box_begin(&moov, "mdia");
            {
                size_t p_mdhd = hbuf_box_begin(&moov, "mdhd");
                hbuf_u32(&moov, 0);
                hbuf_u32(&moov, 0);
                hbuf_u32(&moov, 0);
                hbuf_u32(&moov, a_timescale);
                hbuf_u32(&moov, (uint32_t)a_dur_ts);
                hbuf_u16(&moov, 0x55C4u);
                hbuf_u16(&moov, 0);
                hbuf_box_end(&moov, p_mdhd);

                size_t p_hdlr = hbuf_box_begin(&moov, "hdlr");
                hbuf_u32(&moov, 0);
                hbuf_u32(&moov, 0);
                hbuf_fourcc(&moov, "soun");
                hbuf_zeros(&moov, 12);
                hbuf_bytes(&moov, "Hema Audio\0", 11);
                hbuf_box_end(&moov, p_hdlr);

                size_t p_minf = hbuf_box_begin(&moov, "minf");
                {
                    size_t p_smhd = hbuf_box_begin(&moov, "smhd");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, 0);
                    hbuf_box_end(&moov, p_smhd);

                    size_t p_dinf = hbuf_box_begin(&moov, "dinf");
                    size_t p_dref = hbuf_box_begin(&moov, "dref");
                    hbuf_u32(&moov, 0);
                    hbuf_u32(&moov, 1);
                    size_t p_url = hbuf_box_begin(&moov, "url ");
                    hbuf_u32(&moov, 1);
                    hbuf_box_end(&moov, p_url);
                    hbuf_box_end(&moov, p_dref);
                    hbuf_box_end(&moov, p_dinf);

                    size_t p_stbl = hbuf_box_begin(&moov, "stbl");
                    {
                        size_t p_stsd = hbuf_box_begin(&moov, "stsd");
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, 1);
                        size_t p_mp4a = hbuf_box_begin(&moov, "mp4a");
                        hbuf_zeros(&moov, 6);
                        hbuf_u16(&moov, 1);
                        hbuf_zeros(&moov, 8);
                        hbuf_u16(&moov, (uint16_t)m->audio_ch);
                        hbuf_u16(&moov, 16);
                        hbuf_u16(&moov, 0);
                        hbuf_u16(&moov, 0);
                        hbuf_u32(&moov, (uint32_t)m->audio_sr << 16);

                        /* esds box: AAC-LC 48kHz Stereo (AudioSpecificConfig = 0x11 0x90) */
                        size_t p_esds = hbuf_box_begin(&moov, "esds");
                        hbuf_u32(&moov, 0);
                        static const uint8_t esds_payload[] = {
                            0x03, 0x19, 0x00, 0x02, 0x00,
                            0x04, 0x11, 0x40, 0x15, 0x00, 0x00, 0x00,
                            0x00, 0x02, 0xEE, 0x00, /* maxBitrate 192000 */
                            0x00, 0x02, 0xEE, 0x00, /* avgBitrate 192000 */
                            0x05, 0x02, 0x11, 0x90, /* AAC-LC (2), 48kHz (3), Stereo (2) */
                            0x06, 0x01, 0x02
                        };
                        hbuf_bytes(&moov, esds_payload, sizeof(esds_payload));
                        hbuf_box_end(&moov, p_esds);

                        hbuf_box_end(&moov, p_mp4a);
                        hbuf_box_end(&moov, p_stsd);

                        size_t p_stts = hbuf_box_begin(&moov, "stts");
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, 1);
                        hbuf_u32(&moov, m->a_count);
                        hbuf_u32(&moov, a_sample_delta);
                        hbuf_box_end(&moov, p_stts);

                        size_t p_stsc = hbuf_box_begin(&moov, "stsc");
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, 1);
                        hbuf_u32(&moov, 1);
                        hbuf_u32(&moov, 1);
                        hbuf_u32(&moov, 1);
                        hbuf_box_end(&moov, p_stsc);

                        size_t p_stsz = hbuf_box_begin(&moov, "stsz");
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, m->a_count);
                        for (uint32_t i = 0; i < m->a_count; i++) {
                            hbuf_u32(&moov, m->a_samples[i].size);
                        }
                        hbuf_box_end(&moov, p_stsz);

                        size_t p_co64 = hbuf_box_begin(&moov, "co64");
                        hbuf_u32(&moov, 0);
                        hbuf_u32(&moov, m->a_count);
                        for (uint32_t i = 0; i < m->a_count; i++) {
                            hbuf_u64(&moov, m->a_samples[i].offset);
                        }
                        hbuf_box_end(&moov, p_co64);
                    }
                    hbuf_box_end(&moov, p_stbl);
                }
                hbuf_box_end(&moov, p_minf);
            }
            hbuf_box_end(&moov, p_mdia);
        }
        hbuf_box_end(&moov, p_atrak);
    }

    hbuf_box_end(&moov, p_moov);
    fwrite(moov.data, 1, moov.len, m->fp);
    hbuf_free(&moov);

    fclose(m->fp);
    m->fp = NULL;
    free(m->v_samples);
    free(m->a_samples);
    m->v_samples = NULL;
    m->a_samples = NULL;
    return 0;
}

#endif /* HEMA_MP4_MUXER_H */
