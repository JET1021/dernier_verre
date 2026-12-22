#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"

#define RGB(r, g, b) C2D_Color32(r, g, b, 255)

static C2D_TextBuf buf;
static C2D_SpriteSheet sheet_normal, sheet_drunk;

static void text(float x, float y, float s, u32 color, const char *str) {
    C2D_Text t;
    C2D_TextParse(&t, buf, str);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, x, y, 0.9f, s, s, color);
}

static void rectz(float x, float y, float z, float w, float h, u32 c) {
    C2D_DrawRectSolid(x, y, z, w, h, c);
}

static void rect(float x, float y, float w, float h, u32 c) {
    rectz(x, y, 0.6f, w, h, c);
}

static void gauge(float x, const char *name, int value, u32 color) {
    char s[32];
    int v = value > LIMIT ? LIMIT : value;
    snprintf(s, sizeof s, "%s %d/%d", name, v, LIMIT);
    rectz(x - 3, 5, 0.65f, 116, 34, RGB(25, 16, 14));
    text(x + 55, 7, 0.45f, RGB(230, 210, 170), s);
    rectz(x, 25, 0.7f, 110, 9, RGB(70, 50, 40));
    rectz(x, 25, 0.75f, 110.0f * v / LIMIT, 9, color);
}

static void stone_wall(void) {
    for (int row = 0; row < 8; row++)
        for (int col = -1; col < 8; col++) {
            int shade = (row * 7 + col * 13 + 40) % 14;
            rectz(col * 56 + (row % 2) * 28 + 1, row * 22 + 1, 0.05f, 54, 20,
                  RGB(44 + shade, 36 + shade, 46 + shade));
        }
}

static void candle(float x, float y, int seed) {
    float f = (float)((osGetTime() / 110 + seed * 3) % 4);
    C2D_DrawCircleSolid(x, y - 8, 0.2f, 22 + f, C2D_Color32(255, 150, 50, 30));
    C2D_DrawCircleSolid(x, y - 8, 0.21f, 12 + f, C2D_Color32(255, 180, 80, 50));
    rectz(x - 4, y, 0.3f, 8, 30, RGB(220, 205, 170));
    rectz(x - 11, y + 30, 0.3f, 22, 4, RGB(120, 95, 50));
    C2D_DrawEllipseSolid(x - 4, y - 14 - f, 0.35f, 8, 13 + f, RGB(255, 160, 40));
    C2D_DrawEllipseSolid(x - 2, y - 8, 0.36f, 4, 7, RGB(255, 240, 170));
}

static void shelf(float x) {
    static const u32 cols[4] = {0xFF3A5A28, 0xFF28306E, 0xFF5A2E3C, 0xFF286078};
    for (int i = 0; i < 4; i++) {
        float bx = x + i * 24, h = 26 + (i * 11) % 14;
        rectz(bx, 106 - h, 0.3f, 16, h, cols[i]);
        rectz(bx + 5, 96 - h, 0.3f, 6, 10, cols[i]);
        rectz(bx + 3, 108 - h, 0.32f, 2, h - 6, C2D_Color32(255, 255, 255, 70));
    }
    rectz(x - 8, 106, 0.35f, 108, 7, RGB(78, 48, 30));
}

/* Personnage par defaut : silhouette encapuchonnee aux yeux de braise */
static void hooded(int drunk) {
    float x = 200 + (drunk >= 6 ? ((osGetTime() / 400) % 2 ? 4.0f : -4.0f) : 0.0f);
    u32 cloak = RGB(36, 22, 34), inner = RGB(10, 6, 12);
    u32 eye = drunk >= 6 ? RGB(255, 90, 90) : RGB(255, 190, 60);
    C2D_DrawTriangle(x, 62, cloak, x - 80, 180, cloak, x + 80, 180, cloak, 0.4f);
    C2D_DrawCircleSolid(x, 98, 0.42f, 40, cloak);
    C2D_DrawEllipseSolid(x - 27, 73, 0.44f, 54, 62, inner);
    C2D_DrawEllipseSolid(x - 18, 96, 0.46f, 12, drunk >= 6 ? 3 : 7, eye);
    C2D_DrawEllipseSolid(x + 6, 96, 0.46f, 12, drunk >= 6 ? 3 : 7, eye);
}

static void character(int drunk) {
    C2D_SpriteSheet sheet = (drunk >= 6 && sheet_drunk) ? sheet_drunk : sheet_normal;
    if (!sheet) {
        hooded(drunk);
        return;
    }
    C2D_Image img = C2D_SpriteSheetGetImage(sheet, 0);
    float w = img.subtex->width, h = img.subtex->height;
    float k = 172.0f / h;
    if (w * k > 220.0f) k = 220.0f / w;
    C2D_DrawImageAt(img, 200 - w * k / 2, 172 - h * k, 0.45f, NULL, k, k);
}

static void tavern(int drunk) {
    stone_wall();
    shelf(18);
    shelf(292);
    candle(130, 125, 0);
    candle(270, 125, 1);
    character(drunk);
    rectz(0, 172, 0.55f, 400, 68, RGB(70, 40, 24));
    rectz(0, 172, 0.57f, 400, 6, RGB(130, 86, 48));
    for (int i = 0; i < 6; i++)
        rectz((i * 73) % 340, 184 + i * 9, 0.57f, 60, 1, RGB(96, 60, 36));
    rectz(30, 190, 0.6f, 340, 30, C2D_Color32(20, 12, 10, 215));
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
    tavern(g->state == ST_VICTORY ? LIMIT : g->drunk[DEMON]);
    if (g->state == ST_TITLE) {
        rectz(95, 6, 0.65f, 210, 34, RGB(25, 16, 14));
        text(200, 8, 0.85f, RGB(220, 170, 90), "DERNIER VERRE");
    } else {
        gauge(8, "Toi", g->drunk[PLAYER], RGB(90, 160, 190));
        gauge(282, "Velvet", g->drunk[DEMON], RGB(180, 45, 60));
        snprintf(s, sizeof s, "Manche %d/%d", g->level + 1, LEVELS);
        text(200, 8, 0.5f, RGB(220, 170, 90), s);
    }
    text(200, 197, 0.52f, RGB(240, 228, 200), top_line(g));
}

