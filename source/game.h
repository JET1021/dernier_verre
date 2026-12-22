#ifndef GAME_H
#define GAME_H
#include <stdbool.h>

#define GLASSES 3
#define LIMIT 10          /* jauge d'ivresse maximale */
#define LEVELS 3

enum { PLAYER, DEMON };
enum { CARD_PEEK, CARD_WATER, CARD_SWAP, CARDS };
enum { ST_TITLE, ST_PICK, ST_RESULT, ST_LEVEL_WON, ST_LOST, ST_VICTORY };

typedef struct {
    int state, level, turn;
    int drunk[2];
    int glass[GLASSES];       /* force de chaque shot */
    bool card[CARDS];         /* carte encore disponible */
    int peeked;               /* verre revele, -1 sinon */
    bool swap;                /* echange arme */
    int mine, hers;           /* derniers verres bus */
    int got[2];               /* degres recus ce tour */
} Game;

void game_reset(Game *g);
void game_start_level(Game *g, int level);
void game_new_turn(Game *g);
bool game_use_card(Game *g, int card);
void game_pick(Game *g, int i);
void game_next(Game *g);
#endif
