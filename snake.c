#include "snake.h"
#include "buzzer.h"
#include <stdio.h>

#define SCORE_H   8
#define CELL_SZ   3
#define GRID_W    28
#define GRID_H    13
#define SNAKE_MAX 80
#define MOVE_MS   200  // ms between steps, decreases with score

typedef enum { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT } dir_t;
typedef struct { uint8_t x, y; } point_t;
typedef enum { STATE_PLAYING, STATE_PAUSED, STATE_GAMEOVER } snake_state_t;

static struct {
    point_t      body[SNAKE_MAX];
    uint8_t      head;
    uint8_t      len;
    dir_t        dir;
    dir_t        next_dir;
    point_t      food;
    uint8_t      score;
    snake_state_t state;
    uint8_t      pause_cursor;  // 0=Resume 1=Reset 2=Exit
    uint8_t      wants_exit;
    uint32_t     last_move;
    uint32_t     sfx_end;       // tick at which current SFX ends
    uint16_t     rng;
} g;

static void play_sfx(int freq, uint32_t duration_ms, uint32_t tick)
{
    buzzer_set_frequency(freq);
    g.sfx_end = tick + duration_ms;
}

static uint8_t rng_next(void)
{
    g.rng = g.rng * 6364u + 1u;
    return (uint8_t)(g.rng >> 8);
}

static void place_food(void)
{
    for (uint8_t attempts = 0; attempts < 60; attempts++) {
        uint8_t fx = rng_next() % GRID_W;
        uint8_t fy = rng_next() % GRID_H;
        uint8_t ok = 1;
        for (uint8_t i = 0; i < g.len; i++) {
            point_t p = g.body[(g.head - i + SNAKE_MAX) % SNAKE_MAX];
            if (p.x == fx && p.y == fy) { ok = 0; break; }
        }
        if (ok) { g.food.x = fx; g.food.y = fy; return; }
    }
    g.food.x = 0; g.food.y = 0;
}

static void reset_game(uint32_t tick)
{
    g.head       = 2;
    g.len        = 3;
    g.body[2]    = (point_t){14, 6};
    g.body[1]    = (point_t){13, 6};
    g.body[0]    = (point_t){12, 6};
    g.dir        = DIR_RIGHT;
    g.next_dir   = DIR_RIGHT;
    g.score      = 0;
    g.state      = STATE_PLAYING;
    g.pause_cursor = 0;
    g.wants_exit   = 0;
    g.last_move    = tick;
    place_food();
}

static void draw_cell(display_driver_t *d, uint8_t gx, uint8_t gy)
{
    uint8_t px = gx * CELL_SZ;
    uint8_t py = gy * CELL_SZ + SCORE_H;
    for (uint8_t dy = 0; dy < CELL_SZ; dy++)
        for (uint8_t dx = 0; dx < CELL_SZ; dx++)
            display_set_pixel(d, px + dx, py + dy, 1);
}

static void render_game(display_driver_t *d)
{
    unsigned char buf[8];
    snprintf((char *)buf, sizeof(buf), "S:%u", g.score);
    display_put_string(d, 0, 0, buf, 0);

    display_set_pixel(d,
        g.food.x * CELL_SZ + 1,
        g.food.y * CELL_SZ + SCORE_H + 1, 1);

    for (uint8_t i = 0; i < g.len; i++) {
        point_t p = g.body[(g.head - i + SNAKE_MAX) % SNAKE_MAX];
        draw_cell(d, p.x, p.y);
    }
}

static void render_pause(display_driver_t *d)
{
    static const char * const items[] = {"Resume", "Reset", "Exit"};
    unsigned char buf[12];
    display_put_string(d, 24, 4,  (unsigned char *)"PAUSED", 0);
    for (uint8_t i = 0; i < 3; i++) {
        snprintf((char *)buf, sizeof(buf), "%c %s",
                 i == g.pause_cursor ? '>' : ' ', items[i]);
        display_put_string(d, 6, 16 + i * 10, buf, 0);
    }
}

