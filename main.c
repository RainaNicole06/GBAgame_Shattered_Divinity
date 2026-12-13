#include "gba.h"
#include "mode0.h"
#include "sprites.h"
#include "print.h"
#include "forest.h"
#include "forestPal.h"
#include "tileset1.h"
#include "tempChar.h"
#include "font.h"
#include "collisionForest.h"
#include "Ruins.h"
#include "CollisionRuins.h"
#include "ruins_tileset.h"
#include "winState.h"
#include "lose.h"
#include "enemies.h"
#include <math.h>
#include <stdlib.h>
#include "underworld_tileset.h"
#include "underworld.h"
#include "CollisionUnderworld.h"
#include "underSprite.h"
#include "olympus.h"
#include "olympusTileset.h"
#include "olympusCollision.h"
#include "OlympusSprite.h"
#include "stack.h"
#include "digitalSound.h"
#include "play.h"
#include "hurt.h"
#include "temp.h"
#include "instructions.h"
#include "ascii.h"
#include "punch.h"
#include "forestMusic.h"
#include "ruinsMusic.h"
#include "underMusic.h"
#include "olympusMusic.h"
#include "LS.h"
#include "aCry.h"
#include "title.h"
#include "pauseState.h"
#include "blankPage.h"
enum
{
    INSTRUCTION,
    START,
    PAUSE,
    LOSE,
    WIN,
    LEVELONE,
    L12,
    CUTSCENE,
    LEVELTWO,
    TITLE
} state;
enum
{
    JUMP,
    WALK,
    ATTACK,
    IDLE
} anim;

void setupInterrupts();
void interruptHandler();
void goToOff();
void off();
void goToOn();
void on();
void cutscene();

enum
{
    OFF,
    ON
};
int soundState;

void instruction();
void initialize();
void start();
void initializeL1();
void initializeL12();
void initializeL2();
void initializeL3();
void resetGame();

void updateGameL1();

void drawGame();
void win();
void lose();
void pause();
void mainDamage();
void mainMovement();
void drawText(u16 *map, int tileID[], int len, int x, int y);
void drawString(int x, int y, const char *s);
void clearText();
void title1();


void changeColor(int palRow);
void colorCool(int palRow);
void Colorback();

void fadeToBack(const unsigned char *colMap, int palSize, int palOffset);

u16 buttons;
u16 oldButtons;
OBJ_ATTR shadowOAM[128];
int hOff;
int vOff;
int hOff1;
int hOff2;
int mainRow;
int yLock;
int oldAnim;
int lives;
int playerWorldX;
int playerWorldY;
int cameraX;
int cameraY;
int isRuins;
int isForest;
int isUnder;
int isOlympus;
int isL1 = 0;
int isL2 = 0;
int curframe = 0;
int isSurprise = 0;
int gift1 = 0;
int giftx;
int gifty;
int giftFrame = 0;
int radius = 20;
int angle = 0;
int dameagetime = 0;
int keys = 0;
int seed;
int off1;
int dogFound = 0;
int coolDown =0;
int cooldown = 0;
int CS1;
int isOpen = 0;

int hadesTalked = 0;
int off2 = 0;

int textScreenblock = 22;

#define COIN_TX 21
#define COIN_TY 14
#define COIN_PAL 0

// Number of update frames remaining in the enemy-freeze effect.
int enemyFreezeFrames = 0;
int entityActive = 4;

typedef struct
{
    int x;
    int y;
    int anim;
    int width;
    int direction;
    int height;
    int oam;
    int frame;
    int frameDelay;
    int yVel;
    int xVel;
    int pal;
} sprite;

typedef struct
{
    int x;
    int y;
    int width;
    int direction;
    int height;
    int oam;
    int frame;
    int frameDelay;
    int walk;
    int active;
    int attack;
    int colTime;
    int health;
    int projTime;

} enemy;

typedef struct projectile
{
    int oam;
    int width;
    int direction;
    int height;
    int speed;
    int active;
    int timer;
    int x;
    int y;
} projectile;

void launch(projectile *p, enemy *e);
int isSentinel(enemy *e);
void contact(enemy *e, int touching, int attacking, int attackHit);
void chaseEnemy(enemy *e, int pX, int pY, int pW, int pH, int range,
                int attacking, int attackHit);
void facePlayer(enemy *e, int pX, int pY, int pW, int pH);
int underTileX(enemy *e);
int underFlip(enemy *e);

typedef struct
{
    int x;
    int y;
    int oam;
    int width;
    int direction;
    int height;
    int active;
    int frame;
    int frameDelay;
    int timer;

} object;

void updateProj(projectile *p, int pX, int pY, int pW, int pH);
// gen acorn-drop functions (eyes -> leaves -> acorn)
void initAcorn(object *e, object *l, object *a, int oamBase);
void acornFall(object *e, object *l, object *a);

void drawAcorn(object *e, object *l, object *a);
// gen lightning strick function
void initLight(object *e, object *l, int oamBase);
void lightStrike(object *e, object *l);
void drawLight(object *e, object *l);

object dog; // oam 21
// trees and bushes are 25-35
object tree[5];
object bush[5];
int treeCord[] = {23, 34, 37, 18, 29, 8, 36, 30, 17, 13};
int treeOams[] = {25, 26, 27, 28, 29, 30};
int bushOams[] = {31, 32, 33, 34, 35};
int bushCord[] = {27, 32, 23, 23, 52, 35, 21, 40, 45, 14};
// ruins enemies are 15-20
enemy dryad[3];
// dryad tile X on row 23, indexed: 0 = down, 1 = left/right, 2 = up
int dryadStand[] = {4, 6, 8};
int dryadAtk[] = {10, 12, 14};
// oam 49-51
projectile proj1[3];
enemy satyr[3];
int dryadCord[] = {16, 39, 40, 30, 42, 58};
int dryadOam[] = {15, 16, 17};
int satyrCord[] = {22, 46, 29, 24, 12, 26};
int satyrOam[] = {18, 19, 20};
// satyr tile X on row 28: 3 walk frames, 5 attack frames
int satryrWalk[] = {0, 4, 8};
int satyrDash[] = {12, 16, 20, 24, 28};

// olympus keys (22-24)
object key[3];
int keyCord[] = {9, 30, 54, 30, 45, 56};
// Athena Offerings (52-54)
object offer1[3];
int o1Cord[] = {34, 51, 6, 23, 53, 54};
// hades offerings(55-59);
object offer2[5];
int o2Cord[] = {14, 52, 10, 18, 55, 19, 53, 53, 24, 20};
// underworld enemies
// oam(35-36)
int cerbCord[] = {13, 15, 50, 34};
// oam(37-38)
int wraithCord[] = {17, 22, 26, 23};
// oam(39-40)
int necroCord[] = {19, 30, 44, 58};
// oam(41-42)
int knightCord[] = {6, 6, 6, 7};

// acorn set 1: eyes (oam 43), leaves (oam 44), acorn (oam 45)
object eyes;
object leaves;
object acorn;
// acorn set 2: oam 46-48
object eyes1;
object leaves1;
object acorn1;

enemy cerberus[2];
enemy wraith[2];
enemy necro[2];
enemy knight[2];

// lightning strikes
// oam60-69
object spark[5];  // medium sq
object strike[5]; // large tall
// sentenial
// large tall oam (70-73) pal 7
enemy sent[4];
int sentCord[] = {15, 29, 48, 29, 16, 49, 25,13};
// oam 76 door closed mediup sq

// oam 74-75 door open two medium sq ovelapping

projectile proj2[2];

int underDown[] = {0, 4};  // front view
int underSide[] = {8, 12}; // side view
int underUp[] = {16, 20};  // back view
int wraithTileX[] = {4, 4, 8, 0};

// how close the player has to be (center to center, in pixels) before an enemy starts chasing
int satyrChaseRange = 64;
int aggroRange = 80; // underworld enemies

enemy entity[11];
int wolfWalk[] = {0, 4, 8};
int wolfAttack[] = {13, 13, 17, 0, 4, 8};
int posWalk[] = {12, 14, 16};
sprite mChar;
int lavaTile[] = {110, 111, 112, 113, 120, 121, 125, 186, 190, 197, 200, 203, 223, 227};

Stack palStack;
int isFlashed;
int flashStart;
int flashTimer;

enum
{
    RIGHT,
    LEFT,
    UP,
    DOWN
} direction;
int walk[] = {0, 2, 4, 6};
int jump[] = {0, 2, 4, 6, 8};
int attack[] = {0, 2, 4, 6, 9, 12, 15};
int attack2[] = {0, 2, 4, 6, 9, 11, 13};
int giftAnim[] = {24, 25, 26, 27, 28, 29, 30};
int main()
{
    state = TITLE;
    initialize();
    buttons = REG_BUTTONS;
    oldButtons = buttons;
    while (1)
    {
        switch (state)
        {
        case (TITLE):
        title1();
        break;
        case (INSTRUCTION):
            instruction();
            break;
        case (START):
            start();
            if (isL1)
            {
                state = LEVELONE;
            }

            break;
        case (LEVELONE):

            updateGameL1();

            drawGame();
            waitForVBlank();

            if (isL2)
            {
                state = LEVELTWO;
            }
            break;

        case (LOSE):
            lose();
            break;
        case (WIN):
            win();
            break;
        case (PAUSE):
            pause();
            break;
        }
    }
}
int mapHeight;
// collision map fucnction:
// edit so its universal
// collision paf fuction accepts more then one map
inline unsigned char colorAt(const unsigned char *colMap, int x, int y,
                             int mapWidth, int mapHeight)
{
    if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight)
    {
        mgba_printf("%d, %d", x, y);
        return 0; // block outside map
    }

    int pixel = OFFSET(x + 4, y + 24, mapWidth);

    return colMap[pixel];
}
void initializeL1()
{
    playSoundB(forestMusic_data, forestMusic_length, 1);
    u16 *sb = (u16 *)&SCREENBLOCK[20];
    // clear sb for new game
    for (int i = 0; i < 12 * 1024; i++)
    {
        sb[i] = 0; // screenblocks 20-31
    }
    REG_BG0HOFF = 0;
    REG_BG0VOFF = 0;
    if (isRuins)
    {
        mapHeight = 512;
    }
    else
    {
        mapHeight = 256;
    }
    yLock = 0;
    isForest = 1;
    hideSprites();
    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | BG_ENABLE(1) | BG_ENABLE(2) | BG_ENABLE(3) | (1 << 12); // enbale spritees and bgs
    REG_BG0CNT = BG_SIZE_SMALL | BG_CHARBLOCK(2) | BG_SCREENBLOCK(22) | (0);
    REG_BG1CNT = BG_SIZE_WIDE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(24) | (3 & (3));
    REG_BG2CNT = BG_SIZE_WIDE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(28) | (3 & (3));
    REG_BG3CNT = BG_SIZE_WIDE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(30) | (3 & (3));
    // tiles for forest bg
    DMANow(3, tileset1Pal, &BG_PALETTE[0], tileset1PalLen / 2);
    DMANow(3, tileset1Tiles, &CHARBLOCK[0], sizeof(tileset1Tiles) / 2);
    // tiles for ascii
    DMANow(3, asciiTiles, &CHARBLOCK[2], asciiTilesLen / 2);
    DMANow(3, asciiPal, &BG_PALETTE[15 * 16], 16);
    BG_PALETTE[15 * 16 + 1] = RGB(31, 31, 31);

    DMANow(3, forestLayer0Map, &SCREENBLOCK[30], sizeof(forestLayer0Map) / 2);
    // DMANow(3, forestLayer3Map, &SCREENBLOCK[24], sizeof(forestLayer3Map) / 2);
    DMANow(3, forestLayer2Map, &SCREENBLOCK[24], sizeof(forestLayer2Map) / 2);
    DMANow(3, forestLayer1Map, &SCREENBLOCK[28], sizeof(forestLayer1Map) / 2);

    // sprite pal and bg
    DMANow(3, tempCharPal, &SPRITE_PAL[0], tempCharPalLen / 2);
    DMANow(3, tempCharTiles, &CHARBLOCK[4], tempCharTilesLen / 2);

    // DMANow(3, enemiesPal, &SPRITE_PAL[sizeof(tempCharPal)], enemiesPalLen/2);
    // DMANow(3, enemiesTiles, &CHARBLOCK[5], enemiesTilesLen / 2);
    hOff = 0;
    vOff = 0;
    hOff1 = 0;
    hOff2 = 0;
    isRuins = 0;

    textScreenblock = 22;

    // initial main character sprite
    mChar.height = 32;
    mChar.width = 16;
    mChar.direction = RIGHT;
    mChar.x = 104;
    mChar.y = 105;
    mChar.oam = 0;
    mChar.frame = 0;
    mChar.frameDelay = 8;
    mChar.anim = IDLE;
    mChar.xVel = 1;
    mChar.yVel = 1;
    mChar.pal = 5;
    buttons = REG_BUTTONS;

    playerWorldX = mChar.x + hOff;
    playerWorldY = mChar.y + vOff;

    // player lives
    lives = 3;

    // Initialize forest enemies (OAM 4-10)

    // Spawn offsets relative to the player's world position.
    // Negative values spawn enemies to the left.
    // Positive values spawn enemies to the right.
    int spawnOffset[] = {-120, -90, -60, 40, 90, 150, 230};

    entityActive = 4;

    for (int i = 4; i < 11; i++)
    {
        entity[i].active = 1;

        entity[i].x = playerWorldX + spawnOffset[i - 4];

        // Keep enemy inside the 512 pixel wide map
        if (entity[i].x < 0)
        {
            entity[i].x = 0;
        }

        if (entity[i].x > 512 - entity[i].width)
        {
            entity[i].x = 512 - entity[i].width;
        }

        entity[i].oam = i;
        entity[i].frame = 0;
        entity[i].frameDelay = 0;
        entity[i].attack = 0;
        entity[i].colTime = 0;
        entity[i].direction = RIGHT;

        // Collar
        if (i == 10)
        {
            entity[i].y = 130;
            entity[i].height = 8;
            entity[i].width = 8;
        }
        // Wolves
        else if (i % 2 == 0)
        {
            entity[i].y = 115;
            entity[i].height = 16;
            entity[i].width = 32;
        }
        // Possums
        else
        {
            entity[i].y = 120;
            entity[i].height = 12;
            entity[i].width = 24;
        }
    }
}

