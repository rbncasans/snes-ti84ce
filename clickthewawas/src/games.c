/*
 * Los 12 minijuegos del modo clásico.
 * Versiones adaptadas a la pantalla de 320x240 y al teclado de la calculadora:
 *   flechas = moverse / mover el cursor, [2nd] = clic / disparar / atacar,
 *   [clear] = volver al menú.
 */
#include "wawas.h"
#include "sprites.h"

#include <stdlib.h>
#include <string.h>

#define DEAD_FRAMES 12
#define IFRAMES 40

/* Un objeto genérico con posición en coma fija 8.8 */
typedef struct {
    int x, y;       /* posición (<<8) */
    int vx, vy;     /* velocidad (<<8) */
    uint8_t type;
    int8_t hp;
    uint8_t dead;   /* >0: animación de muerte en curso */
    bool alive;
    int timer;
} obj_t;

#define FX(v) ((v) * 256)
#define PX(v) ((v) >> 8)

/* Dibuja un wawa vivo o su animación de muerte (parpadeo rojo y aplastado) */
static void draw_obj_wawa16(const obj_t *o) {
    if (o->alive)
        gfx_TransparentSprite(spr_wawa16[o->type], PX(o->x), PX(o->y));
    else if (o->dead && (o->dead & 2))
        gfx_TransparentSprite(spr_dead16, PX(o->x), PX(o->y));
}

static void draw_obj_wawa24(const obj_t *o) {
    if (o->alive)
        gfx_TransparentSprite(spr_wawa24[o->type], PX(o->x), PX(o->y));
    else if (o->dead && (o->dead & 2))
        gfx_TransparentSprite(spr_dead24, PX(o->x), PX(o->y));
}

static void kill_obj(obj_t *o) {
    o->alive = false;
    o->dead = DEAD_FRAMES;
}

static void tick_dead(obj_t *arr, int n) {
    int i;
    for (i = 0; i < n; i++)
        if (arr[i].dead) arr[i].dead--;
}

/* Movimiento del jugador con flechas, limitado a una caja */
static void move_player(int *x, int *y, int spd, int w, int h, int top) {
    if (in.left) *x -= spd;
    if (in.right) *x += spd;
    if (in.up) *y -= spd;
    if (in.down) *y += spd;
    *x = clampi(*x, 0, SCR_W - w);
    *y = clampi(*y, top, SCR_H - h);
}

/* Cursor con aceleración */
static int cursor_hold;
static void move_cursor(int *x, int *y, int top) {
    int spd;
    if (in.left || in.right || in.up || in.down) {
        if (cursor_hold < 24) cursor_hold++;
    } else {
        cursor_hold = 0;
    }
    spd = 2 + cursor_hold / 4;
    if (in.left) *x -= spd;
    if (in.right) *x += spd;
    if (in.up) *y -= spd;
    if (in.down) *y += spd;
    *x = clampi(*x, 0, SCR_W - 1);
    *y = clampi(*y, top, SCR_H - 1);
}

/* Velocidad aleatoria (<<8) con módulo entre lo y hi y signo aleatorio */
static int rnd_vel(int lo, int hi) {
    int v = rnd(lo, hi);
    return rnd(0, 1) ? v : -v;
}

/* Rebote en los bordes de la zona de juego */
static void bounce(obj_t *o, int w, int h, int top) {
    o->x += o->vx;
    o->y += o->vy;
    if (o->x < 0) { o->x = 0; o->vx = -o->vx; }
    if (o->x > FX(SCR_W - w)) { o->x = FX(SCR_W - w); o->vx = -o->vx; }
    if (o->y < FX(top)) { o->y = FX(top); o->vy = -o->vy; }
    if (o->y > FX(SCR_H - h)) { o->y = FX(SCR_H - h); o->vy = -o->vy; }
}

/* Velocidad hacia un punto con módulo speed (<<8) */
static void aim(int fx, int fy, int tx, int ty, int speed, int *vx, int *vy) {
    int dx = tx - fx, dy = ty - fy;
    int len = isqrt(dx * dx + dy * dy);
    if (len == 0) { *vx = 0; *vy = 0; return; }
    *vx = dx * speed / len;
    *vy = dy * speed / len;
}

/* ======================================================================
 * 1. click the wawas!!  -  Haz clic en los 15 wawas (20 en modo Funny),
 *    que están todos en pantalla a la vez
 * ====================================================================== */
#define CLICK_MAX 20
result_t mg_click(void) {
    obj_t w[CLICK_MAX];
    int cx = 160, cy = 130, clicked = 0, i;
    const int tt = time_limit(30);
    int t = tt;
    const int goal = g_funny ? 20 : 15;

    cursor_hold = 0;
    for (i = 0; i < goal; i++) {
        w[i].x = FX(rnd(0, SCR_W - 24));
        w[i].y = FX(rnd(HUD_H, SCR_H - 24));
        w[i].vx = rnd_vel(64, 200);
        w[i].vy = rnd_vel(64, 200);
        w[i].type = W_NORMAL;
        w[i].alive = true;
        w[i].dead = 0;
    }

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        move_cursor(&cx, &cy, HUD_H);

        for (i = 0; i < goal; i++)
            if (w[i].alive) bounce(&w[i], 24, 24, HUD_H);
        tick_dead(w, goal);

        if (in.act_p) {
            for (i = goal - 1; i >= 0; i--) {
                if (w[i].alive && overlap(cx, cy, 1, 1, PX(w[i].x) + 2, PX(w[i].y), 20, 24)) {
                    kill_obj(&w[i]);
                    clicked++;
                    break;
                }
            }
        }
        if (clicked >= goal) return RES_WIN;
        /* secreto: deja exactamente 6 wawas al acabar el tiempo -> Catface */
        if (--t <= 0) return goal - clicked == 6 ? RES_SECRET : RES_LOSE;

        gfx_FillScreen(C_WHITE);
        for (i = 0; i < goal; i++) draw_obj_wawa24(&w[i]);
        draw_cursor_arrow(cx, cy);
        hud_draw("wawas: ", clicked, goal, t, tt, 0, 0);
        frame_end();
    }
}

/* ======================================================================
 * 2. spike the wawas  -  Toca todos los wawas que rebotan
 * ====================================================================== */
result_t mg_spike(void) {
    obj_t w[8];
    int px = 152, py = 120, i, left = 8;
    const int tt = time_limit(30);
    int t = tt;

    for (i = 0; i < 8; i++) {
        w[i].x = FX(rnd(0, SCR_W - 16));
        w[i].y = FX(rnd(HUD_H, 100));
        w[i].vx = g_funny ? rnd_vel(640, 1024) : rnd_vel(256, 512);
        w[i].vy = g_funny ? rnd_vel(640, 1024) : rnd_vel(256, 512);
        w[i].type = W_NORMAL;
        w[i].alive = true;
        w[i].dead = 0;
    }

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        move_player(&px, &py, 3, 16, 16, HUD_H);

        for (i = 0; i < 8; i++) {
            if (!w[i].alive) continue;
            bounce(&w[i], 16, 16, HUD_H);
            if (overlap(px + 2, py + 2, 12, 12, PX(w[i].x) + 1, PX(w[i].y), 14, 16)) {
                kill_obj(&w[i]);
                left--;
            }
        }
        tick_dead(w, 8);
        if (left == 0) return RES_WIN;
        if (--t <= 0) return RES_LOSE;

        gfx_FillScreen(C_LBLUE);
        for (i = 0; i < 8; i++) draw_obj_wawa16(&w[i]);
        gfx_TransparentSprite(spr_spike, px, py);
        hud_draw("wawas: ", 8 - left, 8, t, tt, 0, 0);
        frame_end();
    }
}

