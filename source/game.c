#include <stdlib.h>
#include <string.h>
#include "game.h"

void game_reset(Game *g) {
    memset(g, 0, sizeof *g);
    g->state = ST_TITLE;
    g->peeked = -1;
}

void game_new_turn(Game *g) {
    static const int strength[GLASSES] = {0, 1, 4};   /* eau, shot, poison */
    for (int i = 0; i < GLASSES; i++) g->glass[i] = strength[i];
    for (int i = GLASSES - 1; i > 0; i--) {
        int j = rand() % (i + 1), t = g->glass[i];
        g->glass[i] = g->glass[j];
        g->glass[j] = t;
    }
    g->peeked = -1;
    g->swap = false;
    g->turn++;
    g->state = ST_PICK;
}

void game_start_level(Game *g, int level) {
    g->level = level;
    g->turn = 0;
    g->drunk[PLAYER] = g->drunk[DEMON] = 0;
    for (int i = 0; i < CARDS; i++) g->card[i] = true;
    game_new_turn(g);
}

bool game_use_card(Game *g, int c) {
    if (g->state != ST_PICK || c < 0 || c >= CARDS || !g->card[c]) return false;
    if (c == CARD_PEEK) g->peeked = rand() % GLASSES;
    if (c == CARD_WATER) {
        if (g->drunk[PLAYER] == 0) return false;
        g->drunk[PLAYER] = g->drunk[PLAYER] > 3 ? g->drunk[PLAYER] - 3 : 0;
    }
    if (c == CARD_SWAP) g->swap = true;
    g->card[c] = false;
    return true;
}

/* La demone prend un des deux verres restants. Plus le niveau monte,
   plus elle a de chances de "sentir" le moins fort. */
static int demon_choice(const Game *g, int taken) {
    int a = -1, b = -1;
    for (int i = 0; i < GLASSES; i++) {
        if (i == taken) continue;
        if (a < 0) a = i; else b = i;
    }
    int cheat = g->level * 25;   /* 0 %, 25 %, 50 % */
    if (rand() % 100 < cheat) return g->glass[a] < g->glass[b] ? a : b;
    return rand() % 2 ? a : b;
}

void game_pick(Game *g, int i) {
    if (g->state != ST_PICK || i < 0 || i >= GLASSES) return;
    g->mine = i;
    g->hers = demon_choice(g, i);
    g->got[PLAYER] = g->glass[g->swap ? g->hers : g->mine];
    g->got[DEMON] = g->glass[g->swap ? g->mine : g->hers];
    g->drunk[PLAYER] += g->got[PLAYER];
    g->drunk[DEMON] += g->got[DEMON];
    g->state = ST_RESULT;
}

void game_next(Game *g) {
    switch (g->state) {
    case ST_TITLE:
        game_start_level(g, 0);
        break;
    case ST_RESULT:
        /* egalite au dela de la limite : la maison gagne */
        if (g->drunk[PLAYER] >= LIMIT) g->state = ST_LOST;
        else if (g->drunk[DEMON] >= LIMIT)
            g->state = g->level + 1 < LEVELS ? ST_LEVEL_WON : ST_VICTORY;
        else game_new_turn(g);
        break;
    case ST_LEVEL_WON:
        game_start_level(g, g->level + 1);
        break;
    case ST_LOST:
    case ST_VICTORY:
        game_reset(g);
        break;
    }
}