void updateGameL1()
{
    oldButtons = buttons;
    buttons = REG_BUTTONS;
    oldAnim = mChar.anim;
    int prevSurprise = isSurprise;
    isSurprise = 0;

    if (coolDown > 0) {
        coolDown--;
    }
    if (cooldown > 0) {
        cooldown--;
    }
    // Freeze enemy movement for 120 frames
    if (BUTTON_PRESSED(BUTTON_LSHOULDER))
    {
        if(cooldown == 0 && (isOlympus | isUnder)){
        enemyFreezeFrames = 240;
        } else {
            colorCool(5);
        }
    }

    playerWorldX = mChar.x + hOff;
    playerWorldY = mChar.y + vOff;

    // use playes world coords
    int worldLeftX = playerWorldX;
    int worldBottomY = playerWorldY + mChar.height - 1;

    // restore sprite color 10 frames after any hit (acorn, enemy, etc.)
    if (isFlashed && dameagetime > 10)
    {
        Colorback();
    }

     if (isFlashed && coolDown > 900)
    {
        Colorback();
    }
    if (isFlashed && coolDown > 900)
    {
        Colorback();
    }


   

    // acorn behavior
    if (isForest)
    {
        initAcorn(&eyes, &leaves, &acorn, 43);
        acornFall(&eyes, &leaves, &acorn);

        initAcorn(&eyes1, &leaves1, &acorn1, 46);
        acornFall(&eyes1, &leaves1, &acorn1);
    }

    // lightning behavior
    if (isOlympus)
    {
        drawString(8, 1, "Goal: Free the gods ");

        for (int i = 0; i < 5; i++)
        {
            initLight(&spark[i], &strike[i], 60 + i * 2);
            lightStrike(&spark[i], &strike[i]);
        }
    }

    if (isForest && mChar.y < 105 && mChar.anim != JUMP)
    {
        mChar.y++;
    }
    // main Char movement
    mainMovement();

    if (BUTTON_PRESSED(BUTTON_A))
    {
        mChar.anim = JUMP;
    }
    if (BUTTON_PRESSED(BUTTON_B))
    {
        mChar.anim = ATTACK;
        if (prevSurprise)
        {
            mChar.anim = IDLE;
        }
        // mChar.y = 105;
    }
    if (BUTTON_PRESSED(BUTTON_SELECT))
    {
        state = PAUSE;
    }

    if (!BUTTON_HELD(BUTTON_RIGHT) &&
        !BUTTON_HELD(BUTTON_LEFT) &&
        !BUTTON_HELD(BUTTON_UP) &&
        !BUTTON_HELD(BUTTON_DOWN) &&
        mChar.anim != JUMP &&
        mChar.anim != ATTACK)
    {

        mChar.anim = IDLE;
    }

    mChar.frameDelay--;
    if (mChar.frameDelay <= 0)
    {
        if (mChar.anim == ATTACK || mChar.anim == JUMP)
        {
            mChar.frameDelay = 4;
        }
        else
        {
            mChar.frameDelay = 8;
        }
        mChar.frame++;
    }
    if (mChar.anim == WALK)
    {
        mChar.frame %= 4;
    }
    else if (mChar.anim == JUMP && mChar.frame > 6)
    {
        mChar.anim = IDLE;
        mChar.frame = 0;
    }
    else if (mChar.anim == ATTACK && mChar.frame > 6)
    {
        mChar.anim = IDLE;
        mChar.frame = 0;
    }

    if (mChar.anim != oldAnim)
    {
        mChar.frame = 0;
        mChar.frameDelay = 8;
    }

    if (mChar.anim == ATTACK && isSurprise)
    {
        mChar.anim = IDLE;
        mChar.frame = 0;
    }
    // enemy behavior(forest)

    // follow player

    if (entityActive >= 4 && entityActive < 10 &&
        entity[entityActive].active &&
        enemyFreezeFrames == 0)
    {
        // Difference between enemy and player world positions
        int enemyX = entity[entityActive].x;
        int playerX = playerWorldX;

        // Enemy is to the right of player
        if (enemyX > playerX + 10)
        {
            entity[entityActive].direction = 0;

            entity[entityActive].frameDelay++;

            if (entity[entityActive].frameDelay % 2 == 0)
            {
                entity[entityActive].x--;
            }
        }
        // Enemy is to the left of player
        else if (enemyX < playerX - 10)
        {
            entity[entityActive].direction = 1;

            entity[entityActive].frameDelay++;

            if (entity[entityActive].frameDelay % 2 == 0)
            {
                entity[entityActive].x++;
            }
        }
        // Enemy reached player
        else
        {
            entity[entityActive].frame = 0;
        }

        // Walking animation
        if (entity[entityActive].frameDelay % 8 == 0)
        {
            entity[entityActive].frame++;

            if (entity[entityActive].frame > 2)
            {
                entity[entityActive].frame = 0;
            }
        }
    }

    if (entityActive == 11 && !isRuins && !isUnder && !isOlympus)
    {
        // fadeToBack((const unsigned char*)forestLayer3Map, fontPalLen,0 );
        yLock = 1;
        isRuins = 1;
        isForest = 0;
        hideSprites();
        initializeL12();
    }

    if (BUTTON_PRESSED(BUTTON_START) && !isRuins && !isUnder && !isOlympus)
    {
        yLock = 1;
        isForest = 0;
        isRuins = 0;
        isUnder = 0;
        isOlympus = 1;
        entityActive = 11; // same state the forest is in after it's been cleared
        // forest parallax layers  reset them
        REG_BG1HOFF = 0;
        REG_BG1VOFF = 0;
        REG_BG2HOFF = 0;
        REG_BG2VOFF = 0;
        REG_BG3HOFF = 0;
        REG_BG3VOFF = 0;
        hideSprites();
        initializeL3();
    }
    // GLLITCh(fix spawn loaction?)

    // dissapear if attacked (jump on possums)
    if (mChar.anim == JUMP && mChar.frame == 5)
    {
        if (entityActive < 11 && entityActive % 2 == 1)
        {
            if (collision(mChar.x, mChar.y, mChar.width, mChar.height, entity[entityActive].x - hOff, entity[entityActive].y - vOff, entity[entityActive].width, entity[entityActive].height))
            {
                shadowOAM[entityActive].attr0 = ATTR0_HIDE;
                entity[entityActive].active = 0;
                entityActive++;
            }
        }
    }

    // dissapear if attacked
    if (mChar.anim == ATTACK && mChar.frame == 5)
    {
        if (entityActive < 11)
        {
            if (collision(mChar.x, mChar.y, mChar.width, mChar.height, entity[entityActive].x - hOff, entity[entityActive].y - vOff, entity[entityActive].width, entity[entityActive].height))
            {
                playSoundA(aCry_data, aCry_length, 0);
                shadowOAM[entityActive].attr0 = ATTR0_HIDE;
                entity[entityActive].active = 0;
                entityActive++;
            }
        }
    }

    // wolf attack anim
    if (entityActive < 10 && entityActive % 2 == 0)
    {
        int touching = collision(
            mChar.x, mChar.y, mChar.width, mChar.height,
            entity[entityActive].x - hOff - 24,
            entity[entityActive].y - vOff,
            entity[entityActive].width + 24,
            entity[entityActive].height);

        if (touching && !entity[entityActive].attack)
        {
            entity[entityActive].attack = 1;
            entity[entityActive].frame = 0;
            entity[entityActive].frameDelay = 0;
        }

        // wolf attack animation
        if (entity[entityActive].attack)
        {
            entity[entityActive].frameDelay++;

            if (entity[entityActive].frameDelay >= 16)
            {
                entity[entityActive].frameDelay = 0;
                entity[entityActive].frame++;

                if (entity[entityActive].frame >= 6)
                {
                    entity[entityActive].frame = 0;
                    entity[entityActive].attack = 0;
                }
                if (entity[entityActive].frame == 2)
                {
                    if (entity[entityActive].x > playerWorldX)
                    {
                        entity[entityActive].x += 10;
                    }
                    else
                    {
                        entity[entityActive].x -= 10;
                    }
                }
            }
        }
    }

    // collide collar
    if (entityActive == 10 && collision(mChar.x, mChar.y, mChar.width, mChar.height, entity[entityActive].x - hOff, entity[entityActive].y - vOff, entity[entityActive].width, entity[entityActive].height))
    {
        isSurprise = 1;
    }

    // colide athena
    if (isRuins && collision(mChar.x, mChar.y, mChar.width, mChar.height, 264 - hOff, 0 - vOff, 32, 48))
    {
        isSurprise = 1;

        if (!dogFound && BUTTON_PRESSED(BUTTON_B))
        {
            dogFound = 1;
        }

        if (dogFound && (off1 > 2) && BUTTON_PRESSED(BUTTON_B))
        {
            gift1 = 1;
            radius = 20;
            angle = 0;
            giftFrame = 0;
            isSurprise = 0;
        }
    }
    else
    {
        isSurprise = 0;
    }

    if (isUnder && collision(mChar.x, mChar.y, mChar.width, mChar.height,
                             (30 * 8 + 8) - hOff, 8 - vOff, 32, 48))
    {
        isSurprise = 1;

        if (!hadesTalked && BUTTON_PRESSED(BUTTON_B))
        {
            hadesTalked = 1;
        }

        if (hadesTalked && (off2 > 4) && BUTTON_PRESSED(BUTTON_B))
        {
            gift1 = 1;
            radius = 20;
            angle = 0;
            giftFrame = 0;
            isSurprise = 0;
        }
    }

    // player collision box in world coords (+4/+24 matches the offset colorAt uses for the feet)
    int pX = playerWorldX + 4;
    int pY = playerWorldY + 24;
    int pW = mChar.width;
    int pH = mChar.height;
    int isAttacking = (mChar.anim == ATTACK);
    // true for exactly one update per swing (the update where frame becomes 5)
    int attackHit = (mChar.anim == ATTACK && mChar.frame == 5 && mChar.frameDelay == 4);

    // collide dryad (satyrs and underworld enemies are handled in chaseEnemy)
    for (int i = 0; i < 3; i++)
    {
        // dog + offering logic
        if (isRuins)
        {
            dog.direction = (dog.x > worldLeftX);

            for (int i = 0; i < 3; i++)
            {
                if (dogFound && offer1[i].active && collision(playerWorldX, playerWorldY + 24, mChar.width, mChar.height, offer1[i].x - 8, offer1[i].y - 8, 24, 24))
                {
                    isSurprise = 1;
                    if (BUTTON_PRESSED(BUTTON_B))
                    {
                        offer1[i].active = 0;
                        off1++;
                    }
                }
            }

            if (dogFound && off1 < 3)
            {
                drawString(8, 1, "Goal: Find offerings ");
            }
            else if (off1 == 3)
            {
                drawString(8, 1, "Goal: Return to Athena ");
            }
            else
            {
                drawString(8, 1, "Goal: Find your dog  ");
            }
        }

        // dryad
        if (isRuins && dryad[i].active)
        {
            int touching = collision(pX, pY, pW, pH, dryad[i].x, dryad[i].y, dryad[i].width, dryad[i].height);
            // shoot projectile
            if (dryad[i].projTime > 0)
            {
                dryad[i].projTime--;
            }
            // only fire when off cooldown and the last projectile is gone
            if (collision(pX, pY, pW, pH, dryad[i].x - (6 * 8), dryad[i].y - 48,
                          dryad[i].width + 96, dryad[i].height + 96) &&
                dryad[i].projTime == 0 && !proj1[i].active)
            {
                launch(&proj1[i], &dryad[i]);
            }
            contact(&dryad[i], touching, isAttacking, attackHit);
            updateProj(&proj1[i], pX, pY, pW, pH);
        }
    }

    if (gift1)
    {

        giftx = mChar.x + cos(angle) * radius;
        gifty = mChar.y + sin(angle) * radius;
        giftFrame++;
        if (mChar.frame % 5 == 0)
        {
            radius--;
            angle++;
            if (giftFrame > 6)
            {
                giftFrame = 0;
            }
        }
        if (radius == 4)
        {

            if (isUnder)
            {
                isOlympus = 1;
            }
            else if (isRuins)
            {
                isUnder = 1;
            }
            gift1 = 0;
        }
    }

    if (isOlympus && isUnder)
    {
        isUnder = 0;
        isRuins = 0;
        isForest = 0;
        hideSprites();
        initializeL3();
    }

    // basic enemy behavior(ruins)
    int xdif;
    int ydif;

    if (isRuins)
    {

        for (int i = 0; i < 3; i++)
        {
            xdif = dryad[i].x - (worldLeftX);
            ydif = dryad[i].y - (worldBottomY);

            // Face left
            if (xdif > 0 && abs(xdif) > abs(ydif))
            {
                dryad[i].direction = 1;
            }
            // Face right
            else if (xdif < 0 && abs(xdif) > abs(ydif))
            {
                dryad[i].direction = 0;
            }
            // Face up
            else if (ydif > 0)
            {
                dryad[i].direction = 2;
            }
            // Face down
            else
            {
                dryad[i].direction = 3;
            }
            chaseEnemy(&dryad[i], pX, pY, pW, pH, satyrChaseRange, isAttacking, attackHit);
            // satyr chase + contact
            chaseEnemy(&satyr[i], pX, pY, pW, pH, satyrChaseRange, isAttacking, attackHit);
        }
    }

    // enemy behavior(under)
    if (isUnder)
    {
        for (int i = 0; i < 2; i++)
        {
            chaseEnemy(&cerberus[i], pX, pY, pW, pH, aggroRange, isAttacking, attackHit);
            chaseEnemy(&wraith[i], pX, pY, pW, pH, aggroRange, isAttacking, attackHit);
            chaseEnemy(&necro[i], pX, pY, pW, pH, aggroRange, isAttacking, attackHit);
            chaseEnemy(&knight[i], pX, pY, pW, pH, aggroRange, isAttacking, attackHit);
        }
    }

    if (isUnder)
    {
        // offerings (only collectable after talking to Hades)
        for (int i = 0; i < 5; i++)
        {
            if (hadesTalked && offer2[i].active && collision(playerWorldX, playerWorldY + 24, mChar.width, mChar.height, offer2[i].x - 8, offer2[i].y - 8, 24, 24))
            {
                isSurprise = 1;
                if (BUTTON_PRESSED(BUTTON_B))
                {
                    offer2[i].active = 0;
                    off2++;
                }
            }
        }

        // goal text
        if (!hadesTalked)
        {
            drawString(8, 1, "Goal: Talk to Hades    ");
        }
        else if (off2 < 5)
        {
            drawString(8, 1, "Goal: Find offerings   ");
        }
        else
        {
            drawString(8, 1, "Goal: Return to Hades  ");
        }

        // wraith: face the player, shoot orbs (like the dryad)
        for (int i = 0; i < 2; i++)
        {
            if (wraith[i].active)
            {
                facePlayer(&wraith[i], pX, pY, pW, pH);

                if (wraith[i].projTime > 0)
                {
                    wraith[i].projTime--;
                }
                // only fire when off cooldown and the last orb is gone
                if (collision(pX, pY, pW, pH, wraith[i].x - (6 * 8), wraith[i].y - 48,
                              wraith[i].width + 96, wraith[i].height + 96) &&
                    wraith[i].projTime == 0 && !proj2[i].active)
                {
                    launch(&proj2[i], &wraith[i]);
                }
            }
            updateProj(&proj2[i], pX, pY, pW, pH);
        }

    }

        // enemy behavior(olympus): sentinels chase like the other enemies
    if (isOlympus)
    {
        for (int i = 0; i < 4; i++)
        {
            chaseEnemy(&sent[i], pX, pY, pW, pH, aggroRange, isAttacking, attackHit);
        }
    }

    if (isUnder && isRuins)
    {
        isRuins = 0;
        hideSprites();
        initializeL2();
    }

    if (isOlympus)
    {
        for (int i = 0; i < 3; i++)
        {
            if (key[i].active && collision(playerWorldX, playerWorldY + 24, mChar.width, mChar.height,
                                           key[i].x - 8, key[i].y - 8, 24, 24))
            {
                isSurprise = 1;
                if (BUTTON_PRESSED(BUTTON_B))
                {
                    key[i].active = 0;
                    keys++;
                }
            }
        }
       if (collision(playerWorldX, playerWorldY + 24, mChar.width, mChar.height,
              30*8, 64, 32, 48))
{
    isSurprise = 1;
    if (BUTTON_PRESSED(BUTTON_B) && keys == 3)
    {
        isOpen = 1;
        state = WIN;
    }
}
    }

    if (enemyFreezeFrames > 0)
    {
        enemyFreezeFrames--;
    }

    if (BUTTON_PRESSED(BUTTON_RSHOULDER) && isOlympus)
    {
        if(coolDown == 0){
            lives++;
            
        } else {
            colorCool(5);
        }
    }

    if (lives <= 0)
    {
        state = LOSE;
    }
    dameagetime++;
    // collsion damage
    if (isForest && entityActive < 10 && collision(mChar.x, mChar.y, mChar.width, mChar.height, entity[entityActive].x - hOff, entity[entityActive].y - vOff, entity[entityActive].width, entity[entityActive].height))
    {
        if (entity[entityActive].colTime > 60)
        {

            lives--;
            playSoundA(hurt_data, hurt_length, 0);
            mChar.x -= 10;
            dameagetime = 0;
            changeColor(5);

            entity[entityActive].colTime = 0;
        }
        entity[entityActive].colTime++;
    }
    else if (entityActive < 11)
    {
        entity[entityActive].colTime = 0;
    }

    // parallax
    // foreground
    if (!isForest & (isOlympus))
    {
        REG_BG0HOFF = hOff;
        REG_BG0VOFF = vOff;
        REG_BG1HOFF = hOff;
        REG_BG1VOFF = vOff;
    }
    if (!isForest & isUnder)
    {
        REG_BG0HOFF = hOff;
        REG_BG0VOFF = vOff;
        REG_BG1HOFF = hOff;
        REG_BG1VOFF = vOff;
        REG_BG2HOFF = hOff;
        REG_BG2VOFF = vOff;
    }
    if (isRuins)
    {
        REG_BG0HOFF = hOff;
        REG_BG0VOFF = vOff;
    }
    if (isForest)
    {
        REG_BG1HOFF = hOff;
        REG_BG1VOFF = vOff;
        REG_BG2HOFF = hOff1;
        REG_BG2VOFF = vOff;
        // last layer
        REG_BG3HOFF = hOff2;
        REG_BG3VOFF = vOff;
    }
}