/* ======================================================================
 * 3. shoot the wawa  -  Apunta con el cursor y dispara con [2nd]
 * ====================================================================== */
#define MAX_BULLETS 5
#define SHOOT_MAX 12
result_t mg_shoot(void) {
    obj_t w[SHOOT_MAX];
    obj_t b[MAX_BULLETS];
    const int n = g_funny ? SHOOT_MAX : 6;
    int cx = 160, cy = 100, i, j, left = n;
    const int tt = time_limit(20);
    int t = tt;
    const int gx = 160, gy = 230;

    cursor_hold = 0;
    for (i = 0; i < n; i++) {
        w[i].x = FX(rnd(0, SCR_W - 24));
        w[i].y = FX(HUD_H + 8 + (i % 6) * 28);
        w[i].vx = rnd_vel(256, 640);
        w[i].vy = 0;
        w[i].type = W_NORMAL;
        w[i].alive = true;
        w[i].dead = 0;
    }
    for (i = 0; i < MAX_BULLETS; i++) b[i].alive = false;

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        move_cursor(&cx, &cy, HUD_H);

        if (in.act_p) {
            for (i = 0; i < MAX_BULLETS; i++) {
                if (!b[i].alive) {
                    b[i].alive = true;
                    b[i].x = FX(gx);
                    b[i].y = FX(gy);
                    aim(gx, gy, cx, cy, FX(8), &b[i].vx, &b[i].vy);
                    break;
                }
            }
        }

        for (i = 0; i < n; i++)
            if (w[i].alive) bounce(&w[i], 24, 24, HUD_H);
        tick_dead(w, n);

        for (i = 0; i < MAX_BULLETS; i++) {
            int bx, by;
            if (!b[i].alive) continue;
            b[i].x += b[i].vx;
            b[i].y += b[i].vy;
            bx = PX(b[i].x);
            by = PX(b[i].y);
            if (bx < 0 || bx >= SCR_W || by < HUD_H || by >= SCR_H) {
                b[i].alive = false;
                continue;
            }
            for (j = 0; j < n; j++) {
                if (w[j].alive && overlap(bx - 1, by - 1, 3, 3, PX(w[j].x) + 2, PX(w[j].y), 20, 22)) {
                    kill_obj(&w[j]);
                    left--;
                    b[i].alive = false;
                    break;
                }
            }
        }
        if (left == 0) return RES_WIN;
        if (--t <= 0) return RES_LOSE;

        gfx_FillScreen(C_TAN);
        gfx_SetColor(C_FLOOR);
        gfx_FillRectangle(0, 210, SCR_W, 30);
        for (i = 0; i < n; i++) draw_obj_wawa24(&w[i]);
        gfx_SetColor(C_YELLOW);
        for (i = 0; i < MAX_BULLETS; i++)
            if (b[i].alive) gfx_FillCircle(PX(b[i].x), PX(b[i].y), 2);
        /* pistola */
        {
            int vx, vy;
            aim(gx, gy, cx, cy, 22, &vx, &vy);
            gfx_SetColor(C_DGREY);
            gfx_Line(gx, gy, gx + vx, gy + vy);
            gfx_Line(gx + 1, gy, gx + vx + 1, gy + vy);
            gfx_SetColor(C_BLACK);
            gfx_FillCircle(gx, gy + 4, 7);
        }
        draw_crosshair(cx, cy);
        hud_draw("wawas: ", n - left, n, t, tt, 0, 0);
        frame_end();
    }
}

/* ======================================================================
 * 4. we r in space!!!  -  Flota con inercia y toca a todos los wawas
 * ====================================================================== */
result_t mg_space(void) {
    obj_t w[6];
    static uint16_t sx[40];
    static uint8_t sy[40];
    int x = FX(150), y = FX(120), vx = 0, vy = 0, i, left = 6;
    const int tt = time_limit(30);
    int t = tt;
    const int maxv = FX(4);

    for (i = 0; i < 40; i++) {
        sx[i] = rnd(0, SCR_W - 1);
        sy[i] = rnd(HUD_H, SCR_H - 1);
    }
    for (i = 0; i < 6; i++) {
        w[i].x = FX(rnd(0, SCR_W - 16));
        w[i].y = FX(rnd(HUD_H, SCR_H - 16));
        w[i].vx = rnd_vel(64, 220);
        w[i].vy = rnd_vel(64, 220);
        w[i].type = W_NORMAL;
        w[i].alive = true;
        w[i].dead = 0;
    }

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        if (in.left) vx -= 40;
        if (in.right) vx += 40;
        if (in.up) vy -= 40;
        if (in.down) vy += 40;
        vx -= vx / 48;
        vy -= vy / 48;
        vx = clampi(vx, -maxv, maxv);
        vy = clampi(vy, -maxv, maxv);
        x += vx;
        y += vy;
        /* el espacio da la vuelta */
        if (x < FX(-14)) x = FX(SCR_W);
        if (x > FX(SCR_W)) x = FX(-14);
        if (y < FX(HUD_H - 18)) y = FX(SCR_H);
        if (y > FX(SCR_H)) y = FX(HUD_H - 18);

        for (i = 0; i < 6; i++) {
            if (!w[i].alive) continue;
            if (g_funny) {
                /* modo Funny: los wawas huyen de ti */
                int dx = PX(w[i].x) - PX(x), dy = PX(w[i].y) - PX(y);
                if (dx * dx + dy * dy < 90 * 90) {
                    int ax, ay;
                    aim(0, 0, dx, dy, 48, &ax, &ay);
                    w[i].vx = clampi(w[i].vx + ax, -FX(2) - 160, FX(2) + 160);
                    w[i].vy = clampi(w[i].vy + ay, -FX(2) - 160, FX(2) + 160);
                }
            }
            w[i].x += w[i].vx;
            w[i].y += w[i].vy;
            if (w[i].x < FX(-16)) w[i].x = FX(SCR_W);
            if (w[i].x > FX(SCR_W)) w[i].x = FX(-16);
            if (w[i].y < FX(HUD_H - 16)) w[i].y = FX(SCR_H);
            if (w[i].y > FX(SCR_H)) w[i].y = FX(HUD_H - 16);
            if (overlap(PX(x) + 2, PX(y) + 2, 10, 14, PX(w[i].x) + 1, PX(w[i].y), 14, 16)) {
                kill_obj(&w[i]);
                left--;
            }
        }
        tick_dead(w, 6);
        if (left == 0) return RES_WIN;
        if (--t <= 0) return RES_LOSE;

        gfx_FillScreen(C_SPACE);
        gfx_SetColor(C_WHITE);
        for (i = 0; i < 40; i++) gfx_SetPixel(sx[i], sy[i]);
        gfx_SetColor(C_GREY);
        gfx_FillCircle(260, 190, 30);
        gfx_SetColor(C_DGREY);
        gfx_FillCircle(250, 180, 6);
        gfx_FillCircle(272, 200, 4);
        for (i = 0; i < 6; i++) draw_obj_wawa16(&w[i]);
        gfx_TransparentSprite(spr_player, PX(x), PX(y));
        hud_draw("wawas: ", 6 - left, 6, t, tt, 0, 0);
        frame_end();
    }
}

/* ======================================================================
 * 5. catch the wawas!!!  -  Atrapa los wawas que caen con la cesta
 * ====================================================================== */
