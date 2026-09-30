#include <pacman_internal.h>

static const int GHOST_SPEED_BY_DIFF[3]        = {  35,  65, 100 };
static const int GHOST_SPEED_FRIGHT_BY_DIFF[3] = {  20,  35,  55 };
static const int GHOST_WANDER_BY_DIFF[3]       = {  50,  35,  10 };
static const int GHOST_ALT_BY_DIFF[3]          = {  30,  20,   5 };

static const char BASE_MAP[MAP_ROWS][MAP_COLS + 1] = {
    "#####################",
    "#.........#.........#",
    "#.###.###.#.###.###.#",
    "#o#.....#.#.#.....#o#",
    "#.#.###.#.#.#.###.#.#",
    "#...................#",
    "#.###.#.#####.#.###.#",
    "#.....#...#...#.....#",
    "#####.###.#.###.#####",
    "    #.#       #.#    ",
    "#####.# ##-## #.#####",
    "     .  #   #  .     ",
    "#####.# ##### #.#####",
    "    #.#       #.#    ",
    "#####.#.#####.#.#####",
    "#.....#...#...#.....#",
    "#.###.#.#####.#.###.#",
    "#o..#...........#..o#",
    "###.#.###.#.###.#.###",
    "#.........#.........#",
    "#####################"
};

static const int GHOST_EXIT_DELAYS[NUM_GHOSTS] = { 0, 40, 80 };
static int gGhostExitDelay[NUM_GHOSTS];

static const int DIR_DX[4]       = {  1, -1,  0, 0 };
static const int DIR_DY[4]       = {  0,  0, -1, 1 };
static const int DIR_OPPOSITE[4] = { DIR_LEFT, DIR_RIGHT, DIR_DOWN, DIR_UP };

static const GridPos PACMAN_SPAWN = {17, 10};

static const GridPos GHOST_SPAWNS[NUM_GHOSTS] = {
    {10, 10},
    {11,  9},
    {11, 11}
};

static const uint32_t GHOST_COLORS[NUM_GHOSTS] = {
    COLOR_GHOST_R,
    COLOR_GHOST_C,
    COLOR_GHOST_P
};

static int absInt(int x) { return x < 0 ? -x : x; }

int cellSizeInt(void) {
    if (gCellSize == 0) return 1;
    if (gCellSize > 1000000) return 1000000;
    return (int)gCellSize;
}

