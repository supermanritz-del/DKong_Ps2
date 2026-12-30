#include <SDL.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "chr_data.h"
#include "audio.h"

#define NES_W 256
#define NES_H 240
#define MAX_BARRELS 12
#define MAX_FIRES 4
#define MAX_RIVETS 8

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_STAGE_CLEAR,
    STATE_GAME_OVER
} GameState;

typedef struct {
    float x, y;
    float vx, vy;
    bool on_ground;
    bool on_ladder;
    bool facing_left;
    int anim;
    int hammer_timer;
    int invuln_timer;
    bool alive;
} Player;

typedef struct {
    float x, y;
    float vx;
    int floor_idx;
    bool active;
    int anim;
    bool scored_jump;
} Barrel;

typedef struct {
    float x, y;
    float vx, vy;
    bool active;
    int anim;
} FireEnemy;

typedef struct {
    float x, y;
    bool active;
} Rivet;

typedef struct {
    float x, y;
    bool active;
} HammerItem;

typedef struct {
    float x, y;
    float vy;
} Elevator;

static uint32_t fb[NES_W * NES_H];

static const uint32_t PAL_MARIO[4]  = {0x00000000, 0xFFD82800, 0xFFFC9838, 0xFF0058F8};
static const uint32_t PAL_GIRDER[4] = {0x00000000, 0xFFD82800, 0xFFFC74B4, 0xFF00A800};
static const uint32_t PAL_DK[4]     = {0x00000000, 0xFF881400, 0xFFFC9838, 0xFFFFFFFF};
static const uint32_t PAL_BARREL[4] = {0x00000000, 0xFFAC7C00, 0xFFFC9838, 0xFFD82800};
static const uint32_t PAL_FIRE[4]   = {0x00000000, 0xFFF83800, 0xFFFCE4A0, 0xFF0088FF};
static const uint32_t PAL_HUD[4]    = {0x00000000, 0xFFFFFFFF, 0xFF3CBCFC, 0xFFF83800};

static GameState game_state = STATE_TITLE;
static int stage = 0; // 0=25m, 1=50m, 2=75m, 3=100m
static int lives = 3;
static int score = 0;
static int high_score = 15000;
static int bonus = 5000;
static int bonus_timer = 0;
static int state_timer = 0;
static int dk_timer = 0;
static int fire_timer = 0;

static Player mario;
static Barrel barrels[MAX_BARRELS];
static FireEnemy fires[MAX_FIRES];
static Rivet rivets[MAX_RIVETS];
static HammerItem hammers[2];
static Elevator elevators[4];