result_t mg_catch(void) {
    obj_t w[8];
    int px = 150, i, caught = 0, spawn = 0;
    const int tt = time_limit(30);
    int t = tt;
    const int goal = 15, py = 200;

    for (i = 0; i < 8; i++) { w[i].alive = false; w[i].dead = 0; }

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        if (in.left) px -= 5;
        if (in.right) px += 5;
        px = clampi(px, 0, SCR_W - 32);

        if (--spawn <= 0) {
            for (i = 0; i < 8; i++) {
                if (!w[i].alive && !w[i].dead) {
                    w[i].alive = true;
                    w[i].x = FX(rnd(0, SCR_W - 16));
                    w[i].y = FX(HUD_H - 16);
                    w[i].vy = rnd(400, 700);
                    w[i].type = W_NORMAL;
                    break;
                }
            }
            spawn = rnd(18, 30);
        }

        for (i = 0; i < 8; i++) {
            if (!w[i].alive) continue;
            w[i].y += w[i].vy;
            if (overlap(px, py + 6, 32, 8, PX(w[i].x) + 2, PX(w[i].y) + 8, 12, 8)) {
                w[i].alive = false;
                caught++;
            } else if (PX(w[i].y) > 220) {
                kill_obj(&w[i]);   /* se estrella contra el suelo */
                w[i].y = FX(220);
            }
        }
        tick_dead(w, 8);
        if (caught >= goal) return RES_WIN;
        if (--t <= 0) return RES_LOSE;

        gfx_FillScreen(C_SKY);
        gfx_SetColor(C_GREEN);
        gfx_FillRectangle(0, 228, SCR_W, 12);
        for (i = 0; i < 8; i++) draw_obj_wawa16(&w[i]);
        gfx_TransparentSprite(spr_player, px + 9, py + 10);
        /* cesta */
        gfx_SetColor(C_DBROWN);
        gfx_FillRectangle(px, py + 6, 32, 10);
        gfx_SetColor(C_BROWN);
        gfx_FillRectangle(px + 2, py + 8, 28, 6);
        hud_draw("atrapados: ", caught, goal, t, tt, 0, 0);
        frame_end();
    }
}

/* ======================================================================
 * 6 y 12. revenge part one / two  -  Los wawas atacan; [2nd] para golpear
 * ====================================================================== */
#define REV_MAX 6

typedef struct {
    int hp;
    int speed;  /* <<8 */
} wtype_t;

static const wtype_t wtypes[6] = {
    {1, 200},  /* normal */
    {1, 360},  /* rojo: rápido */
    {3, 140},  /* azul: duro y lento */
    {2, 230},  /* verde */
    {1, 300},  /* amarillo */
    {2, 260},  /* morado */
};

typedef struct {
    int x, y, vx, vy, hp, state, timer, hit;
} petro_t;

static result_t revenge(int total, int ntypes, bool boss) {
    obj_t w[REV_MAX];
    int px = 153, py = 120, hearts = 5, inv = 0, i;
    int facing = 0;          /* 0 der, 1 izq, 2 arriba, 3 abajo */
    int atk = 0, cool = 0;   /* ataque */
    int spawned = 0, killed = 0, spawn = 20;
    /* jefe */
    bool boss_on = false;
    petro_t pb[2];                        /* en modo Funny hay dos Petrovich */
    const int nb = g_funny ? 2 : 1;
    const int bmax = 24;
    int k;

    for (i = 0; i < REV_MAX; i++) { w[i].alive = false; w[i].dead = 0; }

    for (;;) {
        int ax = 0, ay = 0, aw = 0, ah = 0;

        input_read();
        if (in.quit_p) return RES_QUIT;
        move_player(&px, &py, 3, 14, 18, HUD_H);
        if (in.right) facing = 0;
        else if (in.left) facing = 1;
        else if (in.up) facing = 2;
        else if (in.down) facing = 3;

        if (cool) cool--;
        if (in.act_p && !cool) {
            atk = 6;
            cool = 10;
        }
        if (atk) {
            atk--;
            switch (facing) {
                case 0: ax = px + 12; ay = py - 4; aw = 22; ah = 26; break;
                case 1: ax = px - 20; ay = py - 4; aw = 22; ah = 26; break;
                case 2: ax = px - 6; ay = py - 20; aw = 26; ah = 22; break;
                default: ax = px - 6; ay = py + 14; aw = 26; ah = 22; break;
            }
        }

        /* aparecen wawas por los bordes */
        if (spawned < total && --spawn <= 0) {
            for (i = 0; i < REV_MAX; i++) {
                if (!w[i].alive && !w[i].dead) {
                    int side = rnd(0, 3);
                    w[i].type = (uint8_t)rnd(0, ntypes - 1);
                    w[i].hp = wtypes[w[i].type].hp;
                    w[i].alive = true;
                    w[i].timer = 0;
                    if (side == 0) { w[i].x = FX(-16); w[i].y = FX(rnd(HUD_H, SCR_H - 16)); }
                    else if (side == 1) { w[i].x = FX(SCR_W); w[i].y = FX(rnd(HUD_H, SCR_H - 16)); }
                    else if (side == 2) { w[i].x = FX(rnd(0, SCR_W - 16)); w[i].y = FX(HUD_H - 16); }
                    else { w[i].x = FX(rnd(0, SCR_W - 16)); w[i].y = FX(SCR_H); }
                    spawned++;
                    break;
                }
            }
            spawn = rnd(25, 45);
        }

        for (i = 0; i < REV_MAX; i++) {
            int wx, wy;
            if (!w[i].alive) continue;
            wx = PX(w[i].x);
            wy = PX(w[i].y);
            if (w[i].timer) {
                /* retroceso tras un golpe */
                w[i].timer--;
            } else {
                aim(wx, wy, px, py, wtypes[w[i].type].speed, &w[i].vx, &w[i].vy);
                if (w[i].type == 4) {  /* el amarillo se mueve a lo loco */
                    w[i].vx += rnd(-200, 200);
                    w[i].vy += rnd(-200, 200);
                }
            }
            w[i].x += w[i].vx;
            w[i].y += w[i].vy;
            wx = PX(w[i].x);
            wy = PX(w[i].y);

            if (atk && overlap(ax, ay, aw, ah, wx, wy, 16, 16) && w[i].timer == 0) {
                if (--w[i].hp <= 0) {
                    kill_obj(&w[i]);
                    killed++;
                    continue;
                }
                w[i].vx = -w[i].vx * 3;
                w[i].vy = -w[i].vy * 3;
                w[i].timer = 8;
            }
            if (!inv && overlap(px + 2, py + 2, 10, 14, wx + 2, wy + 2, 12, 12)) {
                hearts--;
                inv = IFRAMES;
            }
        }
        tick_dead(w, REV_MAX);

        if (killed >= total) {
            if (!boss) return RES_WIN;
            if (!boss_on) {
                boss_on = true;
                for (k = 0; k < nb; k++) {
                    pb[k].hp = bmax;
                    pb[k].x = FX(nb == 1 ? (SCR_W - PETRO_W) / 2 : 60 + k * (SCR_W - 120 - PETRO_W));
                    pb[k].y = FX(HUD_H - PETRO_H);
                    pb[k].vx = pb[k].vy = 0;
                    pb[k].state = 0;
                    pb[k].timer = SEC(2) + k * SEC(1);
                    pb[k].hit = 0;
                }
            }
        }

        if (boss_on) {
            int alive = 0;
            for (k = 0; k < nb; k++) {
                petro_t *b = &pb[k];
                int bpx = PX(b->x), bpy = PX(b->y);
                if (b->hp <= 0) continue;
                alive++;
                if (b->hit) b->hit--;
                switch (b->state) {
                    case 0:  /* entrada y persecución lenta */
                        aim(bpx + PETRO_W / 2, bpy + PETRO_H / 2, px + 7, py + 9, 150, &b->vx, &b->vy);
                        if (--b->timer <= 0) { b->state = 1; b->timer = 20; }
                        break;
                    case 1:  /* aviso: tiembla antes de embestir */
                        b->vx = rnd(-256, 256);
                        b->vy = rnd(-256, 256);
                        if (--b->timer <= 0) {
                            b->state = 2;
                            b->timer = 22;
                            aim(bpx + PETRO_W / 2, bpy + PETRO_H / 2, px + 7, py + 9, FX(5) + (bmax - b->hp) * 16, &b->vx, &b->vy);
                        }
                        break;
                    default: /* embestida */
                        if (--b->timer <= 0) { b->state = 0; b->timer = rnd(SEC(1), SEC(2)); }
                        break;
                }
                b->x += b->vx;
                b->y += b->vy;
                b->x = clampi(b->x, 0, FX(SCR_W - PETRO_W));
                b->y = clampi(b->y, FX(HUD_H - PETRO_H), FX(SCR_H - PETRO_H));
                bpx = PX(b->x);
                bpy = PX(b->y);

                if (atk && !b->hit && overlap(ax, ay, aw, ah, bpx + 2, bpy + 4, PETRO_W - 4, PETRO_H - 8)) {
                    b->hit = 10;
                    b->hp--;
                }
                if (!inv && overlap(px + 2, py + 2, 10, 14, bpx + 4, bpy + 8, PETRO_W - 8, PETRO_H - 12)) {
                    hearts--;
                    inv = IFRAMES;
                }
            }
            if (alive == 0) return RES_WIN;
        }

        if (inv) inv--;
        if (hearts <= 0) return RES_LOSE;

        /* dibujo */
        gfx_FillScreen(C_FLOOR);
        gfx_SetColor(C_DBROWN);
        for (i = HUD_H + 24; i < SCR_H; i += 32) gfx_HorizLine(0, i, SCR_W);
        for (i = 0; i < REV_MAX; i++) draw_obj_wawa16(&w[i]);
        if (boss_on)
            for (k = 0; k < nb; k++)
                if (pb[k].hp > 0 && !(pb[k].hit & 2))
                    gfx_TransparentSprite(spr_petro, PX(pb[k].x), PX(pb[k].y));
        if (!(inv & 2))
            gfx_TransparentSprite(spr_player, px, py);
        if (atk) {
            gfx_SetColor(C_WHITE);
            switch (facing) {
                case 0: gfx_Line(px + 16, py - 2, px + 30, py + 18); gfx_Line(px + 17, py - 2, px + 31, py + 18); break;
                case 1: gfx_Line(px - 2, py - 2, px - 16, py + 18); gfx_Line(px - 3, py - 2, px - 17, py + 18); break;
                case 2: gfx_Line(px - 4, py - 4, px + 18, py - 14); gfx_Line(px - 4, py - 5, px + 18, py - 15); break;
                default: gfx_Line(px - 4, py + 30, px + 18, py + 20); gfx_Line(px - 4, py + 31, px + 18, py + 21); break;
            }
        }
        if (boss_on) {
            hud_draw(NULL, 0, -1, 0, 0, hearts, 5);
            text_at("PETROVICH", 4, 4, C_RED);
            gfx_SetColor(C_BLACK);
            gfx_FillRectangle(82, 4, 64, 8);
            gfx_SetColor(C_RED);
            {
                int hp = 0;
                for (k = 0; k < nb; k++) hp += pb[k].hp > 0 ? pb[k].hp : 0;
                gfx_FillRectangle(83, 5, hp * 62 / (bmax * nb), 6);
            }
        } else {
            hud_draw("wawas: ", killed, total, 0, 0, hearts, 5);
        }
        if (inv > IFRAMES - 4) hud_flash_damage();
        frame_end();
    }
}

