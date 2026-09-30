#include <pacman.h>
#include <pacman_internal.h>
#include <music.h>


GameState gState;
uint64_t  gOffsetX          = 0;
uint64_t  gOffsetY          = 0;
uint64_t  gCellSize         = 0;
char      GAME_MAP[MAP_ROWS][MAP_COLS + 1];
int       gPelletsRemaining  = 0;
uint64_t  gLastRenderedScore = (uint64_t)-1;
uint64_t  gPacmanRX          = 0;
uint64_t  gPacmanRY          = 0;
uint64_t  gGhostRX[NUM_GHOSTS];
uint64_t  gGhostRY[NUM_GHOSTS];
int       gNeedFullRedraw    = 1;
int       gDifficulty        = DIFFICULTY_MEDIUM;
uint64_t  gHighScore         = 0;
int       gCherryVisible     = 0;
int       gCherryEaten       = 0;
int       mouthFrame         = 0;
int       gMouthDir          = 1;


static GameResult runGameLoop(void);

GameResult waitFinalScreenInput(int savedMode, int restartWithEnter, int restartWithR, int hasDeathDelay) {
    uint64_t startTick   = getTicks();
    int      soundStopped = !hasDeathDelay;
    while (1) {
        unsigned char c = 0;
        if (peekChar(&c) == 0) c = 0;
        if (!soundStopped && getTicks() - startTick >= 12) {
            music_stop(); soundStopped = 1;
        } else {
            music_update();
        }
        if (c == KEY_BACKSPACE || c == KEY_ESC) { music_stop(); return GAME_RESULT_MENU; }
        if (c == 'q' || c == 'Q')               { music_stop(); return GAME_RESULT_QUIT; }
        if ((restartWithEnter && (c == '\n' || c == '\r')) ||
            (restartWithR && (c == 'r' || c == 'R'))) {
            music_stop();
            initGameState(savedMode);
            drawGameScreen();
            return runGameLoop();
        }
    }
}

static GameResult runGameLoop(void) {
    uint64_t lastTick = getTicks();
    int respawning = 0;

    music_start();
    renderPixelFrame();

    while (1) {
        unsigned char c = 0;
        if (peekChar(&c) > 0) {
            if (c == KEY_BACKSPACE || c == KEY_ESC) { music_stop(); return GAME_RESULT_MENU; }
            if (c == 'q' || c == 'Q')               { music_stop(); return GAME_RESULT_QUIT; }
            setActorNextDirFromKey(&gState.pacman, c, 'w', 'a', 's', 'd');
            if (gState.mode == 2)
                setActorNextDirFromKey(&gState.ghosts[0], c, 'i', 'j', 'k', 'l');
        }

        music_update();
        if (respawning && music_is_stopped()) { respawning = 0; music_start(); }

        uint64_t now = getTicks();
        if (now == lastTick) {
            mouthFrame += gMouthDir;
            if (mouthFrame >= MOUTH_FRAMES) { mouthFrame = MOUTH_FRAMES - 1; gMouthDir = -1; }
            if (mouthFrame <= 0)            { mouthFrame = 0;                gMouthDir =  1; }
            continue;
        }

        lastTick = now;

        int pacmanSpeed = getPacmanSpeed();
        updatePacman();
        updateGhosts(getGhostPixelSpeed(pacmanSpeed));
        eatPelletIfNeeded();

        if (gPelletsRemaining == 0) { music_stop(); return showWinScreen(); }

        if (handleGhostCollisions()) {
            gState.lives--;
            if (gState.lives <= 0) { music_play_death(); return showGameOverScreen(); }
            music_play_death();
            respawning = 1;
            resetPositions();
            drawGameScreen();
            lastTick = getTicks();
            continue;
        }

        if (gState.frightenedTicks > 0) gState.frightenedTicks--;

        if (gState.score != gLastRenderedScore) {
            gLastRenderedScore = gState.score;
            drawScoresGraphical();
        }

        renderPixelFrame();
    }
}

static GameResult startGame(int mode) {
    initGameState(mode);
    drawGameScreen();
    return runGameLoop();
}

static int handleMenuOption(unsigned char option) {
    if (option == '1' || option == '2') {
        music_stop();
        GameResult r = startGame(option == '1' ? 1 : 2);
        if (r == GAME_RESULT_QUIT) return 0;
        music_start_menu();
        return 1;
    }
    if (option == 'e') { gDifficulty = DIFFICULTY_EASY;   return 1; }
    if (option == 'm') { gDifficulty = DIFFICULTY_MEDIUM; return 1; }
    if (option == 'h') { gDifficulty = DIFFICULTY_HARD;   return 1; }
    return 0;
}

static void restoreShellAfterPacman(void) { clearShell(); }

void pacman(void) {
    music_start_menu();
    while (1) {
        printPacmanMenu();
        if (!handleMenuOption(readMenuOption())) break;
    }
    music_stop();
    restoreShellAfterPacman();
}