unsigned char lowerKey(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static uint64_t nextGhostRandom(void) {
    static uint64_t state = 0;
    if (state == 0) { state = getTicks() | 1u; if (state == 0) state = 1; }
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static int randomRange(int max) {
    if (max <= 0) return 0;
    return (int)(nextGhostRandom() % (uint64_t)max);
}

static int dirDx(int dir) { return (dir >= 0 && dir < 4) ? DIR_DX[dir] : 0; }
static int dirDy(int dir) { return (dir >= 0 && dir < 4) ? DIR_DY[dir] : 0; }
static int oppositeDir(int dir) { return (dir >= 0 && dir < 4) ? DIR_OPPOSITE[dir] : -1; }

static int isWallCell(int row, int col) {
    if (row < 0 || row >= MAP_ROWS || col < 0 || col >= MAP_COLS) return 1;
    return GAME_MAP[row][col] == '#';
}

static int isGhostHouseCell(int row, int col) {
    if (row == 10 && col == 10) return 1;
    if (row == 11 && col >= 9 && col <= 11) return 1;
    return 0;
}

static int isCollectible(char cell) { return cell == '.' || cell == 'o'; }

static void updateActorCellFromPixels(Actor *a) {
    int cell = cellSizeInt();
    int col = (a->px + cell / 2) / cell;
    int row = (a->py + cell / 2) / cell;
    if (col < 0) col = 0;
    if (col >= MAP_COLS) col = MAP_COLS - 1;
    if (row < 0) row = 0;
    if (row >= MAP_ROWS) row = MAP_ROWS - 1;
    a->pos.row = row;
    a->pos.col = col;
}

void syncActorPixelsFromGrid(void) {
    int cell = cellSizeInt();
    gState.pacman.px = gState.pacman.pos.col * cell;
    gState.pacman.py = gState.pacman.pos.row * cell;
    updateActorCellFromPixels(&gState.pacman);
    for (int i = 0; i < NUM_GHOSTS; i++) {
        gState.ghosts[i].px = gState.ghosts[i].pos.col * cell;
        gState.ghosts[i].py = gState.ghosts[i].pos.row * cell;
        updateActorCellFromPixels(&gState.ghosts[i]);
    }
    gPacmanRX = gOffsetX + (uint64_t)gState.pacman.px;
    gPacmanRY = gOffsetY + (uint64_t)gState.pacman.py;
    for (int i = 0; i < NUM_GHOSTS; i++) {
        gGhostRX[i] = gOffsetX + (uint64_t)gState.ghosts[i].px;
        gGhostRY[i] = gOffsetY + (uint64_t)gState.ghosts[i].py;
    }
}

static int actorIsGridAligned(const Actor *a) {
    int cell = cellSizeInt();
    if (cell <= 0) return 1;
    return (a->px % cell) == 0 && (a->py % cell) == 0;
}

static int actorsPixelCollide(const Actor *a, const Actor *b) {
    int cell = cellSizeInt();
    int ax = a->px + cell / 2, ay = a->py + cell / 2;
    int bx = b->px + cell / 2, by = b->py + cell / 2;
    int limit = cell / 2;
    if (limit < 2) limit = 2;
    return absInt(ax - bx) <= limit && absInt(ay - by) <= limit;
}

static void resetPacmanPosition(void) {
    gState.pacman.pos     = PACMAN_SPAWN;
    gState.pacman.color   = COLOR_PACMAN_Y;
    gState.pacman.dir     = DIR_RIGHT;
    gState.pacman.nextDir = DIR_RIGHT;
}

static void resetGhostPosition(int idx) {
    if (idx < 0 || idx >= NUM_GHOSTS) return;
    gState.ghosts[idx].pos     = GHOST_SPAWNS[idx];
    gState.ghosts[idx].color   = GHOST_COLORS[idx];
    gState.ghosts[idx].dir     = DIR_UP;
    gState.ghosts[idx].nextDir = DIR_UP;
    gState.ghostExitedHouse[idx] = !isGhostHouseCell(GHOST_SPAWNS[idx].row, GHOST_SPAWNS[idx].col);
    if (gCellSize > 0) {
        gState.ghosts[idx].px = GHOST_SPAWNS[idx].col * cellSizeInt();
        gState.ghosts[idx].py = GHOST_SPAWNS[idx].row * cellSizeInt();
    }
}

static void resetAllActorPositions(void) {
    resetPacmanPosition();
    for (int i = 0; i < NUM_GHOSTS; i++)
        resetGhostPosition(i);
    gNeedFullRedraw = 1;
    if (gCellSize > 0)
        syncActorPixelsFromGrid();
}

static void resetGhostByIndex(int idx) {
    if (idx < 0 || idx >= NUM_GHOSTS) return;
    gState.ghosts[idx].pos     = GHOST_SPAWNS[idx];
    gState.ghosts[idx].px      = GHOST_SPAWNS[idx].col * cellSizeInt();
    gState.ghosts[idx].py      = GHOST_SPAWNS[idx].row * cellSizeInt();
    gState.ghosts[idx].dir     = DIR_UP;
    gState.ghosts[idx].nextDir = DIR_UP;
    gState.ghostExitedHouse[idx] = 0;
    gGhostExitDelay[idx] = GHOST_EXIT_DELAYS[idx];
}

uint64_t cellToPixelX(int col) { return gOffsetX + (uint64_t)col * gCellSize; }
uint64_t cellToPixelY(int row) { return gOffsetY + (uint64_t)row * gCellSize; }

static void copyBaseMapToGameMap(void) {
    for (int r = 0; r < MAP_ROWS; r++) {
        for (int c = 0; c < MAP_COLS; c++)
            GAME_MAP[r][c] = BASE_MAP[r][c];
        GAME_MAP[r][MAP_COLS] = '\0';
    }
}

static int countRemainingPellets(void) {
    int cnt = 0;
    for (int r = 0; r < MAP_ROWS; r++)
        for (int c = 0; c < MAP_COLS; c++)
            if (isCollectible(GAME_MAP[r][c])) cnt++;
    return cnt;
}

void updateHighScore(void) {
    if (gState.score > gState.highScore) {
        gState.highScore = gState.score;
        gHighScore = gState.score;
    }
}

static void updateCherryState(void) {
    if (gCherryEaten) return;
    if (gState.score >= CHERRY_SCORE_THRESHOLD && !gCherryVisible) {
        gCherryVisible = 1;
        GAME_MAP[CHERRY_ROW][CHERRY_COL] = 'c';
        drawCherryCell(cellToPixelX(CHERRY_COL), cellToPixelY(CHERRY_ROW));
    }
}

static void clearInitialPacmanCell(void) {
    int r = gState.pacman.pos.row, c = gState.pacman.pos.col;
    if (isCollectible(GAME_MAP[r][c])) {
        GAME_MAP[r][c] = ' ';
        if (gPelletsRemaining > 0) gPelletsRemaining--;
    }
}

int eatPelletIfNeeded(void) {
    int r = gState.pacman.pos.row, c = gState.pacman.pos.col;
    if (r < 0 || r >= MAP_ROWS || c < 0 || c >= MAP_COLS) return 0;
    char cell = GAME_MAP[r][c];
    if (cell == 'c') {
        gState.score += CHERRY_POINTS;
        gCherryVisible = 0;
        gCherryEaten = 1;
    } else if (isCollectible(cell)) {
        gState.score += (cell == 'o') ? 50 : 10;
        if (cell == 'o') gState.frightenedTicks = GHOST_FRIGHT_TICKS;
        if (gPelletsRemaining > 0) gPelletsRemaining--;

    } else return 0;

    GAME_MAP[r][c] = ' ';
    updateHighScore();
    updateCherryState();
    return 1;
}

static void cellAheadFromActor(const Actor *a, int dir, int *row, int *col) {
    int cell = cellSizeInt();
    *row = a->py / cell + dirDy(dir);
    *col = a->px / cell + dirDx(dir);
}

static int actorCanEnterCell(int row, int col, int isPacman, int ghostIdx) {
    if (row < 0 || row >= MAP_ROWS) return 0;
    int realCol = col;
    if (col < 0) {
        if (GAME_MAP[row][0] == '#' || GAME_MAP[row][MAP_COLS - 1] == '#') return 0;
        realCol = MAP_COLS - 1;
    } else if (col >= MAP_COLS) {
        if (GAME_MAP[row][0] == '#' || GAME_MAP[row][MAP_COLS - 1] == '#') return 0;
        realCol = 0;
    }
    if (GAME_MAP[row][realCol] == '#') return 0;
    if (isPacman && isGhostHouseCell(row, realCol)) return 0;
    if (!isPacman && ghostIdx >= 0 && gState.ghostExitedHouse[ghostIdx] && isGhostHouseCell(row, realCol)) return 0;
    return 1;
}

static int tryTurnActor(Actor *a, int isPacman, int ghostIdx) {
    if (a->nextDir == a->dir) return 1;
    if (a->nextDir == oppositeDir(a->dir)) { a->dir = a->nextDir; return 1; }
    if (!actorIsGridAligned(a)) return 1;
    int nr, nc;
    cellAheadFromActor(a, a->nextDir, &nr, &nc);
    if (actorCanEnterCell(nr, nc, isPacman, ghostIdx)) { a->dir = a->nextDir; return 1; }
    return 0;
}

static int moveActorPixels(Actor *a, int speed, int isPacman, int ghostIdx) {
    int cell = cellSizeInt();
    if (speed < MIN_PIXEL_SPEED) speed = MIN_PIXEL_SPEED;
    updateActorCellFromPixels(a);
    tryTurnActor(a, isPacman, ghostIdx);
    int dx = dirDx(a->dir), dy = dirDy(a->dir);
    if (dx == 0 && dy == 0) return 0;
    if (actorIsGridAligned(a)) {
        int row = a->py / cell, col = a->px / cell;
        if (a->dir == DIR_LEFT && col == 0 && actorCanEnterCell(row, -1, isPacman, ghostIdx)) {
            a->px = (MAP_COLS - 1) * cell; updateActorCellFromPixels(a); return 1;
        }
        if (a->dir == DIR_RIGHT && col == MAP_COLS - 1 && actorCanEnterCell(row, MAP_COLS, isPacman, ghostIdx)) {
            a->px = 0; updateActorCellFromPixels(a); return 1;
        }
        int nr, nc;
        cellAheadFromActor(a, a->dir, &nr, &nc);
        if (!actorCanEnterCell(nr, nc, isPacman, ghostIdx)) return 0;
    }
    int pos    = (dx != 0) ? a->px : a->py;
    int moving = (dx != 0) ? dx    : dy;
    int offset = pos % cell;
    int distToBoundary = (moving > 0) ? (cell - offset) : (offset ? offset : cell);
    int step = speed < distToBoundary ? speed : distToBoundary;
    a->px += dx * step;
    a->py += dy * step;
    updateActorCellFromPixels(a);
    if (!isPacman && ghostIdx >= 0 && !isGhostHouseCell(a->pos.row, a->pos.col))
        gState.ghostExitedHouse[ghostIdx] = 1;
    return 1;
}

static void nextPosition(int row, int col, int dir, int *nr, int *nc) {
    *nr = row + dirDy(dir);
    *nc = col + dirDx(dir);
    if (*nc < 0 && GAME_MAP[row][0] != '#' && GAME_MAP[row][MAP_COLS - 1] != '#')
        *nc = MAP_COLS - 1;
    else if (*nc >= MAP_COLS && GAME_MAP[row][0] != '#' && GAME_MAP[row][MAP_COLS - 1] != '#')
        *nc = 0;
}

static int decideGhostDirAI(int idx) {
    Actor *g = &gState.ghosts[idx];
    int row = g->pos.row, col = g->pos.col;
    int pr = gState.pacman.pos.row, pc = gState.pacman.pos.col;
    int back = oppositeDir(g->dir);
    int frightened = gState.frightenedTicks > 0;
    int targetRow = pr, targetCol = pc;
    int exited = gState.ghostExitedHouse[idx];

    static const int dirs[4] = {DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT};

    if (!frightened && randomRange(100) < GHOST_WANDER_BY_DIFF[gDifficulty]) {
        targetRow += randomRange(3) - 1;
        targetCol += randomRange(3) - 1;
        if (targetRow < 0) targetRow = 0;
        if (targetRow >= MAP_ROWS) targetRow = MAP_ROWS - 1;
        if (targetCol < 0) targetCol = 0;
        if (targetCol >= MAP_COLS) targetCol = MAP_COLS - 1;
    }

    int validDir[4], nextRow[4], nextCol[4];
    int bestDir = -1, bestDist = -1, backDir = -1, backDist = -1;
    for (int i = 0; i < 4; i++) {
        int d = dirs[i];
        int nr, nc;
        nextPosition(row, col, d, &nr, &nc);
        nextRow[i] = nr; nextCol[i] = nc;
        validDir[i] = !isWallCell(nr, nc) && !(exited && isGhostHouseCell(nr, nc));
        if (!validDir[i]) continue;
        int dr = nr - targetRow; if (dr < 0) dr = -dr;
        int dc = nc - targetCol; if (dc < 0) dc = -dc;
        int dist = dr + dc;
        if (d == back) {
            if (backDir == -1 || (frightened ? dist > backDist : dist < backDist)) { backDir = d; backDist = dist; }
            continue;
        }
        if (bestDir == -1 || (frightened ? dist > bestDist : dist < bestDist)) { bestDir = d; bestDist = dist; }
    }

    if (!frightened && bestDir != -1 && randomRange(100) < GHOST_ALT_BY_DIFF[gDifficulty]) {
        int altDir = -1, altDist = -1;
        for (int i = 0; i < 4; i++) {
            int d = dirs[i];
            if (d == back || !validDir[i]) continue;
            int dr = nextRow[i] - pr; if (dr < 0) dr = -dr;
            int dc = nextCol[i] - pc; if (dc < 0) dc = -dc;
            int dist = dr + dc;
            if (d != bestDir && (altDir == -1 || dist < altDist || (dist == altDist && randomRange(2) == 0))) {
                altDir = d; altDist = dist;
            }
        }
        if (altDir != -1) bestDir = altDir;
    }

    if (bestDir == -1) bestDir = backDir;
    if (bestDir == -1) bestDir = g->dir;
    return bestDir;
}

static void updateGhostAI(int idx, int speed) {
    Actor *g = &gState.ghosts[idx];
    if (!gState.ghostExitedHouse[idx] && gGhostExitDelay[idx] > 0) {
        gGhostExitDelay[idx]--;
        if (g->dir != DIR_LEFT && g->dir != DIR_RIGHT)
            g->dir = DIR_LEFT;
        if (actorIsGridAligned(g)) {
            int nc = g->pos.col + dirDx(g->dir);
            if (nc < 0 || nc >= MAP_COLS || GAME_MAP[g->pos.row][nc] == '#')
                g->dir = (g->dir == DIR_LEFT) ? DIR_RIGHT : DIR_LEFT;
        }
        g->nextDir = g->dir;
        moveActorPixels(g, speed, 0, idx);
        return;
    }
    if (actorIsGridAligned(g)) {
        int bestDir = decideGhostDirAI(idx);
        if (bestDir != -1) { g->nextDir = bestDir; g->dir = bestDir; }
    }
    moveActorPixels(g, speed, 0, idx);
}

int getPacmanSpeed(void) {
    int s = cellSizeInt() / PACMAN_SPEED_DIVISOR;
    return s < MIN_PIXEL_SPEED ? MIN_PIXEL_SPEED : s;
}

int getGhostPixelSpeed(int pacmanSpeed) {
    int pct = gState.frightenedTicks > 0
            ? GHOST_SPEED_FRIGHT_BY_DIFF[gDifficulty]
            : GHOST_SPEED_BY_DIFF[gDifficulty];
    int s = (pacmanSpeed * pct + 99) / 100;
    return s < MIN_PIXEL_SPEED ? MIN_PIXEL_SPEED : s;
}

void updatePacman(void) {
    moveActorPixels(&gState.pacman, getPacmanSpeed(), 1, -1);
}

static void updateP2Ghost(int speed) {
    moveActorPixels(&gState.ghosts[0], speed, 0, 0);
}

void updateGhosts(int speed) {
    if (gState.mode == 2) {
        updateP2Ghost(speed);
        for (int i = 1; i < NUM_GHOSTS; i++) updateGhostAI(i, speed);
    } else {
        for (int i = 0; i < NUM_GHOSTS; i++) updateGhostAI(i, speed);
    }
}

int handleGhostCollisions(void) {
    int normalHit = 0;
    for (int i = 0; i < NUM_GHOSTS; i++) {
        if (!actorsPixelCollide(&gState.pacman, &gState.ghosts[i])) continue;
        if (gState.frightenedTicks > 0) {
            gState.score += GHOST_EAT_SCORE;
            updateHighScore();
            updateCherryState();
            resetGhostByIndex(i);
        } else {
            normalHit = 1;
        }
    }
    return normalHit;
}

void initGameState(int mode) {
    gState.mode            = mode;
    gState.score           = 0;
    gState.highScore       = gHighScore;
    gState.lives           = 3;
    gState.frightenedTicks = 0;
    gLastRenderedScore     = (uint64_t)-1;
    gCherryVisible         = 0;
    gCherryEaten           = 0;
    for (int i = 0; i < NUM_GHOSTS; i++)
        gGhostExitDelay[i] = GHOST_EXIT_DELAYS[i];
    copyBaseMapToGameMap();
    gPelletsRemaining = countRemainingPellets();
    resetAllActorPositions();
    clearInitialPacmanCell();
}

void resetPositions(void) {
    gState.frightenedTicks = 0;
    for (int i = 0; i < NUM_GHOSTS; i++)
        gGhostExitDelay[i] = GHOST_EXIT_DELAYS[i];
    resetAllActorPositions();
}

void setActorNextDirFromKey(Actor *a, unsigned char c,
                             unsigned char up, unsigned char left,
                             unsigned char down, unsigned char right) {
    c = lowerKey(c);
    if      (c == up)    a->nextDir = DIR_UP;
    else if (c == left)  a->nextDir = DIR_LEFT;
    else if (c == down)  a->nextDir = DIR_DOWN;
    else if (c == right) a->nextDir = DIR_RIGHT;
}