result_t mg_revenge1(void) { return revenge(10, 1, false); }
result_t mg_revenge2(void) { return revenge(18, 6, true); }

/* ======================================================================
 * 7. dont touch the red wawas!!!  -  Llega a la bandera sin tocar los rojos
 * ====================================================================== */
result_t mg_redwawas(void) {
    obj_t r[9];
    const int sx = 6, sy = 214;          /* salida */
    const int fx = 292, fy = HUD_H + 6;  /* bandera */
    int px = sx, py = sy, hearts = 3, inv = 0, i;
    const int tt = time_limit(30);
    int t = tt;

    for (i = 0; i < 9; i++) {
        r[i].type = W_RED;
        r[i].alive = true;
        r[i].dead = 0;
        if (i < 5) {   /* filas horizontales */
            r[i].x = FX(rnd(20, 280));
            r[i].y = FX(HUD_H + 26 + i * 38);
            r[i].vx = rnd_vel(384, 768);
            r[i].vy = 0;
        } else {       /* columnas verticales */
            r[i].x = FX(50 + (i - 5) * 66);
            r[i].y = FX(rnd(HUD_H, 200));
            r[i].vx = 0;
            r[i].vy = rnd_vel(384, 640);
        }
    }

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        move_player(&px, &py, 3, 14, 18, HUD_H);

        for (i = 0; i < 9; i++) {
            bounce(&r[i], 16, 16, HUD_H);
            if (!inv && overlap(px + 2, py + 2, 10, 14, PX(r[i].x) + 2, PX(r[i].y) + 2, 12, 12)) {
                hearts--;
                inv = IFRAMES;
                px = sx;
                py = sy;
            }
        }
        if (inv) inv--;
        if (hearts <= 0) return RES_LOSE;
        if (overlap(px, py, 14, 18, fx, fy, 20, 24)) return RES_WIN;
        if (--t <= 0) return RES_LOSE;

        gfx_FillScreen(C_WHITE);
        gfx_SetColor(C_LGREY);
        gfx_FillRectangle(0, 206, 30, 34);   /* zona de salida */
        /* bandera */
        gfx_SetColor(C_DGREY);
        gfx_VertLine(fx + 2, fy, 24);
        gfx_VertLine(fx + 3, fy, 24);
        gfx_SetColor(C_YELLOW);
        gfx_FillTriangle(fx + 4, fy, fx + 4, fy + 10, fx + 18, fy + 5);
        for (i = 0; i < 9; i++) draw_obj_wawa16(&r[i]);
        if (!(inv & 2)) gfx_TransparentSprite(spr_player, px, py);
        hud_draw("ve a la bandera", 0, -1, t, tt, hearts, 3);
        if (inv > IFRAMES - 4) hud_flash_damage();
        frame_end();
    }
}

/* ======================================================================
 * 8. survive the dogs for 30 seconds  -  Eres un wawa: esquiva a los
 *    perros (que son Petrovich en pequeño)
 * ====================================================================== */
result_t mg_dogs(void) {
    obj_t d[6];
    int px = 153, py = 120, hearts = 3, inv = 0, i, ndogs = 0, spawn = 0;
    int t = SEC(30);

    for (i = 0; i < 6; i++) d[i].alive = false;

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        move_player(&px, &py, 3, 14, 18, HUD_H);

        if (ndogs < 6 && --spawn <= 0) {
            d[ndogs].alive = true;
            d[ndogs].x = FX(rnd(0, 1) ? -DOG_W : SCR_W);
            d[ndogs].y = FX(rnd(HUD_H, SCR_H - DOG_H));
            d[ndogs].timer = 0;
            ndogs++;
            spawn = ndogs < 2 ? SEC(1) : SEC(5);
        }

        for (i = 0; i < ndogs; i++) {
            int dx = PX(d[i].x), dy = PX(d[i].y);
            if (--d[i].timer <= 0) {
                /* vuelven a apuntar cada poco, con algo de error */
                aim(dx + DOG_W / 2, dy + DOG_H / 2, px + 7 + rnd(-20, 20), py + 9 + rnd(-20, 20),
                    230 + i * 20, &d[i].vx, &d[i].vy);
                d[i].timer = rnd(8, 16);
            }
            d[i].x += d[i].vx;
            d[i].y += d[i].vy;
            if (!inv && overlap(px + 2, py + 2, 10, 14, PX(d[i].x) + 2, PX(d[i].y) + 4, DOG_W - 4, DOG_H - 6)) {
                hearts--;
                inv = IFRAMES;
            }
        }
        if (inv) inv--;
        if (hearts <= 0) return RES_LOSE;
        if (--t <= 0) return RES_WIN;   /* ¡sobreviviste! */

        gfx_FillScreen(C_GREEN);
        gfx_SetColor(C_DGREEN);
        for (i = 0; i < 12; i++) gfx_FillCircle((i * 97) % 310 + 5, (i * 53) % 210 + 25, 3);
        for (i = 0; i < ndogs; i++)
            gfx_TransparentSprite(spr_dog_petro, PX(d[i].x), PX(d[i].y));
        /* aquí juegas como un wawa */
        if (!(inv & 2)) gfx_TransparentSprite(spr_wawa16[W_NORMAL], px - 1, py + 2);
        hud_draw("aguanta!", 0, -1, t, SEC(30), hearts, 3);
        if (inv > IFRAMES - 4) hud_flash_damage();
        frame_end();
    }
}

