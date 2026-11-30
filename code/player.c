/*
 * player.c
 * Everything the human player does:
 *   - reading menu input
 *   - building the deck (rarity rolls + rerolls) and setting up the player
 *   - managing the hand
 *   - drawing cards from the main deck or squirrel deck
 *   - choosing a card, sacrificing for blood and placing it on the board
 */
#include "player.h"
#include "battle.h"   /* push / pop for the deck stacks */

/* Reads a whole number between min and max. Keeps asking on bad input.
   Quits cleanly on end of input so the program can't loop forever. */
int readInt(const char *prompt, int min, int max)
{
    int value, c, ok;

    while (1) {
        printf("%s", prompt);
        ok = scanf("%d", &value);

        /* Throw away the rest of the line (including any letters typed) */
        while ((c = getchar()) != '\n' && c != EOF)
            ;

        /* No more input at all: exit the program */
        if (ok == EOF || (ok != 1 && c == EOF)) {
            printf("\nGoodbye!\n");
            exit(0);
        }
        if (ok == 1 && value >= min && value <= max)
            return value;
        printf("Please enter a number from %d to %d.\n", min, max);
    }
}

/*========================== PLAYER INITIALIZATION ======================*/

/* Rolls one card by rarity (rarity = blood cost):
   50% common (0), 30% uncommon (1), 15% rare (2), 5% epic (3-4). */
MCard rollCard(void)
{
    int rare = rand() % 100;   /* 0..99 */

    if (rare < 50) return randomCard(0, 0);
    if (rare < 80) return randomCard(1, 1);
    if (rare < 95) return randomCard(2, 2);
    return randomCard(3, 4);
}

/* Rarity label for a card, based on its blood cost (0-4). */
static const char *rarityName(MCard c)
{
    const char *names[] = {"Common", "Uncommon", "Rare", "Epic", "Epic"};
    return names[c.cost];
}

/* Prints the deck being built, numbered 1-12, with each card's rarity. */
static void showDeck(const MCard deck[])
{
    printf("\n--- YOUR DECK ---\n");
    for (int i = 0; i < DECK_SIZE; i++) {
        printf("%2d. %-9s ", i + 1, rarityName(deck[i]));
        printCard(deck[i]);
    }
}

/* Rolls a random deck, lets the player reroll up to MAX_REROLLS cards,
   then pushes the deck onto the player's deck stack. */
void buildDeck(Player *p)
{
    MCard deck[DECK_SIZE];
    int rerolls = MAX_REROLLS;

    /* Roll every slot once */
    for (int i = 0; i < DECK_SIZE; i++)
        deck[i] = rollCard();

    /* Reroll loop: ends when rerolls run out or the player enters 0 */
    while (rerolls > 0) {
        int slot;

        showDeck(deck);
        printf("Rerolls left: %d\n", rerolls);
        slot = readInt("Reroll which card? (1-12, 0 to keep this deck): ", 0, DECK_SIZE);
        if (slot == 0)
            break;

        printf("%s is rerolled into... ", deck[slot - 1].name);
        deck[slot - 1] = rollCard();
        printf("%s (%s)!\n", deck[slot - 1].name, rarityName(deck[slot - 1]));
        rerolls--;
    }
    showDeck(deck);

    /* Move the finished deck onto the stack (draws come off the top) */
    for (int i = 0; i < DECK_SIZE; i++)
        push(&p->deck, deck[i]);
}

/* Sets up a new player: empty board, built deck, squirrel deck
   and a starting hand. */
void initPlayer(Player *p)
{
    MCard squirrel = findCard("Squirrel");

    p->deck = NULL;
    p->squirrels = NULL;
    p->handSize = 0;
    for (int i = 0; i < LANES; i++)
        p->board[i] = (MCard){"", 0, 0, 0, 0};   /* empty lane */

    buildDeck(p);
    for (int i = 0; i < SQUIRREL_COUNT; i++)
        push(&p->squirrels, squirrel);

    /* Starting hand: 3 deck cards + 1 squirrel */
    for (int i = 0; i < 3; i++)
        addToHand(p, pop(&p->deck));
    addToHand(p, pop(&p->squirrels));
}

/* Frees the memory used by both deck stacks after a battle. */
void freePlayer(Player *p)
{
    freeStack(&p->deck);
    freeStack(&p->squirrels);
    p->handSize = 0;
}

/*============================ HAND MANAGEMENT ==========================*/

/* Adds a card to the hand. If the hand is full the card is lost. */
void addToHand(Player *p, MCard c)
{
    if (p->handSize >= MAX_HAND) {
        printf("Your hand is full, %s is discarded.\n", c.name);
        return;
    }
    p->hand[p->handSize++] = c;
}

