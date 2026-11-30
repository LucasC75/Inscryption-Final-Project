/*
 * card.c
 * Everything about a single card:
 *   - creating cards (loading them from card_definitions.txt, picking random ones)
 *   - checking that a card is valid
 *   - printing cards
 *   - sigil (type-bonus) calculations used during battle
 */
#include "card.h"

/* Every card read from card_definitions.txt, and how many there are.
   Other files use copies of these cards; this list is never changed. */
MCard cardList[MAX_CARDS];
int   cardCount = 0;

/* Sigil names, in the same order as the SIG_ numbers in card.h */
static const char *SIGIL_NAMES[SIG_COUNT] = {
    "None", "Fledgling", "Touch of Death", "Rabbit Hole", "Bees Within",
    "Unkillable", "Airborne", "Many Lives", "Worthy Sacrifice",
    "Mighty Leap", "Waterborne", "Mystery"
};

/*============================ CARD CREATION ============================*/

/* Reads "Name, Health, Attack, Sigil, Cost" lines. Lines starting with # are
   comments. Returns the number of cards loaded, or -1 if the file is missing. */
int loadCards(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char line[128];

    if (fp == NULL)
        return -1;

    cardCount = 0;
    while (cardCount < MAX_CARDS && fgets(line, sizeof line, fp)) {
        MCard c;
        int len;

        /* Skip comment lines */
        if (line[0] == '#')
            continue;

        /* Name is everything up to the first comma (it can contain spaces),
           then four numbers. Lines that don't match (blank lines) are skipped. */
        if (sscanf(line, " %31[^,],%d,%d,%d,%d",
                   c.name, &c.health, &c.attack, &c.sigil, &c.cost) != 5)
            continue;

        /* Remove the spaces used to line up the columns in the file */
        len = (int)strlen(c.name);
        while (len > 0 && c.name[len - 1] == ' ')
            c.name[--len] = '\0';

        /* Only keep cards with sensible stats */
        if (isValidCard(c))
            cardList[cardCount++] = c;
        else
            printf("Skipping invalid card: %s\n", c.name);
    }

    fclose(fp);
    return cardCount;
}

/* Returns a fresh copy of the named card (an empty card if not found).
   Used to create Squirrels, Bees and Unkillable cards returning to the hand. */
MCard findCard(const char *name)
{
    MCard none = {"", 0, 0, 0, 0};
    for (int i = 0; i < cardCount; i++)
        if (strcmp(cardList[i].name, name) == 0)
            return cardList[i];
    return none;
}

/* Random card (never a Squirrel) costing minCost..maxCost blood.
   Keeps picking until one fits, so at least one such card must exist. */
MCard randomCard(int minCost, int maxCost)
{
    MCard c;
    do {
        c = cardList[rand() % cardCount];
    } while (c.cost < minCost || c.cost > maxCost ||
             strcmp(c.name, "Squirrel") == 0);
    return c;
}

/*============================== VALIDATION =============================*/

/* A card is valid if it has a name, is alive, has no negative stats,
   uses a known sigil and costs 0 to 4 blood. */
int isValidCard(MCard c)
{
    return c.name[0] != '\0' && c.health > 0 && c.attack >= 0 &&
           c.sigil >= 0 && c.sigil < SIG_COUNT && c.cost >= 0 && c.cost <= 4;
}

/* Board lanes hold an MCard; a lane is empty when its card has no health. */
int isEmptySlot(MCard c)
{
    return c.health <= 0;
}

/*=============================== DISPLAY ===============================*/

/* Turns a sigil number into its name ("?" if the number is out of range). */
const char *sigilName(int sigil)
{
    if (sigil < 0 || sigil >= SIG_COUNT)
        return "?";
    return SIGIL_NAMES[sigil];
}

/* Prints one card on a single line. */
void printCard(MCard c)
{
    printf("%-14s ATK %d  HP %d  Blood %d  Sigil: %s\n",
           c.name, c.attack, c.health, c.cost, sigilName(c.sigil));
}

/* Prints every card in the game (main menu option 3). */
void printCardList(void)
{
    printf("------------------- CARD LIST -------------------\n");
    for (int i = 0; i < cardCount; i++)
        printCard(cardList[i]);
    printf("-------------------------------------------------\n");
}

/*==================== SIGIL (TYPE-BONUS) CALCULATIONS ==================*/

/* Worthy Sacrifice: blood a card gives when sacrificed (3 instead of 1). */
int bloodValue(MCard c)
{
    return c.sigil == SIG_WORTHY_SACRIFICE ? 3 : 1;
}

/* Fledgling: +1 attack, +1 health, loses the sigil. Returns 1 if it grew.
   Called at the start of each turn for every card on the board. */
int growCard(MCard *c)
{
    if (isEmptySlot(*c) || c->sigil != SIG_FLEDGLING)
        return 0;
    c->attack++;
    c->health++;
    c->sigil = SIG_NONE;
    return 1;
}

/* Does this attack skip the defender and hit the scale?
   Yes if the lane is empty, the defender is Waterborne (submerged),
   or the attacker is Airborne and the defender can't block it (Mighty Leap). */
int attacksDirectly(MCard attacker, MCard defender)
{
    if (isEmptySlot(defender) || defender.sigil == SIG_WATERBORNE)
        return 1;
    return attacker.sigil == SIG_AIRBORNE && defender.sigil != SIG_MIGHTY_LEAP;
}

/* Mystery: every card on that side of the board gets +1 health.
   Called right after a Mystery card is played (so it boosts itself too). */
void mysteryBonus(MCard row[], int lanes)
{
    for (int i = 0; i < lanes; i++)
        if (!isEmptySlot(row[i]))
            row[i].health++;
}

/* Applies damage to the defender. Touch of Death kills in one hit.
   Returns 1 if the defender died. */
int damageCard(MCard attacker, MCard *defender)
{
    if (attacker.sigil == SIG_TOUCH_OF_DEATH)
        defender->health = 0;
    else
        defender->health -= attacker.attack;
    return defender->health <= 0;
}