/* ======================================================================
 * 9. crush th wawas before they get to the end!!!!  -  Baja la prensa
 * ====================================================================== */
result_t mg_crush(void) {
    obj_t w[8];
    const int floor_y = 200, cx = 140, cw = 44, ch = 40;
    const int goal = 15;
    int cy = HUD_H + 8;     /* parte de arriba de la prensa */
    int hearts = 3, crushed = 0, spawn = 10, i, flash = 0;

    for (i = 0; i < 8; i++) { w[i].alive = false; w[i].dead = 0; }

    for (;;) {
        input_read();
        if (in.quit_p) return RES_QUIT;
        if (in.down) cy += 7;
        if (in.up) cy -= 4;
        cy = clampi(cy, HUD_H + 4, floor_y - ch);

        if (--spawn <= 0) {
            for (i = 0; i < 8; i++) {
                if (!w[i].alive && !w[i].dead) {
                    w[i].alive = true;
                    w[i].type = W_NORMAL;
                    w[i].x = FX(-16);
                    w[i].y = FX(floor_y - 16);
                    w[i].vx = rnd(256, 520);
                    break;
                }
            }
            spawn = rnd(30, 55);
        }

        for (i = 0; i < 8; i++) {
            int wx;
            if (!w[i].alive) continue;
            w[i].x += w[i].vx;
            wx = PX(w[i].x);
            if (cy + ch > floor_y - 12 && overlap(cx, cy, cw, ch, wx + 2, floor_y - 16, 12, 16)) {
                kill_obj(&w[i]);
                crushed++;
            } else if (wx > SCR_W) {
                w[i].alive = false;
                hearts--;
                flash = 6;
            }
        }
        tick_dead(w, 8);
        if (flash) flash--;
        if (hearts <= 0) return RES_LOSE;
        if (crushed >= goal) return RES_WIN;

        gfx_FillScreen(C_LGREY);
        gfx_SetColor(C_DGREY);
        gfx_FillRectangle(0, floor_y, SCR_W, SCR_H - floor_y);
        gfx_SetColor(C_RED);
        gfx_FillRectangle(SCR_W - 6, floor_y - 40, 6, 40);   /* meta */
        for (i = 0; i < 8; i++) draw_obj_wawa16(&w[i]);
        /* prensa */
        gfx_SetColor(C_GREY);
        gfx_FillRectangle(cx + cw / 2 - 4, HUD_H, 8, cy - HUD_H);
        gfx_SetColor(C_BLACK);
        gfx_FillRectangle(cx, cy, cw, ch);
        gfx_SetColor(C_GREY);
        gfx_FillRectangle(cx + 2, cy + 2, cw - 4, ch - 4);
        gfx_SetColor(C_YELLOW);
        for (i = 0; i < cw - 4; i += 8)
            gfx_FillTriangle(cx + 2 + i, cy + ch - 6, cx + 6 + i, cy + ch - 2, cx + 2 + i, cy + ch - 2);
        hud_draw("aplastados: ", crushed, goal, 0, 0, hearts, 3);
        if (flash) hud_flash_damage();
        frame_end();
    }
}

/* ======================================================================
 * 10. gameboy  -  Plataformas en verde Game Boy; toca a todos los wawas
 * ====================================================================== */
typedef struct { int16_t x, y, w; } plat_t;
static const plat_t plats[] = {
    {0, 224, 320},     /* suelo */
    {30, 186, 70},
    {130, 160, 60},
    {220, 186, 80},
    {10, 128, 70},
    {240, 124, 70},
    {110, 98, 100},
    {20, 70, 60},
    {250, 66, 60},
};
#define NPLATS (int)(sizeof plats / sizeof plats[0])

result_t mg_gameboy(void) {
    obj_t w[6];
    static const int16_t wpos[6][2] = {
        {50, 170}, {150, 144}, {270, 108}, {30, 54}, {270, 50}, {150, 82},
    };
    int x = FX(150), y = FX(200), vy = 0, i, left = 6;
    bool ground = false;
    const int tt = time_limit(30);
    int t = tt;

    for (i = 0; i < 6; i++) {
        w[i].x = FX(wpos[i][0]);
        w[i].y = FX(wpos[i][1]);
        w[i].type = W_GB;
        w[i].alive = true;
        w[i].dead = 0;
    }

    for (;;) {
        int oldy = PX(y);
        input_read();
        if (in.quit_p) return RES_QUIT;
        if (in.left) x -= FX(3);
        if (in.right) x += FX(3);
        x = clampi(x, 0, FX(SCR_W - 14));
        if ((in.act_p || in.up_p) && ground) vy = -FX(6) - 64;
        vy += 90;
        if (vy > FX(7)) vy = FX(7);
        y += vy;

        /* aterrizar en plataformas (solo cayendo) */
        ground = false;
        if (vy >= 0) {
            for (i = 0; i < NPLATS; i++) {
                int feet_old = oldy + 18, feet = PX(y) + 18;
                if (PX(x) + 12 > plats[i].x && PX(x) + 2 < plats[i].x + plats[i].w &&
                    feet_old <= plats[i].y && feet >= plats[i].y) {
                    y = FX(plats[i].y - 18);
                    vy = 0;
                    ground = true;
                }
            }
        }
        if (PX(y) < HUD_H) { y = FX(HUD_H); vy = 0; }

        for (i = 0; i < 6; i++) {
            if (w[i].alive && overlap(PX(x) + 1, PX(y) + 1, 12, 16, PX(w[i].x) + 1, PX(w[i].y), 14, 16)) {
                kill_obj(&w[i]);
                left--;
            }
        }
        tick_dead(w, 6);
        if (left == 0) return RES_WIN;
        if (--t <= 0) return RES_LOSE;

        gfx_FillScreen(C_GB3);
        gfx_SetColor(C_GB2);
        for (i = 0; i < NPLATS; i++) gfx_FillRectangle(plats[i].x, plats[i].y + 3, plats[i].w, 5);
        gfx_SetColor(C_GB1);
        for (i = 0; i < NPLATS; i++) gfx_FillRectangle(plats[i].x, plats[i].y, plats[i].w, 3);
        for (i = 0; i < 6; i++) {
            if (w[i].alive) gfx_TransparentSprite(spr_wawa16[W_GB], PX(w[i].x), PX(w[i].y));
            else if (w[i].dead & 2) {
                gfx_SetColor(C_GB0);
                gfx_FillRectangle(PX(w[i].x) + 1, PX(w[i].y) + 11, 14, 4);
            }
        }
        /* jugador en tonos Game Boy */
        gfx_SetColor(C_GB0);
        gfx_FillRectangle(PX(x), PX(y) + 4, 14, 14);
        gfx_SetColor(C_GB1);
        gfx_FillRectangle(PX(x) + 2, PX(y) + 6, 10, 10);
        /* HUD en verde */
        gfx_SetColor(C_GB0);
        gfx_FillRectangle(0, 0, SCR_W, HUD_H);
        gfx_SetTextFGColor(C_GB3);
        gfx_SetTextXY(4, 4);
        gfx_PrintString("GAMEBOY  wawas: ");
        gfx_PrintInt(6 - left, 1);
        gfx_PrintString("/6");
        gfx_SetColor(C_GB1);
        gfx_FillRectangle(230, 4, 62, 8);
        gfx_SetColor(C_GB3);
        gfx_FillRectangle(231, 5, t * 60 / tt, 6);
        gfx_SetTextXY(296, 4);
        gfx_PrintInt((t + FPS - 1) / FPS, 2);
        frame_end();
    }
}

