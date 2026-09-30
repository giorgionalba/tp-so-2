#ifndef PACMAN_INTERNAL_H
#define PACMAN_INTERNAL_H

#include <std_lib.h>


#define KEY_BACKSPACE '\b'
#define KEY_ESC       '\x1b'


#define DIR_RIGHT 0
#define DIR_LEFT  1
#define DIR_UP    2
#define DIR_DOWN  3


#define PACMAN_SPEED_DIVISOR 4
#define MIN_PIXEL_SPEED      1


#define MAP_ROWS   21
#define MAP_COLS   21
#define NUM_GHOSTS  3


#define FONT_CELL_H  16
#define BOARD_MARGIN  8


#define COLOR_BLACK        0x000000u
#define COLOR_WALL         0x2121DEu
#define COLOR_WALL_INNER   0x0000AAu
#define COLOR_PELLET       0xFFB8FFu
#define COLOR_PPELLET      0xFFFFFFu
#define COLOR_PACMAN_Y     0xFFFF00u
#define COLOR_GHOST_R      0xFF2020u
#define COLOR_GHOST_C      0x00FFFFu
#define COLOR_GHOST_P      0xFFAAFFu
#define COLOR_EYE_W        0xFFFFFFu
#define COLOR_EYE_B        0x2222FFu
#define COLOR_DOOR         0xFF88FFu
#define COLOR_GHOST_FRIGHT 0x2020CCu
#define COLOR_CHERRY_RED   0xFF3A3Au
#define COLOR_CHERRY_DARK  0xC01818u
#define COLOR_CHERRY_STEM  0x3A9B2Au


#define COLOR_MENU_BG       0x02020Au
#define COLOR_MENU_PANEL    0x050514u
#define COLOR_MENU_PANEL_D  0x000008u
#define COLOR_MENU_BLUE_D   0x001060u
#define COLOR_MENU_BLUE     0x008CFFu
#define COLOR_MENU_CYAN     0x3CCBFFu
#define COLOR_MENU_YELLOW   0xFFD91Au
#define COLOR_MENU_YELLOW_D 0xB76A00u
#define COLOR_MENU_ORANGE   0xFF8A00u
#define COLOR_MENU_PINK     0xFF66FFu
#define COLOR_MENU_PURPLE   0x9A20FFu
#define COLOR_MENU_RED      0xFF2020u
#define COLOR_MENU_MUTED    0xB8B8D8u


#define MENU_SELECT_1P     0
#define MENU_SELECT_EASY   1
#define MENU_SELECT_MEDIUM 2
#define MENU_SELECT_HARD   3
#define MENU_SELECT_2P     4


#define GHOST_FRIGHT_TICKS 126
#define GHOST_FRIGHT_FLASH  27
#define GHOST_EAT_SCORE    200


#define CHERRY_SCORE_THRESHOLD 700
#define CHERRY_POINTS          100
#define CHERRY_ROW             13
#define CHERRY_COL             10
#define CHERRY_UNIT             3


#define DIFFICULTY_EASY   0
#define DIFFICULTY_MEDIUM 1
#define DIFFICULTY_HARD   2


#define MOUTH_FRAMES 4


#define GLYPH_BASE  '!'
#define GLYPH_RANGE 128



typedef struct { int row; int col; } GridPos;

typedef struct {
    GridPos  pos;
    int      px;
    int      py;
    uint32_t color;
    int      dir;
    int      nextDir;
} Actor;

typedef enum { GAME_RESULT_MENU = 0, GAME_RESULT_QUIT = 1 } GameResult;

typedef struct {
    int      mode;
    uint64_t score;
    uint64_t highScore;
    int      lives;
    int      frightenedTicks;
    Actor    pacman;
    Actor    ghosts[NUM_GHOSTS];
    int      ghostExitedHouse[NUM_GHOSTS];
} GameState;

typedef struct { char ch; uint8_t rows[5]; } SmallGlyph;



extern GameState gState;
extern uint64_t  gOffsetX;
extern uint64_t  gOffsetY;
extern uint64_t  gCellSize;
extern char      GAME_MAP[MAP_ROWS][MAP_COLS + 1];
extern int       gPelletsRemaining;
extern uint64_t  gLastRenderedScore;
extern uint64_t  gPacmanRX;
extern uint64_t  gPacmanRY;
extern uint64_t  gGhostRX[NUM_GHOSTS];
extern uint64_t  gGhostRY[NUM_GHOSTS];
extern int       gNeedFullRedraw;
extern int       gDifficulty;
extern uint64_t  gHighScore;
extern int       gCherryVisible;
extern int       gCherryEaten;
extern int       mouthFrame;
extern int       gMouthDir;

// pacman.c 
GameResult waitFinalScreenInput(int savedMode, int restartWithEnter, int restartWithR, int hasDeathDelay);

// pacmanLogic.c
unsigned char lowerKey(unsigned char c);
uint64_t      cellToPixelX(int col);
uint64_t      cellToPixelY(int row);
void          syncActorPixelsFromGrid(void);
int           handleGhostCollisions(void);
void          updatePacman(void);
void          updateGhosts(int speed);
int           eatPelletIfNeeded(void);
void          initGameState(int mode);
void          resetPositions(void);
int           getPacmanSpeed(void);
int           getGhostPixelSpeed(int pacmanSpeed);
void          setActorNextDirFromKey(Actor *a, unsigned char c, unsigned char up, unsigned char left, unsigned char down, unsigned char right);
void          updateHighScore(void);

// pacmanGraphics.c 
void       drawGameScreen(void);
void       renderPixelFrame(void);
void       drawScoresGraphical(void);
GameResult showWinScreen(void);
GameResult showGameOverScreen(void);
void       fillCircle(uint64_t cx, uint64_t cy, uint64_t r, uint32_t color);
void       drawPacmanMouth(uint64_t cx, uint64_t cy, uint64_t r, int dir);
void       drawCenteredSmallText(uint64_t centerX, uint64_t y, const char *s, uint32_t color, uint64_t scale);
void       drawCherryCell(uint64_t x, uint64_t y);

// pacmanMenu.c 
void          printPacmanMenu(void);
unsigned char readMenuOption(void);

#endif 
