#ifndef AUDIO_H
#define AUDIO_H

#include <SDL.h>
#include <stdint.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#define AUDIO_RATE 22050

typedef enum {
    SFX_NONE = 0,
    SFX_JUMP,
    SFX_STEP,
    SFX_SMASH,
    SFX_DEATH,
    SFX_CLEAR,
    SFX_START
} SfxType;

typedef struct {
    SfxType current;
    int pos;
    int bgm_step;
    int bgm_timer;
    bool bgm_enabled;
} AudioState;

static AudioState g_audio = {SFX_NONE, 0, 0, 0, true};

static void sfx_play(SfxType sfx) {
    g_audio.current = sfx;
    g_audio.pos = 0;
}

static const float BGM_NOTES[16] = {
    261.63f, 0.0f, 329.63f, 392.00f, 523.25f, 0.0f, 392.00f, 329.63f,
    293.66f, 0.0f, 349.23f, 440.00f, 587.33f, 0.0f, 440.00f, 349.23f
};

static void audio_callback(void *userdata, Uint8 *stream, int len) {
    (void)userdata;
    int16_t *out = (int16_t *)stream;
    int samples = len / (int)sizeof(int16_t);

    for (int i = 0; i < samples; i++) {
        float sample = 0.0f;

        if (g_audio.bgm_enabled) {
            float freq = BGM_NOTES[g_audio.bgm_step & 15];
            if (freq > 1.0f) {
                float phase = fmodf((float)(g_audio.bgm_timer) * freq / AUDIO_RATE, 1.0f);
                sample += (phase < 0.5f ? 0.06f : -0.06f);
            }
            if (++g_audio.bgm_timer >= AUDIO_RATE / 6) {
                g_audio.bgm_timer = 0;
                g_audio.bgm_step++;
            }
        }

        if (g_audio.current != SFX_NONE) {
            float t = (float)g_audio.pos / AUDIO_RATE;
            switch (g_audio.current) {
                case SFX_JUMP: {
                    float f = 220.0f + t * 1800.0f;
                    sample += (fmodf(t * f, 1.0f) < 0.5f ? 0.22f : -0.22f) * (1.0f - t * 4.0f);
                    if (t > 0.22f) g_audio.current = SFX_NONE;
                    break;
                }
                case SFX_STEP: {
                    float f = 140.0f;
                    sample += (fmodf(t * f, 1.0f) < 0.5f ? 0.12f : -0.12f);
                    if (t > 0.04f) g_audio.current = SFX_NONE;
                    break;
                }
                case SFX_SMASH: {
                    float noise = ((rand() % 2000) - 1000) / 1000.0f;
                    sample += noise * 0.35f * (1.0f - t * 5.0f);
                    if (t > 0.18f) g_audio.current = SFX_NONE;
                    break;
                }
                case SFX_DEATH: {
                    float f = 520.0f - t * 700.0f;
                    if (f < 60.0f) f = 60.0f;
                    sample += (fmodf(t * f, 1.0f) < 0.5f ? 0.25f : -0.25f);
                    if (t > 0.65f) g_audio.current = SFX_NONE;
                    break;
                }
                case SFX_CLEAR:
                case SFX_START: {
                    int idx = (int)(t * 14.0f);
                    float notes[4] = {392.0f, 523.25f, 659.25f, 783.99f};
                    float f = notes[idx % 4];
                    sample += (fmodf(t * f, 1.0f) < 0.5f ? 0.20f : -0.20f);
                    if (t > 0.35f) g_audio.current = SFX_NONE;
                    break;
                }
                default: break;
            }
            g_audio.pos++;
        }

        if (sample > 0.95f) sample = 0.95f;
        if (sample < -0.95f) sample = -0.95f;
        out[i] = (int16_t)(sample * 32767.0f);
    }
}

static void audio_init(void) {
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = audio_callback;
    SDL_OpenAudio(&want, &have);
    SDL_PauseAudio(0);
}

#endif