/* ======================================================================
 * 11. rob the wawa  -  Roba el wawa del pedestal y vuelve a la puerta
 * ====================================================================== */
result_t mg_rob(void) {
    obj_t b[6];
    const int door_x = 4, ped_x = 280;
    const int top = HUD_H + 10, bot = SCR_H - 10;
    const int nl = g_funny ? 3 : 2;   /* modo Funny: 3 luces */
    const int lx2[2] = {100, 196}, lx3[3] = {80, 148, 216};
    const int *lx = g_funny ? lx3 : lx2;
    int px = 10, py = 120, hearts = 3, inv = 0, i, frame = 0, shoot = 0;
    bool have = false;

    for (i = 0; i < 6; i++) b[i].alive = false;

    for (;;) {
        bool light_on[3];
        input_read();
        if (in.quit_p) return RES_QUIT;
        move_player(&px, &py, 3, 14, 18, top);
        if (py > bot - 18) py = bot - 18;
        frame++;

        /* las luces se encienden y apagan */
        light_on[0] = !have && ((frame / 40) % 2 == 0);
        light_on[1] = !have && (((frame + 25) / 35) % 2 == 0);
        light_on[2] = !have && (((frame + 12) / 30) % 2 == 0);

        for (i = 0; i < nl; i++) {
            if (light_on[i] && !inv && overlap(px + 2, py, 10, 18, lx[i], top, 16, bot - top)) {
                hearts--;
                inv = IFRAMES;
                px = 10;
                py = 120;
            }
        }

        if (!have && overlap(px, py, 14, 18, ped_x, 104, 24, 30)) have = true;

        /* con el wawa robado, el cañón dispara cada segundo */
        if (have && ++shoot >= FPS) {
            shoot = 0;
            for (i = 0; i < 6; i++) {
                if (!b[i].alive) {
                    b[i].alive = true;
                    b[i].x = FX(SCR_W - 20);
                    b[i].y = FX(top + 10);
                    aim(SCR_W - 20, top + 10, px + 7, py + 9, FX(4), &b[i].vx, &b[i].vy);
                    break;
                }
            }
        }
        for (i = 0; i < 6; i++) {
            if (!b[i].alive) continue;
            b[i].x += b[i].vx;
            b[i].y += b[i].vy;
            if (b[i].y < FX(top) || b[i].y > FX(bot - 4)) b[i].vy = -b[i].vy;  /* rebotan */
            if (b[i].x < FX(-6)) b[i].alive = false;
            if (!inv && overlap(px + 2, py + 2, 10, 14, PX(b[i].x) - 3, PX(b[i].y) - 3, 6, 6)) {
                hearts--;
                inv = IFRAMES;
                b[i].alive = false;
            }
        }
        if (inv) inv--;
        if (hearts <= 0) return RES_LOSE;
        if (have && px < door_x + 16) return RES_WIN;

        gfx_FillScreen(C_DGREY);
        gfx_SetColor(C_DBLUE);
        gfx_FillRectangle(0, top, SCR_W, bot - top);
        /* puerta */
        gfx_SetColor(C_BROWN);
        gfx_FillRectangle(door_x - 4, 100, 12, 40);
        gfx_SetColor(C_YELLOW);
        gfx_SetPixel(door_x + 4, 120);
        /* pedestal */
        gfx_SetColor(C_LGREY);
        gfx_FillRectangle(ped_x, 122, 24, 14);
        if (!have) gfx_TransparentSprite(spr_wawa16[W_NORMAL], ped_x + 4, 106);
        /* luces */
        for (i = 0; i < nl; i++) {
            gfx_SetColor(light_on[i] ? C_YELLOW : C_DGREY);
            gfx_FillRectangle(lx[i] - 4, top, 24, 6);
            if (light_on[i]) {
                gfx_SetColor(C_ORANGE);
                gfx_FillRectangle(lx[i], top + 6, 16, bot - top - 6);
            }
        }
        /* cañón */
        if (have) {
            gfx_SetColor(C_BLACK);
            gfx_FillRectangle(SCR_W - 20, top, 20, 16);
            gfx_SetColor(C_RED);
            for (i = 0; i < 6; i++)
                if (b[i].alive) gfx_FillCircle(PX(b[i].x), PX(b[i].y), 3);
        }
        if (!(inv & 2)) {
            gfx_TransparentSprite(spr_player, px, py);
            if (have) gfx_TransparentSprite(spr_wawa16[W_NORMAL], px - 2, py - 14);
        }
        hud_draw(have ? "vuelve a la puerta" : "roba el wawa", 0, -1, 0, 0, hearts, 3);
        if (inv > IFRAMES - 4) hud_flash_damage();
        frame_end();
    }
}

/* ======================================================================
 * JEFE: Catface (enfadado), según la wiki del juego original:
 *   - Solo ataca con bolas (orbs) que se mueven un poco temblando. Algunas
 *     son verdes y curan; salen más cuanto menos vida te queda.
 *   - Fase 1: bolas directas, anillos, espiral y bolas que caen del techo.
 *   - Con 40 de vida grita, recupera la vida hasta 100 y empieza la fase 2,
 *     que añade bolas que explotan por toda la pantalla.
 *   - En modo Funny lanza dos ataques a la vez y en la fase 2 usa un
 *     francotirador (10 disparos muy rápidos).
 *   Tú: cuadrado azul con 6 vidas. Mantén [2nd] para disparar a Catface.
 * ====================================================================== */
#define ORB_MAX 96
#define PB_MAX 6
#define CF_HP 200      /* vida de Catface */
#define CF_PHASE2 50   /* la fase 2 empieza aquí */
#define CF_LIFE 200    /* vida del jugador */

static const int16_t cos32[32] = {256,251,237,213,181,142,98,50,0,-50,-98,-142,-181,-213,-237,-251,-256,-251,-237,-213,-181,-142,-98,-50,0,50,98,142,181,213,237,251};
static const int16_t sin32[32] = {0,50,98,142,181,213,237,251,256,251,237,213,181,142,98,50,0,-50,-98,-142,-181,-213,-237,-251,-256,-251,-237,-213,-181,-142,-98,-50};

enum { ORB_HIT, ORB_HEAL, ORB_BOMB, ORB_BOOM };
enum { ATK_DIRECT, ATK_PATTERN, ATK_SPIRAL, ATK_FALL, ATK_EXPLODE, ATK_SNIPER };

typedef struct {
    int x, y, vx, vy;
    uint8_t kind, timer;
    bool alive;
} orb_t;

typedef struct {
    int id, t, n, made, rot;
    bool on;
} cf_attack_t;

static orb_t orbs[ORB_MAX];
static int cf_life;

