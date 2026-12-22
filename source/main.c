#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"

#define RGB(r, g, b) C2D_Color32(r, g, b, 255)

static C2D_TextBuf buf;

static void text(float x, float y, float s, u32 color, const char *str) {
    C2D_Text t;
    C2D_TextParse(&t, buf, str);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, x, y, 0.5f, s, s, color);
}

static void rect(float x, float y, float w, float h, u32 c) {
    C2D_DrawRectSolid(x, y, 0.4f, w, h, c);
}

static void gauge(float x, const char *name, int value, u32 color) {
    char s[32];
    int v = value > LIMIT ? LIMIT : value;
    snprintf(s, sizeof s, "%s %d/%d", name, v, LIMIT);
    text(x + 55, 8, 0.5f, RGB(255, 255, 255), s);
    rect(x, 26, 110, 10, RGB(60, 40, 60));
    rect(x, 26, 110.0f * v / LIMIT, 10, color);
}

/* Velvet, dessinee uniquement avec des formes. mood : 0 sourire, 1 ivre */
static void demon(int drunk) {
    u32 hair = RGB(110, 60, 160), skin = RGB(245, 205, 190);
    u32 horn = RGB(230, 220, 200), dark = RGB(40, 15, 45);
    float sway = drunk >= 6 ? ((osGetTime() / 400) % 2 ? 4.0f : -4.0f) : 0.0f;
    float x = 200 + sway;

    C2D_DrawTriangle(x - 45, 70, horn, x - 62, 32, horn, x - 25, 58, horn, 0.3f);
    C2D_DrawTriangle(x + 45, 70, horn, x + 62, 32, horn, x + 25, 58, horn, 0.3f);
    C2D_DrawCircleSolid(x, 105, 0.35f, 60, hair);
    C2D_DrawEllipseSolid(x - 40, 66, 0.4f, 80, 95, skin);
    C2D_DrawTriangle(x - 45, 90, hair, x, 58, hair, x + 10, 88, hair, 0.45f);
    C2D_DrawTriangle(x - 5, 86, hair, x + 5, 58, hair, x + 46, 94, hair, 0.45f);
    C2D_DrawEllipseSolid(x - 28, 103, 0.5f, 18, drunk >= 6 ? 4 : 12, dark);
    C2D_DrawEllipseSolid(x + 10, 103, 0.5f, 18, drunk >= 6 ? 4 : 12, dark);
    if (drunk >= 3) {
        C2D_DrawEllipseSolid(x - 36, 120, 0.5f, 20, 8, RGB(235, 120, 140));
        C2D_DrawEllipseSolid(x + 16, 120, 0.5f, 20, 8, RGB(235, 120, 140));
    }
    C2D_DrawTriangle(x - 12, 133, dark, x + 12, 133, dark, x, 143, dark, 0.5f);
    rect(0, 172, 400, 68, RGB(90, 45, 35));          /* comptoir */
}

static const char *top_line(const Game *g) {
    static char s[96];
    switch (g->state) {
    case ST_TITLE:     return "Un verre pour toi, un verre pour moi.";
    case ST_PICK:      return g->swap ? "Tiens, tu veux échanger ?" : "Choisis bien, mortel...";
    case ST_RESULT:
        snprintf(s, sizeof s, "Toi : +%d     Velvet : +%d", g->got[PLAYER], g->got[DEMON]);
        return s;
    case ST_LEVEL_WON: return "Hic... pas mal. Encore une manche !";
    case ST_LOST:      return "Ton âme reste au bar. Pour toujours.";
    default:           return "Elle ronfle sur le comptoir. Tu es libre !";
    }
}

static void draw_top(const Game *g) {
    char s[32];
    demon(g->state == ST_VICTORY ? LIMIT : g->drunk[DEMON]);
    if (g->state == ST_TITLE) {
        text(200, 8, 0.9f, RGB(255, 110, 160), "DERNIER VERRE");
    } else {
        gauge(8, "Toi", g->drunk[PLAYER], RGB(80, 200, 230));
        gauge(282, "Velvet", g->drunk[DEMON], RGB(255, 90, 150));
        snprintf(s, sizeof s, "Manche %d/%d", g->level + 1, LEVELS);
        text(200, 8, 0.5f, RGB(255, 220, 120), s);
    }
    text(200, 195, 0.55f, RGB(255, 255, 255), top_line(g));
}

