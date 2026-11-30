/*
 * player.h
 * The Player structure and all player function declarations
 * (setup, deck building, hand, drawing and playing cards).
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "card.h"

#define LANES          4    /* board lanes per side            */
#define MAX_HAND       10   /* most cards the hand can hold    */
#define DECK_SIZE      12   /* cards in the main deck          */
#define MAX_REROLLS    3    /* rerolls allowed while building  */
#define SQUIRREL_COUNT 10   /* cards in the squirrel deck      */

typedef struct {
    Node *deck;               /* main deck (stack)     */
    Node *squirrels;          /* squirrel deck (stack) */
    MCard hand[MAX_HAND];
    int   handSize;
    MCard board[LANES];       /* empty lane = health 0 */
} Player;

/* Input helper used by every menu */
int  readInt(const char *prompt, int min, int max);

/* Setup */
MCard rollCard(void);
void  buildDeck(Player *p);
void  initPlayer(Player *p);
void freePlayer(Player *p);

/* Hand management */
void  addToHand(Player *p, MCard c);
MCard removeFromHand(Player *p, int index);
void  displayHand(const Player *p);

/* Turn actions */
void drawPhase(Player *p);
int  selectCard(const Player *p);
void playCard(Player *p);

#endif