void drawGame()
{
    // hide hears and old sprites
    hideSprites();
    switch (mChar.anim)
    {
    case IDLE:
        if (mChar.direction == UP)
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(16, 0) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        else if (mChar.direction == DOWN)
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(8, 0) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        else
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM | (mChar.direction << 12);
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(0, 0) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        break;
    case WALK:
        if (mChar.direction == UP)
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(walk[mChar.frame] + 16, 0) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        else if (mChar.direction == DOWN)
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(walk[mChar.frame] + 8, 0) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        else
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM | (mChar.direction << 12);
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(walk[mChar.frame], 0) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        break;
    case JUMP:
        if (mChar.direction == UP)
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(jump[mChar.frame] + 20, 4) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        else if (mChar.direction == DOWN)
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(jump[mChar.frame], 4) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        else
        {
            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM | (mChar.direction << 12);
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(jump[mChar.frame] + 10, 4) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        if (isForest && mChar.frame < 3)
        {
            mChar.y--;
        }
        if (isForest && mChar.frame > 3)
        {
            mChar.y++;
        }

        break;
    case ATTACK:
        if (mChar.direction == UP)
        {
            if (mChar.frame == 6)
            {
                shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
                shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(attack2[mChar.frame], 12) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
            }
            else
            {
                shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
                shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
                shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(attack2[mChar.frame], 12) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
            }
        }
        else if (mChar.direction == DOWN)
        {
            if (mChar.frame == 6)
            {
                shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
                shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(attack2[mChar.frame] + 17, 8) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
            }
            else
            {
                shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
                shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM;
                shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(attack2[mChar.frame] + 17, 8) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
            }
        }
        else
        {
            // right or left

            shadowOAM[mChar.oam].attr0 = ATTR0_Y(mChar.y) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[mChar.oam].attr1 = ATTR1_X(mChar.x) | ATTR1_MEDIUM | (mChar.direction << 12);
            shadowOAM[mChar.oam].attr2 = ATTR2_TILEID(attack[mChar.frame], 8) | ATTR2_PRIORITY(1) | ATTR2_PALROW(mChar.pal);
        }
        break;
    }

    // draw lifes use oam 1-3
    for (int i = 1; i < lives + 1; i++)
    {
        shadowOAM[i].attr0 = ATTR0_Y(10) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[i].attr1 = ATTR1_X(10 * i) | ATTR1_TINY;
        shadowOAM[i].attr2 = ATTR2_TILEID(24, 1);
    }

    if (isForest)
    {
        // draw goal
        drawString(8, 1, "Goal: Find your dog ");

        //      draw enemies
        if (entityActive % 2 == 0 && entityActive < 10)
        {
            // wolf
            if (!entity[entityActive].attack)
            {

                shadowOAM[entityActive].attr0 = ATTR0_Y(entity[entityActive].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[entityActive].attr1 = ATTR1_X(entity[entityActive].x - hOff) | ATTR1_MEDIUM | (entity[entityActive].direction << 12);
                shadowOAM[entityActive].attr2 = ATTR2_TILEID(wolfWalk[entity[entityActive].frame], 16) | ATTR2_PRIORITY(0);
            }
            else
            {
                if (entity[entityActive].frame == 2)
                {
                    shadowOAM[entityActive].attr0 = ATTR0_Y(entity[entityActive].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_WIDE;
                    shadowOAM[entityActive].attr1 = ATTR1_X(entity[entityActive].x - hOff) | ATTR1_LARGE | (entity[entityActive].direction << 12);
                    shadowOAM[entityActive].attr2 = ATTR2_TILEID(wolfAttack[entity[entityActive].frame], 16) | ATTR2_PRIORITY(0);
                }
                else
                {
                    shadowOAM[entityActive].attr0 = ATTR0_Y(entity[entityActive].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                    shadowOAM[entityActive].attr1 = ATTR1_X(entity[entityActive].x - hOff) | ATTR1_MEDIUM | (entity[entityActive].direction << 12);
                    shadowOAM[entityActive].attr2 = ATTR2_TILEID(wolfAttack[entity[entityActive].frame], 16) | ATTR2_PRIORITY(0);
                }
            }
        }
        if (entityActive % 2 == 1 && entityActive < 10)
        {
            // possum
            shadowOAM[entityActive].attr0 = ATTR0_Y(entity[entityActive].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_WIDE;
            shadowOAM[entityActive].attr1 = ATTR1_X(entity[entityActive].x - hOff) | ATTR1_MEDIUM | (entity[entityActive].direction << 12);
            shadowOAM[entityActive].attr2 = ATTR2_TILEID(28, posWalk[entity[entityActive].frame]) | ATTR2_PRIORITY(2);
        }
        // collar
        if (entityActive == 10)
        {
            shadowOAM[entityActive].attr0 = ATTR0_Y(entity[entityActive].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
            shadowOAM[entityActive].attr1 = ATTR1_X(entity[entityActive].x - hOff) | ATTR1_TINY | (entity[entityActive].direction << 12);
            shadowOAM[entityActive].attr2 = ATTR2_TILEID(26, 1) | ATTR2_PRIORITY(2);
        }
        // draw acorn drops (two sets)
        drawAcorn(&eyes, &leaves, &acorn);
        drawAcorn(&eyes1, &leaves1, &acorn1);
    }
    // athena is oam 11-12

    if (isRuins)
    {
        int athenaX = 272 - hOff;
        int athenaY = 0 - vOff;

        if (athenaX >= 0 && athenaX < 240 &&
            athenaY >= -30 && athenaY < 160)
        {
            shadowOAM[11].attr0 = ATTR0_Y(athenaY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[11].attr1 = ATTR1_X(athenaX) | ATTR1_MEDIUM;
            shadowOAM[11].attr2 = ATTR2_TILEID(30, 1) | ATTR2_PRIORITY(1);
        }
        else
        {
            shadowOAM[11].attr0 = ATTR0_HIDE;
        }
        athenaY = 32 - vOff;
        if (athenaX >= 0 && athenaX < 240 &&
            athenaY >= -30 && athenaY < 160)
        {
            shadowOAM[12].attr0 = ATTR0_Y(athenaY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[12].attr1 = ATTR1_X(athenaX) | ATTR1_MEDIUM;
            shadowOAM[12].attr2 = ATTR2_TILEID(30, 5) | ATTR2_PRIORITY(1);
        }
        else
        {
            shadowOAM[12].attr0 = ATTR0_HIDE;
        }
        // draw trees(25-39)
        for (int i = 0; i < 5; i++)
        {
            shadowOAM[i + 25].attr0 = ATTR0_Y(tree[i].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[i + 25].attr1 = ATTR1_X(tree[i].x - hOff) | ATTR1_LARGE;
            shadowOAM[i + 25].attr2 = ATTR2_TILEID(0, 20) | ATTR2_PRIORITY(0) | ATTR2_PALROW(2);
        }
        // draw bush(30-34)
        for (int i = 0; i < 5; i++)
        {
            shadowOAM[i + 30].attr0 = ATTR0_Y(bush[i].y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_WIDE;
            shadowOAM[i + 30].attr1 = ATTR1_X(bush[i].x - hOff) | ATTR1_MEDIUM;
            shadowOAM[i + 30].attr2 = ATTR2_TILEID(4, 21) | ATTR2_PRIORITY(1) | ATTR2_PALROW(2);
        }
        // draw dog
        if (
            (dog.x - hOff) + dog.width > 0 &&
            (dog.x - hOff) < 240 && ((dog.y - vOff) + dog.height > 0 && (dog.y - vOff) < 160))
        {
            shadowOAM[21].attr0 = ATTR0_Y(dog.y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_WIDE;
            shadowOAM[21].attr1 = ATTR1_X(dog.x - hOff) | ATTR1_MEDIUM | dog.direction << 12;
            shadowOAM[21].attr2 = ATTR2_TILEID(15, 13) | ATTR2_PRIORITY(0) | ATTR2_PALROW(1);
        }

        // draw satyr
        for (int i = 0; i < 3; i++)
        {
            int screenX = satyr[i].x - hOff;
            int screenY = satyr[i].y - vOff;

            if (satyr[i].active &&
                screenX + satyr[i].width > 0 &&
                screenX < 240 &&
                screenY + satyr[i].height > 0 &&
                screenY < 160)
            {
                int tx;
                if (satyr[i].colTime > 0)
                {
                    // touching the player and winding up a hit (colTime goes 1..90)
                    int f = satyr[i].colTime / 18;
                    if (f > 4)
                    {
                        f = 4;
                    }
                    tx = satyrDash[f];
                }
                else
                {
                    tx = satryrWalk[satyr[i].frame];
                }

                shadowOAM[i + 18].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[i + 18].attr1 = ATTR1_X(screenX) | ATTR1_MEDIUM | ((satyr[i].direction) << 12);
                shadowOAM[i + 18].attr2 = ATTR2_TILEID(tx, 28) | ATTR2_PRIORITY(0) | ATTR2_PALROW(1);
            }
        }

        // draw dryad
        for (int i = 0; i < 3; i++)
        {
            int screenX = dryad[i].x - hOff;
            int screenY = dryad[i].y - vOff;

            if (dryad[i].active &&
                screenX + dryad[i].width > 0 &&
                screenX < 240 &&
                screenY + dryad[i].height > 0 &&
                screenY < 160)
            {
                int d = dryad[i].direction;
                int idx;
                if (d < 2)
                {
                    idx = 1; // left/right
                }
                else if (d == 2)
                {
                    idx = 2; // up
                }
                else
                {
                    idx = 0; // down
                }

                // attack pose for the first 20 frames after firing
                int tx = (dryad[i].projTime > 40) ? dryadAtk[idx] : dryadStand[idx];

                shadowOAM[i + 15].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
                shadowOAM[i + 15].attr1 = ATTR1_X(screenX) | ATTR1_MEDIUM | ((d < 2) ? (d << 12) : 0);
                shadowOAM[i + 15].attr2 = ATTR2_TILEID(tx, 23) | ATTR2_PRIORITY(0) | ATTR2_PALROW(2);
            }
        }

        for (int i = 0; i < 3; i++)
        {
            int sx = proj1[i].x - hOff;
            int sy = proj1[i].y - vOff;
            if (proj1[i].active && sx > -8 && sx < 240 && sy > -8 && sy < 160)
            {
                shadowOAM[proj1[i].oam].attr0 = ATTR0_Y(sy) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[proj1[i].oam].attr1 = ATTR1_X(sx) | ATTR1_TINY;
                shadowOAM[proj1[i].oam].attr2 = ATTR2_TILEID(28, 2) | ATTR2_PRIORITY(0) | ATTR2_PALROW(2);
            }
        }

        // draw offfering ruins
        for (int i = 0; i < 3; i++)
        {
            int screenX = offer1[i].x - hOff;
            int screenY = offer1[i].y - vOff;

            if (offer1[i].active &&
                screenX + offer1[i].width > 0 &&
                screenX < 240 &&
                screenY + offer1[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[offer1[i].oam].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[offer1[i].oam].attr1 = ATTR1_X(screenX) | ATTR1_TINY;
                shadowOAM[offer1[i].oam].attr2 = ATTR2_TILEID(25, 16) | ATTR2_PRIORITY(1) | ATTR2_PALROW(6);
            }
        }
    }

    if (isUnder)
    {
        // hades is oam 21-22
        int hadesX = (30 * 8) + 8 - hOff;
        int hadesY = 8 - vOff;

        if (hadesX >= 0 && hadesX < 240 &&
            hadesY >= -30 && hadesY < 160)
        {
            shadowOAM[21].attr0 = ATTR0_Y(hadesY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[21].attr1 = ATTR1_X(hadesX) | ATTR1_MEDIUM;
            shadowOAM[21].attr2 = ATTR2_TILEID(30, 1) | ATTR2_PRIORITY(0);
        }
        else
        {
            shadowOAM[21].attr0 = ATTR0_HIDE;
        }
        hadesY = 32 - vOff;
        if (hadesX >= 0 && hadesX < 240 &&
            hadesY >= -30 && hadesY < 160)
        {
            shadowOAM[22].attr0 = ATTR0_Y(hadesY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
            shadowOAM[22].attr1 = ATTR1_X(hadesX) | ATTR1_MEDIUM;
            shadowOAM[22].attr2 = ATTR2_TILEID(30, 5) | ATTR2_PRIORITY(0);
        }
        else
        {
            shadowOAM[22].attr0 = ATTR0_HIDE;
        }
        // draw cerberus(35-36)
        for (int i = 0; i < 2; i++)
        {
            int screenX = cerberus[i].x - hOff;
            int screenY = cerberus[i].y - vOff;

            if (cerberus[i].active &&
                screenX + cerberus[i].width > 0 &&
                screenX < 240 &&
                screenY + cerberus[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[i + 35].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[i + 35].attr1 = ATTR1_X(screenX) | ATTR1_MEDIUM | (underFlip(&cerberus[i]) << 12);
                shadowOAM[i + 35].attr2 = ATTR2_TILEID(underTileX(&cerberus[i]), 16) | ATTR2_PRIORITY(1) | ATTR2_PALROW(0);
            }
        }
        // draw wraith(37-38)
        for (int i = 0; i < 2; i++)
        {
            int screenX = wraith[i].x - hOff;
            int screenY = wraith[i].y - vOff;

            if (wraith[i].active &&
                screenX + wraith[i].width > 0 &&
                screenX < 240 &&
                screenY + wraith[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[i + 37].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[i + 37].attr1 = ATTR1_X(screenX) | ATTR1_MEDIUM | (underFlip(&wraith[i]) << 12);
                shadowOAM[i + 37].attr2 = ATTR2_TILEID(wraithTileX[wraith[i].direction], 20) | ATTR2_PRIORITY(1) | ATTR2_PALROW(0);
            }
        }
        // draw necro(39-40)
        for (int i = 0; i < 2; i++)
        {
            int screenX = necro[i].x - hOff;
            int screenY = necro[i].y - vOff;

            if (necro[i].active &&
                screenX + necro[i].width > 0 &&
                screenX < 240 &&
                screenY + necro[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[i + 39].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[i + 39].attr1 = ATTR1_X(screenX) | ATTR1_MEDIUM | (underFlip(&necro[i]) << 12);
                shadowOAM[i + 39].attr2 = ATTR2_TILEID(underTileX(&necro[i]), 24) | ATTR2_PRIORITY(1) | ATTR2_PALROW(0);
            }
        }
        // draw knight(41-42)
        for (int i = 0; i < 2; i++)
        {
            int screenX = knight[i].x - hOff;
            int screenY = knight[i].y - vOff;

            if (knight[i].active &&
                screenX + knight[i].width > 0 &&
                screenX < 240 &&
                screenY + knight[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[i + 41].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[i + 41].attr1 = ATTR1_X(screenX) | ATTR1_MEDIUM | (underFlip(&knight[i]) << 12);
                shadowOAM[i + 41].attr2 = ATTR2_TILEID(underTileX(&knight[i]), 28) | ATTR2_PRIORITY(1) | ATTR2_PALROW(0);
            }
        }

        // wraith orbs (oam 60-61)
        for (int i = 0; i < 2; i++)
        {
            int sx = proj2[i].x - hOff;
            int sy = proj2[i].y - vOff;
            if (proj2[i].active && sx > -8 && sx < 240 && sy > -8 && sy < 160)
            {
                shadowOAM[proj2[i].oam].attr0 = ATTR0_Y(sy) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[proj2[i].oam].attr1 = ATTR1_X(sx) | ATTR1_TINY;
                shadowOAM[proj2[i].oam].attr2 = ATTR2_TILEID(giftAnim[(proj2[i].timer / 4) % 7], 0) | ATTR2_PRIORITY(0) | ATTR2_PALROW(0);
            }
        }

        // draw offerings underworld (oam 55-59)
        for (int i = 0; i < 5; i++)
        {
            int screenX = offer2[i].x - hOff;
            int screenY = offer2[i].y - vOff;

            if (offer2[i].active &&
                screenX + offer2[i].width > 0 &&
                screenX < 240 &&
                screenY + offer2[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[offer2[i].oam].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[offer2[i].oam].attr1 = ATTR1_X(screenX) | ATTR1_TINY;
                shadowOAM[offer2[i].oam].attr2 = ATTR2_TILEID(COIN_TX, COIN_TY) | ATTR2_PRIORITY(1) | ATTR2_PALROW(6);
            }
        }
    }

    if (isOlympus)
    {
        for (int i = 0; i < 3; i++)
        {
            int screenX = key[i].x - hOff;
            int screenY = key[i].y - vOff;

            if (key[i].active &&
                screenX + key[i].width > 0 &&
                screenX < 240 &&
                screenY + key[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[key[i].oam].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
                shadowOAM[key[i].oam].attr1 = ATTR1_X(screenX) | ATTR1_SMALL;
                shadowOAM[key[i].oam].attr2 = ATTR2_TILEID(26, 1) | ATTR2_PRIORITY(1) | ATTR2_PALROW(6);
            }
        }
            // draw lightning
            for (int i = 0; i < 5; i++)
            {
                drawLight(&spark[i], &strike[i]);
            }
        
                    // draw sentinels (oam 70-71)
        for (int i = 0; i < 4; i++)
        {
            int screenX = sent[i].x - hOff;
            int screenY = sent[i].y - vOff;

            if (sent[i].active &&
                screenX + sent[i].width > 0 &&
                screenX < 240 &&
                screenY + sent[i].height > 0 &&
                screenY < 160)
            {
                shadowOAM[sent[i].oam].attr0 = ATTR0_Y(screenY) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
                shadowOAM[sent[i].oam].attr1 = ATTR1_X(screenX) | ATTR1_LARGE | (sent[i].direction << 12);
                shadowOAM[sent[i].oam].attr2 = ATTR2_TILEID(0 + sent[i].frame * 4, 16) | ATTR2_PRIORITY(1) | ATTR2_PALROW(7);
            }
        }

        //draw door

        int doorX = 30*8 - hOff;
            int doorY = 64 - vOff;
        if (
                doorX + 64 > 0 &&
                doorX < 240 &&
                doorY + 64 > 0 &&
                doorY < 160)
            {
        if(!isOpen){
             shadowOAM[74].attr0 = ATTR0_Y(64-vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
            shadowOAM[74].attr1 = ATTR1_X(30*8-hOff) | ATTR1_MEDIUM  ;
            shadowOAM[74].attr2 = ATTR2_TILEID(22,25) | ATTR2_PRIORITY(1) | ATTR2_PALROW(1);
        } else {
            shadowOAM[75].attr0 = ATTR0_Y(64-vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
            shadowOAM[75].attr1 = ATTR1_X(29*8-hOff) | ATTR1_MEDIUM  ;
            shadowOAM[75].attr2 = ATTR2_TILEID(26,25) | ATTR2_PRIORITY(1) | ATTR2_PALROW(1);
            shadowOAM[76].attr0 = ATTR0_Y(64-vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
            shadowOAM[76].attr1 = ATTR1_X(31*8-hOff) | ATTR1_MEDIUM  ;
            shadowOAM[76].attr2 = ATTR2_TILEID(28,25) | ATTR2_PRIORITY(1) | ATTR2_PALROW(1);
        }
    }
    }

    // surprised oam 13
    if (isSurprise)
    {
        shadowOAM[13].attr0 = ATTR0_Y(mChar.y - 5) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[13].attr1 = ATTR1_X(mChar.x) | ATTR1_TINY;
        shadowOAM[13].attr2 = ATTR2_TILEID(25, 1);
    }

    // gifts are oam 14
    if (gift1)
    {
        shadowOAM[14].attr0 = ATTR0_Y(gifty) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[14].attr1 = ATTR1_X(giftx) | ATTR1_TINY;
        shadowOAM[14].attr2 = ATTR2_TILEID(giftAnim[giftFrame], 0);
    }

    DMANow(3, shadowOAM, OAM, sizeof(shadowOAM) / 2);
}

void initialize()
{
    mgba_open();
    hideSprites();
    setupSounds();
    setupInterrupts();
    initSongs();
    goToOff();
    playSoundB(temp_data, temp_length, 1);
}

void title1()
{

    oldButtons = buttons;
    buttons = REG_BUTTONS;

    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    
    DMANow(3, titlePal, BG_PALETTE, titlePalLen / 2);
    DMANow(3, titleBitmap, videoBuffer, titleBitmapLen / 2);

    if (BUTTON_PRESSED(BUTTON_START))
    {
        instruction(); 
        state = INSTRUCTION;
    }
    waitForVBlank();
}

void instruction()
{

    oldButtons = buttons;
    buttons = REG_BUTTONS;

    REG_DISPCTL = MODE(4) | BG_ENABLE(2);

    DMANow(3, instructionsPal, BG_PALETTE, instructionsPalLen / 2);
    DMANow(3, instructionsBitmap, videoBuffer, instructionsBitmapLen / 2);

    if (BUTTON_PRESSED(BUTTON_START))
    {
        initializeL1(); 
        state = START;
    }
    waitForVBlank();
}

void goToOff()
{

    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | SPRITE_ENABLE;
    shadowOAM[3].attr0 = ATTR0_Y(34) | ATTR0_SQUARE | ATTR0_HIDE;
    shadowOAM[4].attr0 = ATTR0_Y(33) | ATTR0_SQUARE | ATTR0_HIDE;
    shadowOAM[5].attr0 = ATTR0_Y(33) | ATTR0_SQUARE | ATTR0_HIDE;
    soundState = OFF;

    // Disable timers
    REG_TM2CNT = 0;
    REG_TM2D = 0;
    REG_TM3CNT = 0;
    REG_TM2D = 0;

    // TODO 4.2: Stop sounds when MP3 turns off
    stopSounds();
}

void start()
{
    isL1 = 1;
}

// L12
void initializeL12()
{
    REG_BG1HOFF = 0;
    REG_BG1VOFF = 0;
    mapHeight = 512;
    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | BG_ENABLE(1) | (1 << 12);
    REG_BG0CNT = BG_SIZE_LARGE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(24) | (3 & (3));
    REG_BG1CNT = BG_SIZE_SMALL | BG_CHARBLOCK(2) | BG_SCREENBLOCK(22) | 0; // ruins map

    DMANow(3, ruins_tilesetPal, &BG_PALETTE[0], ruins_tilesetPalLen / 2);
    DMANow(3, ruins_tilesetTiles, &CHARBLOCK[0], sizeof(ruins_tilesetTiles) / 2);
    DMANow(3, RuinsMap, &SCREENBLOCK[24], sizeof(RuinsMap) / 2);
    BG_PALETTE[0] = RGB(13, 12, 10);

    DMANow(3, asciiTiles, &CHARBLOCK[2], asciiTilesLen / 2);
    DMANow(3, asciiPal, &BG_PALETTE[15 * 16], 16);
    BG_PALETTE[15 * 16 + 1] = RGB(31, 31, 31);

    textScreenblock = 22;
    clearText();

    playSoundB(ruinsMusic_data, ruinsMusic_length, 1);

    // get camera position

    playerWorldX = 440;
    playerWorldY = 300;

    mChar.x = 120 - 16;
    mChar.y = 80 - 32;

    hOff = playerWorldX - mChar.x;
    vOff = playerWorldY - mChar.y;

    REG_BG0HOFF = hOff; // 348
    REG_BG0VOFF = vOff; // 196
    mChar.height = 4;
    mChar.width = 4;
    mChar.direction = RIGHT;

    mChar.oam = 0;
    mChar.frame = 0;
    mChar.frameDelay = 6;
    mChar.anim = IDLE;
    mChar.xVel = 1;
    mChar.yVel = 1;
    mChar.pal = 5;
    buttons = REG_BUTTONS;

    playerWorldX = mChar.x + hOff;
    playerWorldY = mChar.y + vOff;

    // player lives
    lives = 3;
    // initialize trees
    for (int i = 0; i < 5; i++)
    {
        tree[i].x = (treeCord[i * 2] * 8);
        tree[i].y = (treeCord[i * 2 + 1] * 8);
        tree[i].direction = 0;
        tree[i].oam = i + 25;
        tree[i].height = 48;
        tree[i].width = 32;
    }
    // bush
    for (int i = 0; i < 5; i++)
    {
        bush[i].x = (bushCord[i * 2] * 8);
        bush[i].y = (bushCord[i * 2 + 1] * 8);
        bush[i].direction = 0;
        bush[i].oam = i + 31;
        bush[i].height = 16;
        bush[i].width = 24;
    }

    dog.x = (30 * 8);
    dog.y = (5 * 8);
    dog.direction = 0;
    dog.oam = 21;
    dog.height = 16;
    dog.width = 24;
    // satyr
    for (int i = 0; i < 3; i++)
    {
        satyr[i].x = (satyrCord[i * 2] * 8);
        satyr[i].y = (satyrCord[i * 2 + 1] * 8);
        satyr[i].direction = 0;
        satyr[i].oam = i + 18;
        satyr[i].height = 32;
        satyr[i].width = 24;
        satyr[i].active = 1;
        satyr[i].health = 2;
        satyr[i].colTime = 0;
        satyr[i].attack = 0;
        satyr[i].frame = 0;
        satyr[i].frameDelay = 6;
    }

    for (int i = 0; i < 3; i++)
    {
        dryad[i].x = (dryadCord[i * 2] * 8);
        dryad[i].y = (dryadCord[i * 2 + 1] * 8);
        dryad[i].direction = 0;
        dryad[i].oam = i + 15;
        dryad[i].height = 32;
        dryad[i].width = 16;
        dryad[i].health = 2;
        dryad[i].colTime = 0;
        dryad[i].active = 1;
        dryad[i].attack = 0;
        dryad[i].frame = 0;
        dryad[i].frameDelay = 6;
    }

    // dryad projectiles

    for (int i = 0; i < 3; i++)
    {
        proj1[i].x = 0;
        proj1[i].y = 0;
        proj1[i].timer = 0;
        dryad[i].projTime = 0;
        proj1[i].oam = i + 49;
        proj1[i].height = 8;
        proj1[i].width = 8;
        proj1[i].active = 0;
        proj1[i].speed = 2;
    }

    // offering
    for (int i = 0; i < 3; i++)
    {
        offer1[i].x = (o1Cord[i * 2] * 8);
        offer1[i].y = (o1Cord[i * 2 + 1] * 8);
        offer1[i].direction = 0;
        offer1[i].oam = i + 52;
        offer1[i].height = 8;
        offer1[i].width = 8;
        offer1[i].active = 1;
    }
}

void lose()
{
    oldButtons = buttons;
    buttons = REG_BUTTONS;

    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, losePal, BG_PALETTE, losePalLen / 2);
    DMANow(3, loseBitmap, videoBuffer, loseBitmapLen / 2);
    if (BUTTON_PRESSED(BUTTON_START))
    {
        resetGame();
        initializeL1();
        state = LEVELONE;
    }
    waitForVBlank();
}

void resetGame()
{
    isForest = 1;
    isRuins = 0;
    isUnder = 0;
    isOlympus = 0;
    entityActive = 4;
    keys = 0;
    off1 = 0;
    off2 = 0;
    isOpen = 0;
    dogFound = 0;
    hadesTalked = 0;
    gift1 = 0;
    isSurprise = 0;
    enemyFreezeFrames = 0;
    isFlashed = 0;
    for (int i = 0; i < 3; i++)
    {
        key[i].active = 0;
    }
    for (int i = 0; i < 5; i++)
    {
        spark[i].active = 0;
        strike[i].active = 0;
    }
    eyes.active = leaves.active = acorn.active = 0;
    eyes1.active = leaves1.active = acorn1.active = 0;
}

void cutscene(){
    

}

void win()
{
    oldButtons = buttons;
    buttons = REG_BUTTONS;

    REG_DISPCTL = MODE(4) | BG_ENABLE(2);
    DMANow(3, winStatePal, BG_PALETTE, winStatePalLen / 2);
    DMANow(3, winStateBitmap, videoBuffer, winStateBitmapLen / 2);
    if (BUTTON_PRESSED(BUTTON_START))
    {
        resetGame();
        initializeL1();
        state = LEVELONE;
    }
    waitForVBlank();
}
void pause()
{
    oldButtons = buttons;
    buttons = REG_BUTTONS;
    pauseSounds();

    if (BUTTON_PRESSED(BUTTON_SELECT))
    {
        unpauseSounds();
        state = LEVELONE;
    }
    waitForVBlank();
}

void initializeL2()
{
    // tiles for underworld
    playSoundB(underMusic_data, underMusic_length, 1);
    mapHeight = 512;

    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | BG_ENABLE(1) | BG_ENABLE(2) | BG_ENABLE(3) | (1 << 12);
    REG_BG0CNT = BG_SIZE_LARGE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(20) | (3 & (3));
    REG_BG1CNT = BG_SIZE_LARGE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(24) | (2);
    REG_BG2CNT = BG_SIZE_LARGE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(28) | (1);
    // use screenblocks 20-31.
    REG_BG3CNT = BG_SIZE_SMALL | BG_CHARBLOCK(2) | BG_SCREENBLOCK(18) | 0;
    REG_BG3HOFF = 0;
    REG_BG3VOFF = 0;
    DMANow(3, underworld_tilesetPal, &BG_PALETTE[0], underworld_tilesetPalLen / 2);
    DMANow(3, underworld_tilesetTiles, &CHARBLOCK[0], sizeof(underworld_tilesetTiles) / 2);
    DMANow(3, underworldLayer0Map, &SCREENBLOCK[20], sizeof(underworldLayer0Map) / 2);
    DMANow(3, underworldLayer1Map, &SCREENBLOCK[24], sizeof(underworldLayer1Map) / 2);
    DMANow(3, underworldLayer2Map, &SCREENBLOCK[28], sizeof(underworldLayer2Map) / 2);
    DMANow(3, underSpritePal, &SPRITE_PAL[0], underSpritePalLen / 2);
    DMANow(3, underSpriteTiles, &CHARBLOCK[4], underSpriteTilesLen / 2);

    DMANow(3, asciiTiles, &CHARBLOCK[2], asciiTilesLen / 2);
    DMANow(3, asciiPal, &BG_PALETTE[15 * 16], 16);
    BG_PALETTE[15 * 16 + 1] = RGB(31, 31, 31);
    textScreenblock = 18;
    clearText();

    // get camera position

    playerWorldX = 240;
    playerWorldY = 464;

    mChar.x = 120 - 16;
    mChar.y = 80 - 32;

    hOff = playerWorldX - mChar.x;
    vOff = playerWorldY - mChar.y;

    REG_BG0HOFF = hOff; //
    REG_BG0VOFF = vOff; //
    mChar.height = 4;
    mChar.width = 4;
    mChar.direction = RIGHT;

    mChar.oam = 0;
    mChar.frame = 0;
    mChar.frameDelay = 8;
    mChar.anim = IDLE;
    mChar.xVel = 1;
    mChar.pal = 5;

    buttons = REG_BUTTONS;

    playerWorldX = mChar.x + hOff;
    playerWorldY = mChar.y + vOff;

    // player lives
    lives = 3;

    hadesTalked = 0;
    off2 = 0;
    gift1 = 0;

    // Underworld enemies
    for (int i = 0; i < 2; i++)
    {
        cerberus[i].x = cerbCord[i * 2] * 8;
        cerberus[i].y = cerbCord[i * 2 + 1] * 8;
        cerberus[i].oam = 35 + i;
        cerberus[i].width = 32;
        cerberus[i].height = 32;
        cerberus[i].direction = RIGHT;
        cerberus[i].active = 1;
        cerberus[i].frame = 0;
        cerberus[i].frameDelay = 8;
        cerberus[i].health = 3;
        cerberus[i].colTime = 0;
        cerberus[i].attack = 0;

        wraith[i].x = wraithCord[i * 2] * 8;
        wraith[i].y = wraithCord[i * 2 + 1] * 8;
        wraith[i].oam = 37 + i;
        wraith[i].width = 32;
        wraith[i].height = 32;
        wraith[i].direction = RIGHT;
        wraith[i].active = 1;
        wraith[i].frame = 0;
        wraith[i].frameDelay = 8;
        wraith[i].health = 3;
        wraith[i].colTime = 0;
        wraith[i].attack = 0;
        wraith[i].projTime = 0;

        necro[i].x = necroCord[i * 2] * 8;
        necro[i].y = necroCord[i * 2 + 1] * 8;
        necro[i].oam = 39 + i;
        necro[i].width = 32;
        necro[i].height = 32;
        necro[i].direction = RIGHT;
        necro[i].active = 1;
        necro[i].frame = 0;
        necro[i].frameDelay = 8;
        necro[i].health = 3;
        necro[i].colTime = 0;
        necro[i].attack = 0;

        knight[i].x = knightCord[i * 2] * 8;
        knight[i].y = knightCord[i * 2 + 1] * 8;
        knight[i].oam = 41 + i;
        knight[i].width = 32;
        knight[i].height = 32;
        knight[i].direction = RIGHT;
        knight[i].active = 1;
        knight[i].frame = 0;
        knight[i].frameDelay = 8;
        knight[i].health = 3;
        knight[i].colTime = 0;
        knight[i].attack = 0;
    }

    // wraith orbs
    for (int i = 0; i < 2; i++)
    {
        proj2[i].x = 0;
        proj2[i].y = 0;
        proj2[i].timer = 0;
        proj2[i].direction = 0;
        proj2[i].oam = i + 60;
        proj2[i].height = 8;
        proj2[i].width = 8;
        proj2[i].active = 0;
        proj2[i].speed = 2;
    }

    // hades offerings (oam 55-59)
    for (int i = 0; i < 5; i++)
    {
        offer2[i].x = (o2Cord[i * 2] * 8);
        offer2[i].y = (o2Cord[i * 2 + 1] * 8);
        offer2[i].direction = 0;
        offer2[i].oam = i + 55;
        offer2[i].height = 8;
        offer2[i].width = 8;
        offer2[i].active = 1;
    }
}

void initializeL3()
{
    clearText();
    playSoundB(olympusMusic_data, olympusMusic_length, 1);
    // tiles for Olympus
    isOlympus = 1;
    isUnder = 0;
    isRuins = 0;
    isForest = 0;

    mapHeight = 512;
    REG_DISPCTL = MODE(0) | BG_ENABLE(0) | BG_ENABLE(1) | BG_ENABLE(3) | (1 << 12);
    REG_BG0CNT = BG_SIZE_LARGE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(22) | (3);
    REG_BG1CNT = BG_SIZE_LARGE | BG_CHARBLOCK(0) | BG_SCREENBLOCK(26) | (2);
    REG_BG3CNT = BG_SIZE_SMALL | BG_CHARBLOCK(2) | BG_SCREENBLOCK(20) | (0);

    DMANow(3, olympusTilesetPal, &BG_PALETTE[0], olympusTilesetPalLen / 2);
    DMANow(3, olympusTilesetTiles, &CHARBLOCK[0], sizeof(olympusTilesetTiles) / 2);
    DMANow(3, olympusLayer0Map, &SCREENBLOCK[22], sizeof(olympusLayer0Map) / 2);
    DMANow(3, olympusLayer1Map, &SCREENBLOCK[26], sizeof(olympusLayer1Map) / 2);
    DMANow(3, OlympusSpritePal, &SPRITE_PAL[0], OlympusSpritePalLen / 2);
    DMANow(3, OlympusSpriteTiles, &CHARBLOCK[4], OlympusSpriteTilesLen / 2);
    SPRITE_PAL[98] = RGB(29, 26, 6);

    DMANow(3, asciiTiles, &CHARBLOCK[2], asciiTilesLen / 2);
    DMANow(3, asciiPal, &BG_PALETTE[15 * 16], 16);
    BG_PALETTE[15 * 16 + 1] = RGB(31, 31, 31);
    BG_PALETTE[0] = RGB(8, 8, 10);

    textScreenblock = 20;
    clearText(); // sb 20 still holds old map data from other levels
    REG_BG3HOFF = 0;
    REG_BG3VOFF = 0;

    // get camera position

    playerWorldX = 240;
    playerWorldY = 464;

    mChar.x = 120 - 16;
    mChar.y = 80 - 32;

    hOff = playerWorldX - mChar.x;
    vOff = playerWorldY - mChar.y;

    REG_BG0HOFF = hOff; //
    REG_BG0VOFF = vOff; //
    mChar.height = 4;
    mChar.width = 4;
    mChar.direction = RIGHT;

    mChar.oam = 0;
    mChar.frame = 0;
    mChar.frameDelay = 8;
    mChar.anim = IDLE;
    mChar.xVel = 1;
    mChar.yVel = 1;
    mChar.pal = 5;
    buttons = REG_BUTTONS;

    playerWorldX = mChar.x + hOff;
    playerWorldY = mChar.y + vOff;

    // player lives
    lives = 3;

    for (int i = 0; i < 3; i++)
    {
        key[i].x = (keyCord[i * 2] * 8);
        key[i].y = (keyCord[i * 2 + 1] * 8);
        key[i].direction = 0;
        key[i].oam = i + 22;
        key[i].height = 8;
        key[i].width = 8;
        key[i].active = 1;
    }

        // sentinel (oam 70-71), 5 hits to kill
    for (int i = 0; i < 4; i++)
    {
        sent[i].x = sentCord[i * 2] * 8;
        sent[i].y = sentCord[i * 2 + 1] * 8;
        sent[i].oam = 70 + i;
        sent[i].width = 32;
        sent[i].height = 64;
        sent[i].direction = RIGHT;
        sent[i].active = 1;
        sent[i].frame = 0;
        sent[i].frameDelay = 4;
        sent[i].health = 5;
        sent[i].colTime = 0;
        sent[i].attack = 0;
    }
}

void mainMovement()
{
    // use playes world coords
    int worldLeftX = playerWorldX;
    int worldRightX = playerWorldX + mChar.width - 1;
    int worldTopY = playerWorldY;
    int worldBottomY = playerWorldY + mChar.height - 1;
    if (BUTTON_HELD(BUTTON_DOWN) && yLock)
    {
        if (isForest)
        {
            mChar.y += mChar.yVel;
        }
        else if ((isRuins) && colorAt((const unsigned char *)CollisionRuinsBitmap, worldLeftX, worldBottomY + mChar.yVel, 512, 512) && colorAt((const unsigned char *)CollisionRuinsBitmap, worldRightX, worldBottomY + mChar.yVel, 512, 512))
        {

            vOff += mChar.yVel;
        }
        else if ((isUnder) && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldLeftX, worldBottomY + mChar.yVel, 512, 512) && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldRightX, worldBottomY + mChar.yVel, 512, 512))
        {

            vOff += mChar.yVel;
        }
        else if ((isOlympus) && colorAt((const unsigned char *)olympusCollisionBitmap, worldLeftX, worldBottomY + mChar.yVel, 512, 512) && colorAt((const unsigned char *)olympusCollisionBitmap, worldRightX, worldBottomY + mChar.yVel, 512, 512))
        {

            vOff += mChar.yVel;
        }

        mChar.direction = DOWN;
        mChar.anim = WALK;
        //  mChar.y = 105;
    }
    if (BUTTON_HELD(BUTTON_UP) && yLock)
    {
        if (isForest && mChar.y > 0)
        {
            mChar.y -= mChar.yVel;
        }
        else if (isRuins && worldTopY > 0 && colorAt((const unsigned char *)CollisionRuinsBitmap, worldRightX, worldTopY - mChar.yVel, 512, 512) && colorAt((const unsigned char *)CollisionRuinsBitmap, worldLeftX, worldTopY - mChar.yVel, 512, 512))
        {

            vOff -= mChar.yVel;
        }
        else if (isUnder && worldTopY > 0 && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldRightX, worldTopY - mChar.yVel, 512, 512) && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldLeftX, worldTopY - mChar.yVel, 512, 512))
        {

            vOff -= mChar.yVel;
        }
        else if (isOlympus && worldTopY > 0 && colorAt((const unsigned char *)olympusCollisionBitmap, worldRightX, worldTopY - mChar.yVel, 512, 512) && colorAt((const unsigned char *)olympusCollisionBitmap, worldLeftX, worldTopY - mChar.yVel, 512, 512))
        {

            vOff -= mChar.yVel;
        }

        mChar.direction = UP;
        mChar.anim = WALK;
        //  mChar.y = 105;
    }
    if (BUTTON_HELD(BUTTON_RIGHT))
    {
        if (mChar.frameDelay % 2 == 0)
        {

            if (isForest)
            {
                hOff++;
            }
            else if (isRuins && colorAt((const unsigned char *)CollisionRuinsBitmap, worldRightX + mChar.xVel, worldTopY, 512, 512) && colorAt((const unsigned char *)CollisionRuinsBitmap, worldRightX + mChar.xVel, worldBottomY, 512, 512))
            {
                hOff++;
            }
            else if (isUnder && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldRightX + mChar.xVel, worldTopY, 512, 512) && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldRightX + mChar.xVel, worldBottomY, 512, 512))
            {
                hOff++;
            }
            else if (isOlympus && colorAt((const unsigned char *)olympusCollisionBitmap, worldRightX + mChar.xVel, worldTopY, 512, 512) && colorAt((const unsigned char *)olympusCollisionBitmap, worldRightX + mChar.xVel, worldBottomY, 512, 512))
            {
                hOff++;
            }
        }
        // mChar.y = 105;
        // paralax in forest level
        if (hOff % 10 == 0)
        {
            hOff1++;
        }
        if (hOff % 30 == 0)
        {
            hOff2++;
        }
        mChar.direction = RIGHT;
        mChar.anim = WALK;
    }
    if (BUTTON_HELD(BUTTON_LEFT))
    {
        if (mChar.frameDelay % 2 == 0)
        {
            if (isForest)
            {
                hOff--;
            }
            else if (isRuins && colorAt((const unsigned char *)CollisionRuinsBitmap, worldLeftX - mChar.xVel, worldTopY, 512, 512) && colorAt((const unsigned char *)CollisionRuinsBitmap, worldLeftX - mChar.xVel, worldBottomY, 512, 512))
            {
                hOff--;
            }
            else if (isUnder && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldLeftX - mChar.xVel, worldTopY, 512, 512) && colorAt((const unsigned char *)CollisionUnderworldBitmap, worldLeftX - mChar.xVel, worldBottomY, 512, 512))
            {
                hOff--;
            }
            else if (isOlympus && colorAt((const unsigned char *)olympusCollisionBitmap, worldLeftX - mChar.xVel, worldTopY, 512, 512) && colorAt((const unsigned char *)olympusCollisionBitmap, worldLeftX - mChar.xVel, worldBottomY, 512, 512))
            {
                hOff--;
            }
        }
        // mChar.y = 105;
        if (hOff % 10 == 0)
        {
            hOff1--;
        }
        if (hOff % 30 == 0)
        {
            hOff2++;
        }
        mChar.direction = LEFT;
        mChar.anim = WALK;
    }
}
void fadeToBack(const unsigned char *colMap, int Palsize, int palOffset)
{
    // while(BG_PALETTE[palOffset] != RGB(0,0,0)){
    // for(int i = 0; i < Palsize; i++) {
    //     BG_PALETTE[i + palOffset]  = BG_PALETTE[i + palOffset]--;
    //     // if use this function must reupload pallete potentialy

    // }
    // }
}

void changeColor(int palRow)
{
    if (isFlashed)
        return;
    flashStart = palRow * 16;
    for (int i = 0; i < 16; i++)
    {
        push(&palStack, SPRITE_PAL[flashStart + i]); // save original
        if (i != 0)                                  // color 0 is transparent
        {
            SPRITE_PAL[flashStart + i] = RGB(29, 7, 13);
        }
    }
    isFlashed = 1;
}

void colorCool(int palRow)
{
    if (isFlashed)
        return;
    flashStart = palRow * 16;
    for (int i = 0; i < 16; i++)
    {
        push(&palStack, SPRITE_PAL[flashStart + i]); // save original
        if (i != 0)                                  // color 0 is transparent
        {
            SPRITE_PAL[flashStart + i] = RGB(12, 18, 28);
        }
    }
    isFlashed = 1;
}


void Colorback()
{
    if (!isFlashed)
        return;

    for (int i = 15; i >= 0; i--)
    {
        u16 c;
        pop(&palStack, &c);
        SPRITE_PAL[flashStart + i] = c;
    }
    isFlashed = 0;
}
// Handles one enemy touching the player.
// Attacking while touching: enemy loses health (once per swing).
int isSentinel(enemy *e)
{
    return e == &sent[0] || e == &sent[1] || e == &sent[2] || e == &sent[4];
}

void contact(enemy *e, int touching, int attacking, int attackHit)
{
    if (touching)
    {
        if (attacking)
        {
            //(*e).colTime = 0;
            (*e).attack = 1;

            if (attackHit)
            {
                playSoundA(hurt_data, hurt_length, 0);
                (*e).health--;

                if ((*e).health <= 0)
                {
                    (*e).active = 0;
                }
            }
        }
        {
            (*e).colTime++;
                int colLimit = isSentinel(e) ? 90 : 120;
            if ((*e).colTime > colLimit)
            {
                (*e).attack = 0;
                (*e).colTime = 0;

                lives -= isSentinel(e) ? 2 : 1;     

                playSoundA(hurt_data, hurt_length, 0);
                if (isRuins || isUnder || isOlympus) // <
                {
                    changeColor(5);
                }
                dameagetime = 0;
            }
        }
    }
    else
    {
        (*e).colTime = 0;
    }
}

void facePlayer(enemy *e, int pX, int pY, int pW, int pH)
{
    int xdif = ((*e).x + (*e).width / 2) - (pX + pW / 2);
    int ydif = ((*e).y + (*e).height / 2) - (pY + pH / 2);

    if (abs(xdif) > abs(ydif))
    {
        if (xdif > 0)
        {
            (*e).direction = LEFT; // enemy is right of the player
        }
        else
        {
            (*e).direction = RIGHT;
        }
    }
    else
    {
        if (ydif > 0)
        {
            (*e).direction = UP; // enemy is below the player
        }
        else
        {
            (*e).direction = DOWN;
        }
    }
}

int underTileX(enemy *e)
{
    int f = (*e).frame;
    if (f > 1)
    {
        f = 0;
    }

    if ((*e).direction == DOWN)
    {
        return underDown[f];
    }
    if ((*e).direction == UP)
    {
        return underUp[f];
    }
    return underSide[f];
}

int underFlip(enemy *e)
{
    return ((*e).direction == RIGHT);
}

// Wraiths and sentinels ignore the level collision map.
// Every other enemy that goes through chaseEnemy follows it.
int ignoresCollisionMap(enemy *e)
{
    return (e >= &wraith[0] && e <= &wraith[1]) ||
           (e >= &sent[0] && e <= &sent[3]);
}

// Chase the player (world coords)
void chaseEnemy(enemy *e, int pX, int pY, int pW, int pH, int range,
                int attacking, int attackHit)
{
    if (!(*e).active)
    {
        return;
    }

    int xdif = ((*e).x + (*e).width / 2) - (pX + pW / 2);
    int ydif = ((*e).y + (*e).height / 2) - (pY + pH / 2);
    int touching = collision(pX, pY, pW, pH,
                             (*e).x, (*e).y, (*e).width, (*e).height);

    // collision map for the current level (0 = no map, move freely)
    const unsigned char *colMap = 0;
    if (!ignoresCollisionMap(e))
    {
        if (isRuins)
        {
            colMap = (const unsigned char *)CollisionRuinsBitmap;
        }
        else if (isUnder)
        {
            colMap = (const unsigned char *)CollisionUnderworldBitmap;
        }
        else if (isOlympus)
        {
            colMap = (const unsigned char *)olympusCollisionBitmap;
        }
    }

    // enemy feet box in world coords, same format as the player's in mainMovement.
    // colorAt adds +4/+24 itself, so this box lands on the bottom 8 rows of a
    // 32 pixel tall sprite, with a 4 pixel margin on the left and right.
    int worldLeftX = (*e).x;
    int worldRightX = (*e).x + (*e).width - 8;
    int worldTopY = (*e).y;
    int worldBottomY = (*e).y + 7;

    if (xdif * xdif + ydif * ydif < range * range)
    {
        // Face the player.
        if (isUnder)
        {

            facePlayer(e, pX, pY, pW, pH);
        }
        else if (xdif > 4)
        {
            (*e).direction = 1;
        }
        else if (xdif < -4)
        {
            (*e).direction = 0;
        }

    
        if (enemyFreezeFrames == 0 && !touching && (*e).frameDelay % 2 == 0)
        {
            if (abs(xdif) > abs(ydif))
            {
                if (xdif > 0)
                {
                    // moving left
                    if (!colMap || (colorAt(colMap, worldLeftX - 1, worldTopY, 512, 512) && colorAt(colMap, worldLeftX - 1, worldBottomY, 512, 512)))
                    {
                        (*e).x--;
                    }
                }
                else
                {
                    // moving right
                    if (!colMap || (colorAt(colMap, worldRightX + 1, worldTopY, 512, 512) && colorAt(colMap, worldRightX + 1, worldBottomY, 512, 512)))
                    {
                        (*e).x++;
                    }
                }
            }
            else
            {
                if (ydif > 0)
                {
                    // moving up
                    if (!colMap || (colorAt(colMap, worldLeftX, worldTopY - 1, 512, 512) && colorAt(colMap, worldRightX, worldTopY - 1, 512, 512)))
                    {
                        (*e).y--;
                    }
                }
                else
                {
                    // moving down
                    if (!colMap || (colorAt(colMap, worldLeftX, worldBottomY + 1, 512, 512) && colorAt(colMap, worldRightX, worldBottomY + 1, 512, 512)))
                    {
                        (*e).y++;
                    }
                }
            }
        }

        (*e).frameDelay--;

        if ((*e).frameDelay <= 0)
        {
            (*e).frameDelay = 8;
            (*e).frame++;
        }

        if ((*e).frame > (isUnder ? 1 : 2))
        {
            (*e).frame = 0;
        }
    }
    else
    {
        (*e).frame = 0;
    }

    contact(e, touching, attacking, attackHit);
}

// e = eyes, l = leaves, a = acorn, oamBase = first of the three OAM slots.
void initAcorn(object *e, object *l, object *a, int oamBase)
{
    if (!(*e).active && !(*l).active && !(*a).active)
    {
        int x = rand() % 240 + hOff;
        (*e).x = x;
        (*l).x = x;
        (*a).x = x;

        (*e).y = 42;
        (*l).y = 49;
        (*a).y = 49;

        (*e).active = 1;
        (*e).frame = 0;
        (*e).frameDelay = 0;
        (*e).timer = 0;

        (*e).oam = oamBase;
        (*l).oam = oamBase + 1;
        (*a).oam = oamBase + 2;
    }
}

void initLight(object *sp, object *st, int oamBase)
{
    if (!(*sp).active && !(*st).active)
    {
        int x = rand() % 240 + hOff;
        int y = rand() % 160 + vOff;
        (*sp).x = x;
        (*st).x = x + 4;

        (*sp).y = y;
        (*st).y = y - 32;

        (*sp).active = 1;
        (*sp).frame = 0;
        (*sp).frameDelay = 0;
        (*sp).timer = 0;

        (*sp).oam = oamBase;
        (*st).oam = oamBase + 1;
    }
}

void lightStrike(object *sp, object *st)
{
    // spark animation
    if ((*sp).active)
    {
        (*sp).frameDelay++;
        (*sp).timer++;

        // Change sparjs frame every 30
        if ((*sp).frameDelay >= 60)
        {
            (*sp).frameDelay = 0;
            (*sp).frame = ((*sp).frame + 1) % 3;
        }

        // sparks stay for 240 updates, then stirle
        if ((*sp).timer >= 240)
        {
            (*sp).timer = 0;
            (*sp).active = 0;
            (*st).active = 1;
            (*st).frame = 0;
            (*st).frameDelay = 0;
            st->timer = 0;
        }
    }

    // strike animation
    if ((*st).active)
    {
        (*st).timer++;
        (*st).frameDelay++;

        // Change  frame every 20
        if ((*st).frameDelay >= 10)
        {
            (*st).frameDelay = 0;
            (*st).frame = ((*st).frame + 1) % 3;
        }

        //
        if (st->timer >= 60)
        {
            (*st).active = 0;
        }
        if(st->timer == 15){
            playSoundA(LS_data, LS_length, 0);
        }
         if (st->timer == 15 && 
                 collision(mChar.x, mChar.y, mChar.width, mChar.height,
                           (*st).x - hOff + 6, (*st).y - vOff, 12, 64))
        {
            lives--;
            playSoundA(hurt_data, hurt_length, 0);
            dameagetime = 0;
            changeColor(5);
        }
    }
}

void drawLight(object *e, object *l)
{
    if ((*e).active)
    {
        shadowOAM[(*e).oam].attr0 = ATTR0_Y((*e).y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[(*e).oam].attr1 = ATTR1_X((*e).x - hOff) | ATTR1_MEDIUM;
        shadowOAM[(*e).oam].attr2 = ATTR2_TILEID(16 + (4 * (*e).frame), 12) | ATTR2_PRIORITY(2) | ATTR2_PALROW(6);
    }
    if ((*l).active)
    {
        shadowOAM[(*l).oam].attr0 = ATTR0_Y((*l).y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_TALL;
        shadowOAM[(*l).oam].attr1 = ATTR1_X((*l).x - hOff) | ATTR1_LARGE;
        shadowOAM[(*l).oam].attr2 = ATTR2_TILEID(19 + ((*l).frame * 4), 16) | ATTR2_PRIORITY(2) | ATTR2_PALROW(6);
    }
}

// Advance one acorn drop by one update.
void acornFall(object *e, object *l, object *a)
{
    // Eyes animation
    if ((*e).active)
    {
        (*e).frameDelay++;
        (*e).timer++;

        // Change eyes frame every 30
        if ((*e).frameDelay >= 30)
        {
            (*e).frameDelay = 0;
            (*e).frame = ((*e).frame + 1) % 2;
        }

        // Eyes stay for 180 updates, then the leaves start falling
        if ((*e).timer >= 180)
        {
            (*e).timer = 0;
            (*e).active = 0;
            (*l).active = 1;
            (*l).frame = 0;
            (*l).frameDelay = 0;
        }
    }

    // Leaves animation
    if ((*l).active)
    {
        (*l).y += 2;
        (*l).frameDelay++;

        // Change leaf frame every 18 updates
        if ((*l).frameDelay >= 18)
        {
            (*l).frameDelay = 0;
            (*l).frame = ((*l).frame + 1) % 4;
        }

        // drop the acorn
        if ((*l).y >= 144)
        {
            (*l).active = 0;
            (*a).active = 1;
        }
    }

    // Acorn falls
    if ((*a).active)
    {
        (*a).y += 2;

        if ((*a).y >= 144)
        {
            (*a).active = 0;
        }
        else if (collision(mChar.x, mChar.y, mChar.width, mChar.height,
                           (*a).x - hOff, (*a).y - vOff, 8, 8))
        {
            lives--;
            playSoundA(hurt_data, hurt_length, 0);
            mChar.x -= 10;
            dameagetime = 0;
            changeColor(5);
            (*a).active = 0;
        }
    }
}

// Draw one acorn drop.
void drawAcorn(object *e, object *l, object *a)
{
    if ((*e).active)
    {
        shadowOAM[(*e).oam].attr0 = ATTR0_Y((*e).y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[(*e).oam].attr1 = ATTR1_X((*e).x - hOff) | ATTR1_TINY;
        shadowOAM[(*e).oam].attr2 = ATTR2_TILEID(26, 2 + (*e).frame) | ATTR2_PRIORITY(2) | ATTR2_PALROW(0);
    }
    if ((*l).active)
    {
        shadowOAM[(*l).oam].attr0 = ATTR0_Y((*l).y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[(*l).oam].attr1 = ATTR1_X((*l).x - hOff) | ATTR1_TINY;
        shadowOAM[(*l).oam].attr2 = ATTR2_TILEID(26, 13 + (*l).frame) | ATTR2_PRIORITY(2) | ATTR2_PALROW(1);
    }
    if ((*a).active)
    {
        shadowOAM[(*a).oam].attr0 = ATTR0_Y((*a).y - vOff) | ATTR0_REGULAR | ATTR0_4BPP | ATTR0_SQUARE;
        shadowOAM[(*a).oam].attr1 = ATTR1_X((*a).x - hOff) | ATTR1_TINY;
        shadowOAM[(*a).oam].attr2 = ATTR2_TILEID(25, 12) | ATTR2_PRIORITY(7) | ATTR2_PALROW(2);
    }
}

void launch(projectile *p, enemy *e)
{
    p->direction = e->direction;
    p->active = 1;
    (*p).timer = 0;
    p->x = e->x + e->width / 2;
    p->y = e->y + e->height / 2;
    e->projTime = 120;
}

void updateProj(projectile *p, int pX, int pY, int pW, int pH)
{
    if (!p->active)
    {
        return;
    }

    switch (p->direction)
    {
    case RIGHT:
        p->x += p->speed;
        break;
    case LEFT:
        p->x -= p->speed;
        break;
    case UP:
        p->y -= p->speed;
        break;
    case DOWN:
        p->y += p->speed;
        break;
    }

    p->timer++;
    if (p->timer > 60 || p->x < 0 || p->x > 512 || p->y < 0 || p->y > 512)
    {
        p->active = 0;
        return;
    }

    if (collision(pX, pY, pW, pH, p->x, p->y, p->width, p->height))
    {
        p->active = 0;
        lives--;
        playSoundA(hurt_data, hurt_length, 0);
        changeColor(5);
        dameagetime = 0;
    }
}

void drawText(u16 *map, int tileID[], int len, int x, int y)
{
    for (int i = 0; i < len; i++)
    {
        map[y * 16 + x] = TILEMAP_ENTRY_TILEID(tileID[i]);
    }
}

void drawString(int x, int y, const char *s)
{
    u16 *map = (u16 *)&SCREENBLOCK[textScreenblock];
    for (int i = 0; s[i] != '\0'; i++)
    {
        map[y * 32 + x + i] = (s[i] - 32) | (15 << 12);
    }
}

void clearText()
{
    u16 *map = (u16 *)&SCREENBLOCK[textScreenblock];
    for (int i = 0; i < 1024; i++)
    {
        map[i] = 0; // tile 0 is the blank space
    }
}

void setupInterrupts()
{

    REG_IME = 0;

    // TODO 1.0: Set correct bits in interrupt enable register
    REG_IE = IRQ_TIMER(0) | IRQ_TIMER(1) | IRQ_VBLANK;

    REG_DISPSTAT = DISPSTAT_VBLANK_IRQ;
    REG_INTERRUPT = &interruptHandler;

    REG_IME = 1;
}

void interruptHandler()
{

    REG_IME = 0;

    if (REG_IF & IRQ_TIMER(2))
    {

        // TODO 1.3: Handle second timer interrupt
        second = (second + 1) % 60;
    }

    if (REG_IF & IRQ_TIMER(3))
    {
        minute = (minute + 1) % 100;

        // TODO 1.4: Handle minute timer interrupt
    }

    if (REG_IF & IRQ_VBLANK)
    {

        // TODO 2.0: Handle soundA

        if (soundA.isPlaying)
        {
            soundA.vBlankCount++;
            if (soundA.vBlankCount >= soundA.durationInVBlanks)
            {
                if (soundA.looping)
                {
                    playSoundA(soundA.data, soundA.dataLength, soundA.looping);
                }
                else
                {
                    soundA.isPlaying = 0;
                    REG_TM2CNT = TIMER_OFF;
                    DMA[1].ctrl = 0;
                }
            }
        }

        // TODO 2.1: Handle soundB
        if (soundB.isPlaying)
        {
            soundB.vBlankCount++;
            if (soundB.vBlankCount >= soundB.durationInVBlanks)
            {
                if (soundB.looping)
                {
                    playSoundB(soundB.data, soundB.dataLength, soundB.looping);
                }
                else
                {
                    soundB.isPlaying = 0;
                    REG_TM3CNT = TIMER_OFF;
                    DMA[2].ctrl = 0;
                }
            }
        }
    }

    REG_IF = REG_IF;
    REG_IME = 1;
}