static void orb_spawn(int x, int y, int vx, int vy, uint8_t kind, uint8_t timer) {
    int i;
    for (i = 0; i < ORB_MAX; i++) {
        if (orbs[i].alive) continue;
        orbs[i].alive = true;
        orbs[i].x = x;
        orbs[i].y = y;
        orbs[i].vx = vx;
        orbs[i].vy = vy;
        orbs[i].timer = timer;
        /* bola de curación: más probable con poca vida */
        if (kind == ORB_HIT && rnd(0, 99) < (CF_LIFE - cf_life) / 10) kind = ORB_HEAL;
        orbs[i].kind = kind;
        return;
    }
}

static void attack_start(cf_attack_t *a, int id) {
    a->on = true;
    a->id = id;
    a->t = 0;
    a->made = 0;
    a->rot = rnd(0, 31);
    switch (id) {
        case ATK_DIRECT: a->n = rnd(8, 16); break;
        case ATK_PATTERN: a->n = 8; break;
        case ATK_SPIRAL: a->n = 19; break;
        case ATK_FALL: a->n = rnd(15, 25); break;
        case ATK_EXPLODE: a->n = rnd(30, 45); break;
        default: a->n = 10; break;
    }
}

/* Un paso de un ataque. (cx, cy) = centro de Catface; (tx, ty) = jugador */
static void attack_step(cf_attack_t *a, int cx, int cy, int tx, int ty) {
    int vx, vy, k, i;
    switch (a->id) {
        case ATK_DIRECT:   /* bolas directas al jugador */
            if (a->t % 4 == 0 && a->made < a->n) {
                aim(cx, cy, tx + rnd(-12, 12), ty + rnd(-12, 12), 3 * 256, &vx, &vy);
                orb_spawn(FX(cx), FX(cy), vx, vy, ORB_HIT, 0);
                a->made++;
            }
            if (a->made >= a->n) a->on = false;
            break;
        case ATK_PATTERN:  /* 8 anillos de 5-7 bolas, cada 0,25 s */
            if (a->t % 8 == 0 && a->made < a->n) {
                k = rnd(5, 7);
                for (i = 0; i < k; i++) {
                    int ang = (a->rot + i * 32 / k) & 31;
                    orb_spawn(FX(cx), FX(cy), cos32[ang] * 2, sin32[ang] * 2, ORB_HIT, 0);
                }
                a->rot += 3;
                a->made++;
            }
            if (a->made >= a->n) a->on = false;
            break;
        case ATK_SPIRAL:   /* espiral de 19 bolas */
            if (a->t % 2 == 0 && a->made < a->n) {
                int ang = (a->rot + a->made * 3) & 31;
                orb_spawn(FX(cx), FX(cy), cos32[ang] * 5 / 2, sin32[ang] * 5 / 2, ORB_HIT, 0);
                a->made++;
            }
            if (a->made >= a->n) a->on = false;
            break;
        case ATK_FALL:     /* caen del techo hacia donde estás */
            if (a->t % 3 == 0 && a->made < a->n) {
                orb_spawn(FX(clampi(tx + rnd(-40, 40), 4, SCR_W - 4)), FX(HUD_H + 2), rnd(-40, 40), FX(3), ORB_HIT, 0);
                a->made++;
            }
            if (a->made >= a->n) a->on = false;
            break;
        case ATK_EXPLODE:  /* bolas por todas partes que explotan a los 0,4 s */
            if (a->t < 30 && a->made < a->n) {
                for (i = 0; i < 2 && a->made < a->n; i++, a->made++)
                    orb_spawn(FX(rnd(8, SCR_W - 8)), FX(rnd(HUD_H + 8, SCR_H - 8)), 0, 0, ORB_BOMB, 12);
            }
            if (a->made >= a->n) a->on = false;
            break;
        default:           /* francotirador (Gamer Catface) */
            if (a->t % 2 == 0 && a->made < a->n) {
                aim(cx, cy, tx, ty, 7 * 256, &vx, &vy);
                orb_spawn(FX(cx), FX(cy), vx, vy, ORB_HIT, 0);
                a->made++;
            }
            if (a->made >= a->n) a->on = false;
            break;
    }
    a->t++;
}

static const char *const cf_lines[] = {
    "Ah, look at who it is.",
    "I'm talking about you,",
    "You enjoy this game and its confines.",
    "Since you enjoy fun so much, how about a fight?",
    "That should keep you entertained.",
};
static const char *const gamer_lines[] = {
    "le player!!!!1",
    "i chalengz you to fight me!!!",
    "because u like game!",
    "i thibk idk",
    "whatevs FIGHT ME",
};

static void cf_draw_face(int x, int y, int glow, uint8_t color) {
    gfx_SetColor(color);
    gfx_FillCircle(x + CATFACE_W / 2, y + CATFACE_H / 2, CATFACE_H / 2 + glow);
    gfx_TransparentSprite(spr_catface, x, y);
}

/* Diálogo antes de la pelea; devuelve false si el jugador sale */
static bool cf_intro(void) {
    const char *const *lines = g_funny ? gamer_lines : cf_lines;
    int line = 0, t = 0;
    wait_release();
    while (line < 5) {
        input_read();
        if (in.quit_p) return false;
        t++;
        if (in.ok_p && t > 6) { line++; t = 0; continue; }
        if (t > SEC(3)) { line++; t = 0; continue; }
        gfx_FillScreen(C_BLACK);
        cf_draw_face((SCR_W - CATFACE_W) / 2 + rnd(-1, 1), 50 + rnd(-1, 1), 4 + line * 2, C_DRED);
        gfx_SetTextScale(1, 1);
        {
            /* el texto aparece letra a letra */
            char buf[52];
            int n = t / 2, k;
            for (k = 0; k < n && lines[line][k] && k < 51; k++) buf[k] = lines[line][k];
            buf[k] = '\0';
            text_center(buf, 170, 1, g_funny ? C_YELLOW : C_RED);
        }
        text_center("[2nd]", 222, 1, C_DGREY);
        frame_end();
    }
    return true;
}