/* Takes the card at 'index' out of the hand, shifting the rest left. */
MCard removeFromHand(Player *p, int index)
{
    MCard c = p->hand[index];
    for (int i = index; i < p->handSize - 1; i++)
        p->hand[i] = p->hand[i + 1];
    p->handSize--;
    return c;
}

/* Prints the hand, numbered from 1. */
void displayHand(const Player *p)
{
    printf("--- YOUR HAND ---\n");
    if (p->handSize == 0)
        printf("(empty)\n");
    for (int i = 0; i < p->handSize; i++) {
        printf("%2d. ", i + 1);
        printCard(p->hand[i]);
    }
}

/*============================ DECK MANAGEMENT ==========================*/

/* Start-of-turn draw. The player picks a deck; if one deck is empty
   the other is used automatically. */
void drawPhase(Player *p)
{
    int deckEmpty = isEmptyStack(p->deck);
    int squirrelEmpty = isEmptyStack(p->squirrels);
    int choice;
    MCard c;

    if (deckEmpty && squirrelEmpty) {
        printf("Both decks are empty, nothing to draw.\n");
        return;
    }
    if (deckEmpty)
        choice = 2;
    else if (squirrelEmpty)
        choice = 1;
    else
        choice = readInt("Draw from: 1.Main deck  2.Squirrel deck\n> ", 1, 2);

    c = (choice == 1) ? pop(&p->deck) : pop(&p->squirrels);
    printf("You drew: ");
    printCard(c);
    addToHand(p, c);
}

/*============================ CARD SELECTION ===========================*/

/* Shows the hand and asks for a card. Returns its index, or -1 to cancel. */
int selectCard(const Player *p)
{
    displayHand(p);
    if (p->handSize == 0)
        return -1;
    return readInt("Choose a card (0 to cancel): ", 0, p->handSize) - 1;
}

/* Returns 1 if at least one of the player's lanes is empty. */
static int hasEmptyLane(const Player *p)
{
    for (int i = 0; i < LANES; i++)
        if (isEmptySlot(p->board[i]))
            return 1;
    return 0;
}

/* Choose a card, pay its blood cost by sacrificing, then place it. */
void playCard(Player *p)
{
    int idx = selectCard(p);
    int marked[LANES] = {0};   /* lanes chosen as sacrifices */
    int blood = 0, got = 0, lane;
    MCard c;

    if (idx < 0)
        return;
    c = p->hand[idx];

    /* Check the board has enough blood before asking for sacrifices */
    for (int i = 0; i < LANES; i++)
        if (!isEmptySlot(p->board[i]))
            blood += bloodValue(p->board[i]);

    if (blood < c.cost) {
        printf("Not enough blood: %s needs %d, your board has %d.\n",
               c.name, c.cost, blood);
        return;
    }
    if (c.cost == 0 && !hasEmptyLane(p)) {
        printf("Your board is full.\n");
        return;
    }

    /* Pick sacrifices (nothing is removed until the cost is paid,
       so cancelling with 0 leaves the board unchanged) */
    while (got < c.cost) {
        printf("Blood %d/%d. ", got, c.cost);
        lane = readInt("Sacrifice the card in lane (1-4, 0 to cancel): ", 0, LANES) - 1;
        if (lane < 0)
            return;
        if (isEmptySlot(p->board[lane]) || marked[lane]) {
            printf("You can't sacrifice that lane.\n");
            continue;
        }
        marked[lane] = 1;
        got += bloodValue(p->board[lane]);
    }

    /* Remove the sacrificed cards (Many Lives cards stay on the board) */
    for (int i = 0; i < LANES; i++) {
        if (!marked[i])
            continue;
        if (p->board[i].sigil == SIG_MANY_LIVES) {
            printf("%s is sacrificed but survives (Many Lives).\n", p->board[i].name);
        } else {
            printf("%s is sacrificed.\n", p->board[i].name);
            p->board[i] = (MCard){"", 0, 0, 0, 0};
        }
    }

    if (!hasEmptyLane(p)) {
        printf("No empty lane to place %s.\n", c.name);
        return;
    }

    /* Ask for an empty lane to place the card in */
    do {
        lane = readInt("Place it in lane (1-4): ", 1, LANES) - 1;
        if (!isEmptySlot(p->board[lane]))
            printf("That lane is taken.\n");
    } while (!isEmptySlot(p->board[lane]));

    p->board[lane] = removeFromHand(p, idx);
    printf("You played %s in lane %d.\n", c.name, lane + 1);

    /* Sigils that trigger when the card is played */
    if (c.sigil == SIG_MYSTERY) {
        printf("Mystery: all your cards gain +1 health.\n");
        mysteryBonus(p->board, LANES);
    }
    if (c.sigil == SIG_RABBIT_HOLE) {
        printf("Rabbit Hole: a Squirrel is added to your hand.\n");
        addToHand(p, findCard("Squirrel"));
    }
}