static void glass(const Game *g, int i, int cursor, u64 since) {
    float x = 20 + i * 100;
    bool shown = g->state == ST_RESULT || g->peeked == i;
    bool drunk_up = g->state == ST_RESULT && (i == g->mine || i == g->hers);
    u32 liquid = RGB(120, 30, 50);
    if (shown)
        liquid = g->glass[i] == 0 ? RGB(90, 140, 190)
               : g->glass[i] == 1 ? RGB(210, 140, 40) : RGB(90, 170, 60);
    float level = 40.0f;
    if (drunk_up) {                               /* le verre se vide */
        u64 t = osGetTime() - since;
        level = t >= 900 ? 4.0f : 40.0f - 36.0f * t / 900.0f;
    }
    if (g->state == ST_PICK && i == cursor) rectz(x - 3, 27, 0.15f, 86, 106, RGB(220, 170, 90));
    rectz(x, 30, 0.2f, 80, 100, RGB(46, 30, 24));
    rectz(x + 19, 48, 0.3f, 42, 52, C2D_Color32(210, 225, 235, 120));
    rectz(x + 22, 97 - level, 0.4f, 36, level, liquid);
    rectz(x + 37, 100, 0.45f, 6, 10, RGB(170, 185, 200));
    rectz(x + 26, 109, 0.45f, 28, 4, RGB(170, 185, 200));
    rectz(x + 24, 52, 0.5f, 3, 38, C2D_Color32(255, 255, 255, 130));
    if (level > 8)
        C2D_DrawCircleSolid(x + 30 + i * 8, 95 - (float)((osGetTime() / 60 + i * 13) % (int)level),
                            0.55f, 2, C2D_Color32(255, 255, 255, 110));
    if (shown) {
        const char *n = g->glass[i] == 0 ? "Eau" : g->glass[i] == 1 ? "Shot +1" : "Poison +4";
        text(x + 40, 115, 0.42f, RGB(240, 228, 200), n);
    }
    if (drunk_up)
        text(x + 40, 31, 0.45f, RGB(220, 170, 90), i == g->mine ? "Toi" : "Velvet");
}

static void draw_bottom(const Game *g, int cursor, u64 since) {
    static const char *names[CARDS] = {"X : Oeil", "Y : Eau -3", "R : Échange"};
    u32 ink = RGB(240, 228, 200), gold = RGB(220, 170, 90);
    for (int i = 0; i < 8; i++)
        rectz(i * 40, 0, 0.05f, 39, 240, RGB(30 + (i % 3) * 3, 19, 15));
    if (g->state == ST_PICK || g->state == ST_RESULT) {
        text(160, 5, 0.5f, ink, g->state == ST_PICK ? "Touche un verre (ou croix + A)"
                                                     : "A ou toucher : continuer");
        for (int i = 0; i < GLASSES; i++) glass(g, i, cursor, since);
        for (int i = 0; i < CARDS; i++) {
            float x = 6 + i * 105;
            bool on = g->card[i];
            rectz(x, 162, 0.2f, 98, 55, on ? gold : RGB(80, 66, 52));
            rectz(x + 3, 165, 0.3f, 92, 49, on ? RGB(222, 204, 160) : RGB(70, 60, 50));
            text(x + 49, 181, 0.45f, on ? RGB(70, 20, 25) : RGB(130, 115, 100), names[i]);
        }
    } else {
        text(160, 80, 0.65f, ink, g->state == ST_TITLE ? "Fais boire Velvet jusqu'à 10"
                                : g->state == ST_LEVEL_WON ? "Manche gagnée !"
                                : g->state == ST_LOST ? "Perdu..." : "Victoire !");
        text(160, 130, 0.55f, gold, "A ou toucher pour continuer");
    }
    text(160, 222, 0.4f, RGB(150, 125, 100), "START : quitter");
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    romfsInit();
    sheet_normal = C2D_SpriteSheetLoad("romfs:/perso.t3x");
    sheet_drunk = C2D_SpriteSheetLoad("romfs:/perso_ivre.t3x");
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    buf = C2D_TextBufNew(4096);
    srand((unsigned)time(NULL));

    Game g;
    game_reset(&g);
    int cursor = 1;
    u64 since = 0;
    int last_state = ST_TITLE;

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

        if (g.state == ST_RESULT && last_state != ST_RESULT) since = osGetTime();
        last_state = g.state;

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(buf);
        C2D_TargetClear(top, RGB(35, 12, 40));
        C2D_SceneBegin(top);
        draw_top(&g);
        C2D_TargetClear(bottom, RGB(25, 10, 30));
        C2D_SceneBegin(bottom);
        draw_bottom(&g, cursor, since);
        C3D_FrameEnd(0);
    }

    if (sheet_normal) C2D_SpriteSheetFree(sheet_normal);
    if (sheet_drunk) C2D_SpriteSheetFree(sheet_drunk);
    romfsExit();
    C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