static void render_gameover(display_driver_t *d)
{
    unsigned char buf[12];
    display_put_string(d, 6,  10, (unsigned char *)"GAME OVER", 0);
    snprintf((char *)buf, sizeof(buf), "Score: %u", g.score);
    display_put_string(d, 6,  22, buf, 0);
    display_put_string(d, 6,  34, (unsigned char *)"OK: menu", 0);
}

void snake_init(uint32_t tick, uint32_t seed)
{
    g.rng = (uint16_t)seed;
    reset_game(tick);
}

uint8_t snake_wants_exit(void) { return g.wants_exit; }

void snake_tick(button_t ev, display_driver_t *d, uint32_t tick)
{
    if (g.sfx_end && tick >= g.sfx_end) {
        buzzer_set_frequency(0);
        g.sfx_end = 0;
    }

    switch (g.state) {

        case STATE_PLAYING: {
            if (ev == BUTTON_UP    && g.dir != DIR_DOWN)  g.next_dir = DIR_UP;
            if (ev == BUTTON_DOWN  && g.dir != DIR_UP)    g.next_dir = DIR_DOWN;
            if (ev == BUTTON_LEFT  && g.dir != DIR_RIGHT) g.next_dir = DIR_LEFT;
            if (ev == BUTTON_RIGHT && g.dir != DIR_LEFT)  g.next_dir = DIR_RIGHT;
            if (ev == BUTTON_OK) {
                g.state        = STATE_PAUSED;
                g.pause_cursor = 0;
                break;
            }

            // speed increases with score (min 80ms)
            uint32_t speed = (g.score < 24) ? MOVE_MS - g.score * 5u : 80u;
            if (tick - g.last_move >= speed) {
                g.last_move = tick;
                g.dir       = g.next_dir;

                point_t nh = g.body[g.head];
                if      (g.dir == DIR_UP)    nh.y--;
                else if (g.dir == DIR_DOWN)  nh.y++;
                else if (g.dir == DIR_LEFT)  nh.x--;
                else                         nh.x++;

                // wall collision: uint8_t underflow detected as >= GRID
                if (nh.x >= GRID_W || nh.y >= GRID_H) {
                    g.state = STATE_GAMEOVER;
                    play_sfx(180, 600, tick);
                    break;
                }

                // body collision (skip tail segment that will move away)
                for (uint8_t i = 0; i < g.len - 1u; i++) {
                    point_t p = g.body[(g.head - i + SNAKE_MAX) % SNAKE_MAX];
                    if (p.x == nh.x && p.y == nh.y) {
                        g.state = STATE_GAMEOVER;
                        break;
                    }
                }
                if (g.state == STATE_GAMEOVER) {
                    play_sfx(180, 600, tick);
                    break;
                }

                g.head         = (g.head + 1) % SNAKE_MAX;
                g.body[g.head] = nh;

                if (nh.x == g.food.x && nh.y == g.food.y) {
                    if (g.len < SNAKE_MAX) g.len++;
                    g.score++;
                    place_food();
                    play_sfx(1200, 60, tick);
                }
            }
            render_game(d);
            break;
        }

        case STATE_PAUSED: {
            if (ev == BUTTON_UP   && g.pause_cursor > 0) g.pause_cursor--;
            if (ev == BUTTON_DOWN && g.pause_cursor < 2) g.pause_cursor++;
            if (ev == BUTTON_OK) {
                if      (g.pause_cursor == 0) g.state = STATE_PLAYING;
                else if (g.pause_cursor == 1) reset_game(tick);
                else                          g.wants_exit = 1;
            }
            render_pause(d);
            break;
        }

        case STATE_GAMEOVER: {
            if (ev == BUTTON_OK) {
                g.state        = STATE_PAUSED;
                g.pause_cursor = 1;  // pre-select Reset
            }
            render_gameover(d);
            break;
        }
    }
}