static uint8_t glyph_row(char c, int row) {
    if (c >= '0' && c <= '9') {
        static const uint8_t nums[10][7] = {
            {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},
            {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
            {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
            {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E},
            {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
            {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
            {0x0E,0x10,0x1E,0x11,0x11,0x11,0x0E},
            {0x1F,0x01,0x02,0x04,0x08,0x08,0x08},
            {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
            {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}
        };
        return nums[c - '0'][row];
    }
    if (c >= 'A' && c <= 'Z') {
        static const uint8_t alpha[26][7] = {
            {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
            {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
            {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
            {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E},
            {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
            {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
            {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},
            {0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
            {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
            {0x07,0x02,0x02,0x02,0x12,0x12,0x0C},
            {0x11,0x12,0x14,0x18,0x14,0x12,0x11},
            {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
            {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},
            {0x11,0x19,0x15,0x13,0x11,0x11,0x11},
            {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
            {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
            {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
            {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
            {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},
            {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
            {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
            {0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
            {0x11,0x11,0x11,0x15,0x15,0x1B,0x11},
            {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
            {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
            {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}
        };
        return alpha[c - 'A'][row];
    }
    return 0;
}

static void draw_text(const char *s, int x, int y, uint32_t color) {
    int cx = x;
    for (int i = 0; s[i]; i++) {
        char c = s[i];
        if (c == ' ') { cx += 6; continue; }
        for (int r = 0; r < 7; r++) {
            uint8_t bits = glyph_row(c, r);
            for (int col = 0; col < 5; col++) {
                if (bits & (1 << (4 - col))) {
                    int px = cx + col, py = y + r;
                    if (px >= 0 && px < NES_W && py >= 0 && py < NES_H)
                        fb[py * NES_W + px] = color;
                }
            }
        }
        cx += 6;
    }
}

static void add_score(int pts) {
    score += pts;
    if (score > high_score) high_score = score;
}

static void draw_tile(int tile_idx, int px, int py, const uint32_t pal[4], bool flip_x) {
    int base = (tile_idx & 0xFF) * 16;
    for (int row = 0; row < 8; row++) {
        int dy = py + row;
        if (dy < 0 || dy >= NES_H) continue;
        uint8_t p0 = CHR_ROM[base + row];
        uint8_t p1 = CHR_ROM[base + row + 8];
        for (int col = 0; col < 8; col++) {
            int bit = flip_x ? col : (7 - col);
            uint8_t cid = ((p0 >> bit) & 1) | (((p1 >> bit) & 1) << 1);
            if (cid == 0) continue;
            int dx = px + col;
            if (dx >= 0 && dx < NES_W) fb[dy * NES_W + dx] = pal[cid];
        }
    }
}

static void draw_sprite16(int t0, int t1, int t2, int t3, int x, int y, const uint32_t pal[4], bool flip_x) {
    if (!flip_x) {
        draw_tile(t0, x,     y,     pal, false);
        draw_tile(t1, x + 8, y,     pal, false);
        draw_tile(t2, x,     y + 8, pal, false);
        draw_tile(t3, x + 8, y + 8, pal, false);
    } else {
        draw_tile(t1, x,     y,     pal, true);
        draw_tile(t0, x + 8, y,     pal, true);
        draw_tile(t3, x,     y + 8, pal, true);
        draw_tile(t2, x + 8, y + 8, pal, true);
    }
}

static float get_floor_y(int stg, int floor_idx, float x) {
    if (stg == 0) {
        switch (floor_idx) {
            case 0: return 224.0f - (x > 128.0f ? (x - 128.0f) * 0.05f : 0.0f);
            case 1: return 188.0f + (x * 0.05f);
            case 2: return 158.0f - (x * 0.05f);
            case 3: return 124.0f + (x * 0.05f);
            case 4: return 94.0f  - (x * 0.05f);
            case 5: return 60.0f;
            default: return 224.0f;
        }
    }
    if (stg == 1) {
        switch (floor_idx) {
            case 0: return 224.0f;
            case 1: return 184.0f;
            case 2: return 144.0f;
            case 3: return 104.0f;
            case 4: return 64.0f;
            default: return 224.0f;
        }
    }
    if (stg == 2) {
        switch (floor_idx) {
            case 0: return 224.0f;
            case 1: return 174.0f;
            case 2: return 124.0f;
            case 3: return 74.0f;
            default: return 224.0f;
        }
    }
    switch (floor_idx) {
        case 0: return 224.0f;
        case 1: return 176.0f;
        case 2: return 128.0f;
        case 3: return 80.0f;
        default: return 224.0f;
    }
}

static void setup_stage(int stg) {
    stage = stg % 4;
    bonus = 5000;
    bonus_timer = 0;
    dk_timer = 0;
    fire_timer = 0;

    mario.x = 40.0f;
    mario.y = 208.0f;
    mario.vx = 0;
    mario.vy = 0;
    mario.on_ground = true;
    mario.on_ladder = false;
    mario.facing_left = false;
    mario.hammer_timer = 0;
    mario.invuln_timer = 60;
    mario.alive = true;

    for (int i = 0; i < MAX_BARRELS; i++) barrels[i].active = false;
    for (int i = 0; i < MAX_FIRES; i++) {
        fires[i].active = (i < 2);
        fires[i].x = 120.0f + i * 50.0f;
        fires[i].y = 208.0f;
        fires[i].vx = (i % 2 == 0) ? 0.9f : -0.9f;
        fires[i].vy = 0;
        fires[i].anim = 0;
    }

    hammers[0].x = 84.0f;  hammers[0].y = 172.0f; hammers[0].active = true;
    hammers[1].x = 180.0f; hammers[1].y = 108.0f; hammers[1].active = true;

    for (int i = 0; i < 4; i++) {
        elevators[i].x = (i < 2) ? 72.0f : 176.0f;
        elevators[i].y = 90.0f + (i % 2) * 70.0f;
        elevators[i].vy = (i % 2 == 0) ? 0.7f : -0.7f;
    }

    if (stage == 3) {
        float rx[8] = {32, 32, 216, 216, 76, 172, 76, 172};
        float ry[8] = {164, 116, 164, 116, 164, 164, 116, 116};
        for (int i = 0; i < MAX_RIVETS; i++) {
            rivets[i].x = rx[i];
            rivets[i].y = ry[i];
            rivets[i].active = true;
        }
    } else {
        for (int i = 0; i < MAX_RIVETS; i++) rivets[i].active = false;
    }
}

static void spawn_barrel(void) {
    for (int i = 0; i < MAX_BARRELS; i++) {
        if (!barrels[i].active) {
            barrels[i].active = true;
            barrels[i].x = 68.0f;
            barrels[i].y = 48.0f;
            barrels[i].floor_idx = (stage == 0) ? 5 : 4;
            barrels[i].vx = 1.3f + stage * 0.15f;
            barrels[i].anim = 0;
            barrels[i].scored_jump = false;
            break;
        }
    }
}

static void kill_mario(void) {
    if (mario.invuln_timer > 0 || !mario.alive) return;
    mario.alive = false;
    sfx_play(SFX_DEATH);
    lives--;
    state_timer = 110;
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO);
    audio_init();

    SDL_Window *win = SDL_CreateWindow("Donkey Kong PS2",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 448, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, NES_W, NES_H);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, NES_W, NES_H);

    SDL_GameController *pad = NULL;
    if (SDL_NumJoysticks() > 0) pad = SDL_GameControllerOpen(0);

    setup_stage(0);
    bool running = true;
    SDL_Event ev;
    bool prev_select = false, prev_start = false;

    while (running) {
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
        }

        bool left = false, right = false, up = false, down = false, jump = false, start = false, select = false;
        if (pad) {
            left   = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
            right  = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            up     = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP);
            down   = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            jump   = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A);
            start  = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START);
            select = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK);
        }

        const uint8_t *keys = SDL_GetKeyboardState(NULL);
        left  |= keys[SDL_SCANCODE_LEFT];
        right |= keys[SDL_SCANCODE_RIGHT];
        up    |= keys[SDL_SCANCODE_UP];
        down  |= keys[SDL_SCANCODE_DOWN];
        jump  |= keys[SDL_SCANCODE_Z] || keys[SDL_SCANCODE_SPACE];
        start |= keys[SDL_SCANCODE_RETURN];

        if (select && !prev_select && game_state == STATE_PLAYING) {
            setup_stage(stage + 1);
        }
        prev_select = select;

        if (game_state == STATE_TITLE) {
            if (start && !prev_start) {
                score = 0; lives = 3;
                sfx_play(SFX_START);
                setup_stage(0);
                game_state = STATE_PLAYING;
            }
        } else if (game_state == STATE_GAME_OVER) {
            if (start && !prev_start) {
                score = 0; lives = 3;
                sfx_play(SFX_START);
                setup_stage(0);
                game_state = STATE_PLAYING;
            }
        } else if (game_state == STATE_STAGE_CLEAR) {
            if (--state_timer <= 0) {
                add_score(bonus);
                setup_stage(stage + 1);
                game_state = STATE_PLAYING;
            }
        } else if (game_state == STATE_PLAYING) {
            if (++bonus_timer >= 90 && bonus > 100) {
                bonus_timer = 0;
                bonus -= 100;
            }

            if (mario.invuln_timer > 0) mario.invuln_timer--;
            if (mario.hammer_timer > 0) mario.hammer_timer--;

            if (!mario.alive) {
                if (--state_timer <= 0) {
                    if (lives <= 0) {
                        game_state = STATE_GAME_OVER;
                    } else {
                        setup_stage(stage);
                    }
                }
            } else {
                mario.vx = 0;
                if (left)  { mario.vx = -1.25f; mario.facing_left = true;  mario.anim++; }
                if (right) { mario.vx =  1.25f; mario.facing_left = false; mario.anim++; }

                if (stage == 1 && mario.on_ground && !mario.on_ladder) {
                    mario.vx += (mario.y < 140.0f) ? 0.35f : -0.35f;
                }

                bool near_ladder = (fabsf(mario.x - 196.0f) < 7.0f) ||
                                   (fabsf(mario.x - 108.0f) < 7.0f) ||
                                   (fabsf(mario.x - 52.0f)  < 7.0f) ||
                                   (fabsf(mario.x - 140.0f) < 7.0f);

                if (near_ladder && (up || down)) {
                    mario.on_ladder = true;
                    mario.vy = up ? -0.95f : 0.95f;
                } else if (mario.on_ladder && !near_ladder) {
                    mario.on_ladder = false;
                }

                if (!mario.on_ladder) {
                    if (jump && mario.on_ground) {
                        mario.vy = -2.85f;
                        mario.on_ground = false;
                        sfx_play(SFX_JUMP);
                    }
                    mario.vy += 0.16f;
                }

                mario.x += mario.vx;
                mario.y += mario.vy;
                if (mario.x < 16.0f) mario.x = 16.0f;
                if (mario.x > 224.0f) mario.x = 224.0f;

                mario.on_ground = false;
                if (!mario.on_ladder && mario.vy >= 0) {
                    int max_f = (stage == 0) ? 5 : 4;
                    for (int f = 0; f <= max_f; f++) {
                        float fy = get_floor_y(stage, f, mario.x) - 16.0f;
                        if (mario.y >= fy && mario.y <= fy + 7.0f) {
                            mario.y = fy;
                            mario.vy = 0;
                            mario.on_ground = true;
                        }
                    }
                    if (stage == 2) {
                        for (int e = 0; e < 4; e++) {
                            if (fabsf(mario.x - elevators[e].x) < 14.0f &&
                                fabsf((mario.y + 16.0f) - elevators[e].y) < 5.0f) {
                                mario.y = elevators[e].y - 16.0f;
                                mario.vy = 0;
                                mario.on_ground = true;
                            }
                        }
                    }
                }

                for (int h = 0; h < 2; h++) {
                    if (hammers[h].active &&
                        fabsf(mario.x - hammers[h].x) < 12.0f &&
                        fabsf(mario.y - hammers[h].y) < 12.0f) {
                        hammers[h].active = false;
                        mario.hammer_timer = 420;
                        add_score(300);
                        sfx_play(SFX_CLEAR);
                    }
                }

                if (stage == 3) {
                    int remaining = 0;
                    for (int r = 0; r < MAX_RIVETS; r++) {
                        if (rivets[r].active) {
                            if (fabsf(mario.x - rivets[r].x) < 10.0f &&
                                fabsf(mario.y - rivets[r].y) < 10.0f) {
                                rivets[r].active = false;
                                add_score(100);
                                sfx_play(SFX_STEP);
                            } else {
                                remaining++;
                            }
                        }
                    }
                    if (remaining == 0) {
                        sfx_play(SFX_CLEAR);
                        state_timer = 120;
                        game_state = STATE_STAGE_CLEAR;
                    }
                }

                if (stage < 3 && mario.y <= 34.0f) {
                    sfx_play(SFX_CLEAR);
                    state_timer = 120;
                    game_state = STATE_STAGE_CLEAR;
                }
            }

            if (stage == 2) {
                for (int e = 0; e < 4; e++) {
                    elevators[e].y += elevators[e].vy;
                    if (elevators[e].y < 56.0f)  { elevators[e].y = 56.0f;  elevators[e].vy =  0.75f; }
                    if (elevators[e].y > 220.0f) { elevators[e].y = 220.0f; elevators[e].vy = -0.75f; }
                }
            }

            if (stage <= 1 && ++dk_timer >= (135 - stage * 20)) {
                dk_timer = 0;
                spawn_barrel();
            }

            for (int i = 0; i < MAX_BARRELS; i++) {
                if (!barrels[i].active) continue;
                Barrel *b = &barrels[i];
                b->x += b->vx;
                b->anim++;

                if (b->x > 226.0f || b->x < 22.0f) {
                    if (b->floor_idx > 0) {
                        b->floor_idx--;
                        b->vx = -b->vx;
                    } else {
                        b->active = false;
                        continue;
                    }
                }
                b->y = get_floor_y(stage, b->floor_idx, b->x) - 12.0f;

                if (!b->scored_jump && !mario.on_ground &&
                    fabsf(b->x - mario.x) < 10.0f && mario.y < b->y - 6.0f) {
                    b->scored_jump = true;
                    add_score(100);
                }

                if (fabsf(b->x - mario.x) < 10.0f && fabsf(b->y - mario.y) < 10.0f) {
                    if (mario.hammer_timer > 0) {
                        b->active = false;
                        add_score(500);
                        sfx_play(SFX_SMASH);
                    } else {
                        kill_mario();
                    }
                }
            }

            if (++fire_timer >= 240) {
                fire_timer = 0;
                for (int i = 0; i < MAX_FIRES; i++) {
                    if (!fires[i].active) {
                        fires[i].active = true;
                        fires[i].x = 44.0f;
                        fires[i].y = 208.0f;
                        fires[i].vx = 1.0f;
                        break;
                    }
                }
            }
            for (int i = 0; i < MAX_FIRES; i++) {
                if (!fires[i].active) continue;
                FireEnemy *f = &fires[i];
                f->x += f->vx;
                f->anim++;
                if (f->x < 24.0f || f->x > 224.0f) f->vx = -f->vx;
                f->y = get_floor_y(stage, 0, f->x) - 16.0f;

                if (fabsf(f->x - mario.x) < 9.0f && fabsf(f->y - mario.y) < 9.0f) {
                    if (mario.hammer_timer > 0) {
                        f->active = false;
                        add_score(500);
                        sfx_play(SFX_SMASH);
                    } else {
                        kill_mario();
                    }
                }
            }
        }
        prev_start = start;

        for (int i = 0; i < NES_W * NES_H; i++) fb[i] = 0xFF000000;

        char hud[64];
        snprintf(hud, sizeof(hud), "1UP %06d  HI %06d  B %04d", score, high_score, bonus);
        draw_text(hud, 8, 4, 0xFFFFFFFF);

        if (game_state == STATE_TITLE) {
            draw_text("DONKEY KONG PS2", 76, 70, 0xFFF83800);
            draw_text("NATIVE C PORT - 4 STAGES", 52, 92, 0xFF3CBCFC);
            draw_text("PRESS START OR ENTER", 66, 136, 0xFFFFFFFF);
            draw_text("X: JUMP   SELECT: STAGE", 56, 158, 0xFFFC9838);
            draw_sprite16(0x40, 0x41, 0x42, 0x43, 120, 182, PAL_DK, false);
        } else {
            int max_f = (stage == 0) ? 5 : 4;
            for (int f = 0; f <= max_f; f++) {
                int sx = (f == max_f) ? 24 : 16;
                int ex = (f == max_f) ? 144 : 232;
                for (int x = sx; x <= ex; x += 8) {
                    int y = (int)get_floor_y(stage, f, (float)x);
                    draw_tile(0x76, x, y, PAL_GIRDER, false);
                }
            }

            int lx[4] = {196, 108, 52, 140};
            for (int l = 0; l < 4; l++) {
                for (int y = 52; y < 220; y += 8) {
                    draw_tile(0x77, lx[l], y, PAL_GIRDER, false);
                }
            }

            if (stage == 2) {
                for (int e = 0; e < 4; e++) {
                    for (int x = -8; x <= 8; x += 8)
                        draw_tile(0x76, (int)elevators[e].x + x, (int)elevators[e].y, PAL_HUD, false);
                }
            }

            if (stage == 3) {
                for (int r = 0; r < MAX_RIVETS; r++) {
                    if (rivets[r].active)
                        draw_tile(0x76, (int)rivets[r].x, (int)rivets[r].y, PAL_HUD, false);
                }
            }

            for (int h = 0; h < 2; h++) {
                if (hammers[h].active)
                    draw_tile(0x5C, (int)hammers[h].x, (int)hammers[h].y, PAL_BARREL, false);
            }

            draw_sprite16(0x40, 0x41, 0x42, 0x43, 36, 36, PAL_DK, false);
            draw_sprite16(0x60, 0x61, 0x62, 0x63, 96, 20, PAL_GIRDER, false);

            for (int i = 0; i < MAX_BARRELS; i++) {
                if (!barrels[i].active) continue;
                int t = ((barrels[i].anim / 6) % 2) ? 0x50 : 0x52;
                draw_sprite16(t, t+1, t+2, t+3, (int)barrels[i].x, (int)barrels[i].y, PAL_BARREL, false);
            }

            for (int i = 0; i < MAX_FIRES; i++) {
                if (!fires[i].active) continue;
                int t = ((fires[i].anim / 6) % 2) ? 0x54 : 0x56;
                draw_sprite16(t, t+1, t+2, t+3, (int)fires[i].x, (int)fires[i].y, PAL_FIRE, false);
            }

            if (mario.alive && (mario.invuln_timer == 0 || (mario.invuln_timer % 4) < 2)) {
                int mt = (!mario.on_ground) ? 0x08 : (((mario.anim / 4) % 2) ? 0x04 : 0x00);
                draw_sprite16(mt, mt+1, mt+2, mt+3, (int)mario.x, (int)mario.y, PAL_MARIO, mario.facing_left);
                if (mario.hammer_timer > 0) {
                    int hx = mario.facing_left ? (int)mario.x - 8 : (int)mario.x + 12;
                    draw_tile(0x5C, hx, (int)mario.y, PAL_BARREL, mario.facing_left);
                }
            }

            for (int v = 0; v < lives; v++) draw_tile(0x00, 180 + v * 10, 14, PAL_MARIO, false);

            if (game_state == STATE_STAGE_CLEAR) {
                draw_text("STAGE CLEAR!", 92, 114, 0xFF3CBCFC);
            } else if (game_state == STATE_GAME_OVER) {
                draw_text("GAME OVER", 100, 110, 0xFFF83800);
                draw_text("PRESS START", 94, 126, 0xFFFFFFFF);
            }
        }

        SDL_UpdateTexture(tex, NULL, fb, NES_W * sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }

    SDL_CloseAudio();
    SDL_Quit();
    return 0;
}