static void glass(const Game *g, int i, int cursor) {
    float x = 20 + i * 100;
    bool shown = g->state == ST_RESULT || g->peeked == i;
    u32 liquid = RGB(190, 150, 210);
    if (shown)
        liquid = g->glass[i] == 0 ? RGB(90, 170, 255)
               : g->glass[i] == 1 ? RGB(255, 190, 60) : RGB(120, 230, 80);
    if (g->state == ST_PICK && i == cursor) rect(x - 4, 26, 88, 108, RGB(255, 220, 120));
    rect(x, 30, 80, 100, RGB(50, 30, 55));
    rect(x + 18, 48, 44, 64, RGB(220, 230, 240));
    rect(x + 22, 62, 36, 46, liquid);
    if (shown) {
        const char *n = g->glass[i] == 0 ? "Eau" : g->glass[i] == 1 ? "Shot +1" : "Poison +4";
        text(x + 40, 112, 0.42f, RGB(255, 255, 255), n);
    }
    if (g->state == ST_RESULT && (i == g->mine || i == g->hers))
        text(x + 40, 31, 0.45f, RGB(255, 220, 120), i == g->mine ? "Toi" : "Velvet");
}

static void draw_bottom(const Game *g, int cursor) {
    static const char *names[CARDS] = {"X : Coup d'oeil", "Y : Eau -3", "R : Échange"};
    u32 white = RGB(255, 255, 255);
    if (g->state == ST_PICK || g->state == ST_RESULT) {
        text(160, 5, 0.5f, white, g->state == ST_PICK ? "Touche un verre (ou croix + A)"
                                                       : "A ou toucher : continuer");
        for (int i = 0; i < GLASSES; i++) glass(g, i, cursor);
        for (int i = 0; i < CARDS; i++) {
            float x = 6 + i * 105;
            rect(x, 165, 98, 50, g->card[i] ? RGB(150, 50, 100) : RGB(55, 45, 55));
            text(x + 49, 182, 0.42f, g->card[i] ? white : RGB(120, 110, 120), names[i]);
        }
    } else {
        text(160, 80, 0.7f, white, g->state == ST_TITLE ? "Fais boire Velvet jusqu'à 10"
                                  : g->state == ST_LEVEL_WON ? "Manche gagnée !"
                                  : g->state == ST_LOST ? "Perdu..." : "Victoire !");
        text(160, 130, 0.55f, RGB(255, 220, 120), "A ou toucher pour continuer");
    }
    text(160, 222, 0.4f, RGB(150, 130, 150), "START : quitter");
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    buf = C2D_TextBufNew(4096);
    srand((unsigned)time(NULL));

    Game g;
    game_reset(&g);
    int cursor = 1;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) break;

        int tx = -1, ty = -1;
        if (down & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            tx = tp.px;
            ty = tp.py;
        }

        if (g.state == ST_PICK) {
            if (down & KEY_LEFT) cursor = (cursor + GLASSES - 1) % GLASSES;
            if (down & KEY_RIGHT) cursor = (cursor + 1) % GLASSES;
            if (down & KEY_X) game_use_card(&g, CARD_PEEK);
            if (down & KEY_Y) game_use_card(&g, CARD_WATER);
            if (down & KEY_R) game_use_card(&g, CARD_SWAP);
            if (ty >= 165 && ty < 215)
                game_use_card(&g, (tx - 6) / 105);
            if (ty >= 30 && ty < 130) {
                for (int i = 0; i < GLASSES; i++)
                    if (tx >= 20 + i * 100 && tx < 100 + i * 100) {
                        cursor = i;
                        game_pick(&g, i);
                    }
            } else if (down & KEY_A) {
                game_pick(&g, cursor);
            }
        } else if (down & (KEY_A | KEY_TOUCH)) {
            game_next(&g);
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(buf);
        C2D_TargetClear(top, RGB(35, 12, 40));
        C2D_SceneBegin(top);
        draw_top(&g);
        C2D_TargetClear(bottom, RGB(25, 10, 30));
        C2D_SceneBegin(bottom);
        draw_bottom(&g, cursor);
        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