result_t mg_catface(void) {
    cf_attack_t atk[2];
    obj_t pb[PB_MAX];
    int px = 153, py = 200, inv = 0, i, cool = 0, frame = 0;
    int cx = (SCR_W - CATFACE_W) / 2, cy = HUD_H + 10;
    int hp = CF_HP, gap = SEC(1), tele = 0, scream = 0, hit = 0;
    bool phase2 = false;
    const int nslots = g_funny ? 2 : 1;

    if (!cf_intro()) return RES_QUIT;
    cf_life = CF_LIFE;
    for (i = 0; i < ORB_MAX; i++) orbs[i].alive = false;
    for (i = 0; i < PB_MAX; i++) pb[i].alive = false;
    atk[0].on = atk[1].on = false;
    wait_release();

    for (;;) {
        int ccx, ccy;
        input_read();
        if (in.quit_p) return RES_QUIT;
        frame++;
        move_player(&px, &py, 3, 16, 16, HUD_H);
        ccx = cx + CATFACE_W / 2;
        ccy = cy + CATFACE_H / 2;

        /* disparos del jugador (mantén [2nd]) */
        if (cool) cool--;
        if (in.act && !cool && !scream) {
            for (i = 0; i < PB_MAX; i++) {
                if (pb[i].alive) continue;
                pb[i].alive = true;
                pb[i].x = FX(px + 8);
                pb[i].y = FX(py + 8);
                aim(px + 8, py + 8, ccx, ccy, FX(6), &pb[i].vx, &pb[i].vy);
                cool = 4;
                break;
            }
        }
        for (i = 0; i < PB_MAX; i++) {
            int bx, by;
            if (!pb[i].alive) continue;
            pb[i].x += pb[i].vx;
            pb[i].y += pb[i].vy;
            bx = PX(pb[i].x);
            by = PX(pb[i].y);
            if (bx < 0 || bx >= SCR_W || by < HUD_H || by >= SCR_H) { pb[i].alive = false; continue; }
            if (!tele && overlap(bx - 1, by - 1, 3, 3, cx + 4, cy + 4, CATFACE_W - 8, CATFACE_H - 8)) {
                pb[i].alive = false;
                hit = 4;
                if (!scream) hp--;
            }
        }
        if (hit) hit--;

        /* a 50 de vida: grita y se cura entera (fase 2) */
        if (!phase2 && hp <= CF_PHASE2) {
            phase2 = true;
            scream = SEC(2);
            atk[0].on = atk[1].on = false;
            for (i = 0; i < ORB_MAX; i++) orbs[i].alive = false;
        }
        if (scream) {
            scream--;
            hp = hp + 3 < CF_HP ? hp + 3 : CF_HP;
            if (!scream) gap = 20;
        }
        if (phase2 && hp <= 0) return RES_WIN;

        /* ataques: se teletransporta y empieza uno nuevo */
        if (!scream) {
            bool busy = false;
            for (i = 0; i < nslots; i++) if (atk[i].on) busy = true;
            if (!busy && --gap <= 0) {
                int nkinds = phase2 ? (g_funny ? 6 : 5) : 4;
                cx = rnd(10, SCR_W - CATFACE_W - 10);
                cy = rnd(HUD_H + 4, 90);
                tele = 8;
                for (i = 0; i < nslots; i++) {
                    int id = rnd(0, nkinds - 1);
                    if (i == 1 && id == atk[0].id) id = (id + 1) % nkinds;
                    attack_start(&atk[i], id);
                }
                gap = phase2 ? 22 : 34;
            }
            if (tele) tele--;
            else
                for (i = 0; i < nslots; i++)
                    if (atk[i].on) attack_step(&atk[i], ccx, ccy, px + 8, py + 8);
        }

        /* bolas */
        for (i = 0; i < ORB_MAX; i++) {
            orb_t *o = &orbs[i];
            int ox, oy;
            if (!o->alive) continue;
            if (o->kind == ORB_BOMB) {
                if (--o->timer == 0) { o->kind = ORB_BOOM; o->timer = 8; }
            } else if (o->kind == ORB_BOOM) {
                if (--o->timer == 0) { o->alive = false; continue; }
            } else {
                /* movimiento un poco tembloroso */
                o->x += o->vx + sin32[(frame * 3 + i * 7) & 31] / 3;
                o->y += o->vy + cos32[(frame * 3 + i * 5) & 31] / 3;
            }
            ox = PX(o->x);
            oy = PX(o->y);
            if (ox < -6 || ox > SCR_W + 6 || oy < HUD_H - 6 || oy > SCR_H + 6) { o->alive = false; continue; }
            if (o->kind == ORB_BOOM) {
                if (!inv && o->timer > 4 && overlap(px + 1, py + 1, 14, 14, ox - 10, oy - 10, 20, 20)) {
                    cf_life -= 20;
                    inv = 20;
                }
            } else if (o->kind != ORB_BOMB && overlap(px + 3, py + 3, 10, 10, ox - 3, oy - 3, 6, 6)) {
                if (o->kind == ORB_HEAL) {
                    cf_life = cf_life + 10 < CF_LIFE ? cf_life + 10 : CF_LIFE;
                    o->alive = false;
                } else if (!inv) {
                    cf_life -= 10;
                    inv = 20;
                    o->alive = false;
                }
            }
        }
        if (inv) inv--;
        if (cf_life <= 0) return RES_LOSE;

        /* dibujo */
        {
            int sx = scream ? rnd(-4, 4) : 0, sy = scream ? rnd(-4, 4) : 0;
            gfx_FillScreen(C_BLACK);
            gfx_SetColor(C_DGREY);   /* estática */
            for (i = 0; i < 40; i++) gfx_SetPixel(rnd(0, SCR_W - 1), rnd(HUD_H, SCR_H - 1));
            if (!(tele & 2))   /* al recibir un golpe el brillo parpadea en blanco */
                cf_draw_face(cx + sx, cy + sy, phase2 ? 6 : 2, (hit & 2) ? C_WHITE : C_DRED);
            for (i = 0; i < ORB_MAX; i++) {
                orb_t *o = &orbs[i];
                int ox, oy;
                if (!o->alive) continue;
                ox = PX(o->x) + sx;
                oy = PX(o->y) + sy;
                switch (o->kind) {
                    case ORB_HEAL: gfx_SetColor(C_GREEN); gfx_FillCircle(ox, oy, 3); break;
                    case ORB_BOMB: gfx_SetColor((o->timer & 2) ? C_RED : C_DRED); gfx_Circle(ox, oy, 6); break;
                    case ORB_BOOM: gfx_SetColor(C_ORANGE); gfx_FillCircle(ox, oy, 10 - o->timer); break;
                    default:
                        gfx_SetColor(C_RED); gfx_FillCircle(ox, oy, 3);
                        gfx_SetColor(C_WHITE); gfx_SetPixel(ox - 1, oy - 1);
                        break;
                }
            }
            gfx_SetColor(C_LBLUE);
            for (i = 0; i < PB_MAX; i++)
                if (pb[i].alive) gfx_FillRectangle(PX(pb[i].x) - 1, PX(pb[i].y) - 1, 3, 3);
            if (!(inv & 2)) gfx_TransparentSprite(spr_wawa16[W_NORMAL], px, py);
            if (scream) text_center("AAAAAAAAAAH!!", 120 + sy, 3, (scream & 4) ? C_RED : C_WHITE);
        }
        hud_draw(NULL, 0, -1, 0, 0, 0, 0);
        text_at("VIDA", 230, 4, C_WHITE);
        gfx_SetTextFGColor(cf_life <= 50 ? C_RED : C_WHITE);
        gfx_SetTextXY(266, 4);
        gfx_PrintInt(cf_life > 0 ? cf_life : 0, 3);
        text_at(g_funny ? "GAMERFACE" : "CATFACE", 4, 4, C_RED);
        gfx_SetColor(C_BLACK);
        gfx_FillRectangle(76, 4, 70, 8);
        gfx_SetColor(phase2 ? C_RED : C_ORANGE);
        gfx_FillRectangle(77, 5, hp * 68 / CF_HP, 6);
        if (inv > 16) hud_flash_damage();
        frame_end();
    }
}

const minigame_t catface_fight = {
    "catface", "DEATH IS NO ESCAPE", "Mantén [2nd] para disparar", mg_catface,
};

/* ====================================================================== */
const minigame_t minigames[NUM_STAGES] = {
    {"click the wawas", "click the wawas!!", "Haz clic en todos los wawas", mg_click},
    {"spike the wawas", "spike the wawas", "Toca todos los wawas", mg_spike},
    {"shoot the wawas", "shoot the wawa", "Apunta y dispara con [2nd]", mg_shoot},
    {"we're in space!", "we r in space!!!", "Flota y toca los wawas", mg_space},
    {"catch the wawas", "catch the wawas!!!", "Atrapa 15 wawas con la cesta", mg_catch},
    {"revenge part one", "theyre taking revenge....", "Golpea con [2nd]", mg_revenge1},
    {"don't touch the red", "dont touch the red wawas!!!", "Llega a la bandera", mg_redwawas},
    {"survive the dogs", "survive the dogs for 30 seconds", "Eres un wawa: esquiva!", mg_dogs},
    {"crush the wawas", "crush th wawas before they get to the end!!!!", "Baja la prensa con abajo", mg_crush},
    {"gameboy", "gameboy", "Salta con [2nd] o arriba", mg_gameboy},
    {"rob the wawa", "rob the wawa", "Esquiva luces y balas", mg_rob},
    {"revenge part two", "the wawas are taking revenge again!?\?!?!", "Y al final... Petrovich", mg_revenge2},
};
