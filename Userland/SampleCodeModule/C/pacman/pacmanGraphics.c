#include <pacman_internal.h>
#include <music.h>

static const int DIGIT_SEGMENTS[10] = {
    1<<0 | 1<<1 | 1<<2 | 1<<4 | 1<<5 | 1<<6,
    1<<2 | 1<<5,
    1<<0 | 1<<2 | 1<<3 | 1<<4 | 1<<6,
    1<<0 | 1<<2 | 1<<3 | 1<<5 | 1<<6,
    1<<1 | 1<<2 | 1<<3 | 1<<5,
    1<<0 | 1<<1 | 1<<3 | 1<<5 | 1<<6,
    1<<0 | 1<<1 | 1<<3 | 1<<4 | 1<<5 | 1<<6,
    1<<0 | 1<<2 | 1<<5,
    1<<0 | 1<<1 | 1<<2 | 1<<3 | 1<<4 | 1<<5 | 1<<6,
    1<<0 | 1<<1 | 1<<2 | 1<<3 | 1<<5 | 1<<6
};

static const SmallGlyph SMALL_FONT[] = {
    {'A', {0b010, 0b101, 0b111, 0b101, 0b101}},
    {'B', {0b110, 0b101, 0b110, 0b101, 0b110}},
    {'C', {0b011, 0b100, 0b100, 0b100, 0b011}},
    {'D', {0b110, 0b101, 0b101, 0b101, 0b110}},
    {'E', {0b111, 0b100, 0b110, 0b100, 0b111}},
    {'F', {0b111, 0b100, 0b110, 0b100, 0b100}},
    {'G', {0b011, 0b100, 0b111, 0b101, 0b011}},
    {'H', {0b101, 0b101, 0b111, 0b101, 0b101}},
    {'I', {0b111, 0b010, 0b010, 0b010, 0b111}},
    {'L', {0b100, 0b100, 0b100, 0b100, 0b111}},
    {'M', {0b101, 0b111, 0b101, 0b101, 0b101}},
    {'N', {0b101, 0b111, 0b111, 0b101, 0b101}},
    {'O', {0b111, 0b101, 0b101, 0b101, 0b111}},
    {'P', {0b110, 0b101, 0b110, 0b100, 0b100}},
    {'R', {0b110, 0b101, 0b110, 0b101, 0b101}},
    {'S', {0b011, 0b100, 0b010, 0b001, 0b110}},
    {'T', {0b111, 0b010, 0b010, 0b010, 0b010}},
    {'U', {0b101, 0b101, 0b101, 0b101, 0b111}},
    {'V', {0b101, 0b101, 0b101, 0b101, 0b010}},
    {'W', {0b101, 0b101, 0b111, 0b111, 0b101}},
    {'X', {0b101, 0b101, 0b010, 0b101, 0b101}},
    {'Y', {0b101, 0b101, 0b010, 0b010, 0b010}},
    {'1', {0b010, 0b110, 0b010, 0b010, 0b111}},
    {'2', {0b110, 0b001, 0b010, 0b100, 0b111}},
    {'!', {0b010, 0b010, 0b010, 0b000, 0b010}}
};

static const uint8_t *gGlyphTable[GLYPH_RANGE];
static int            gGlyphTableBuilt = 0;

static void buildGlyphTable(void) {
    for (uint64_t i = 0; i < sizeof(SMALL_FONT) / sizeof(SMALL_FONT[0]); i++) {
        unsigned char c = (unsigned char)SMALL_FONT[i].ch;
        if (c >= GLYPH_BASE && c < GLYPH_BASE + GLYPH_RANGE)
            gGlyphTable[c - GLYPH_BASE] = SMALL_FONT[i].rows;
    }
    gGlyphTableBuilt = 1;
}

static const uint8_t *findGlyph(char ch) {
    if (!gGlyphTableBuilt) buildGlyphTable();
    unsigned char uch = (unsigned char)ch;
    if (uch < GLYPH_BASE || uch >= GLYPH_BASE + GLYPH_RANGE) return 0;
    return gGlyphTable[uch - GLYPH_BASE];
}

void fillCircle(uint64_t cx, uint64_t cy, uint64_t r, uint32_t color) {
    int64_t dx  = (int64_t)r;
    int64_t err = 0;
    for (int64_t dy = 0; dy <= (int64_t)r; dy++) {
        if (dy > 0) {
            err -= 2 * dy - 1;
            while (err < 0 && dx > 0) { err += 2 * dx - 1; dx--; }
        }
        uint64_t x0 = cx > (uint64_t)dx ? cx - (uint64_t)dx : 0;
        uint64_t w  = (uint64_t)(2 * dx + 1);
        if (cy >= (uint64_t)dy) drawRect(x0, cy - (uint64_t)dy, w, 1, color);
        if (dy > 0)              drawRect(x0, cy + (uint64_t)dy, w, 1, color);
    }
}

static void drawSmallChar(uint64_t px, uint64_t py, char ch, uint32_t color, uint64_t scale) {
    const uint8_t *g = findGlyph(ch);
    if (!g) return;
    for (int row = 0; row < 5; row++) {
        uint8_t bits = g[row];
        uint64_t rowY = py + (uint64_t)row * scale;
        for (int col = 0; col < 3; col++) {
            if (bits & (1 << (2 - col)))
                drawRect(px + (uint64_t)col * scale, rowY, scale, scale, color);
        }
    }
}

void drawSmallText(uint64_t px, uint64_t py, const char *s, uint32_t color, uint64_t scale) {
    uint64_t x = px;
    while (*s) {
        drawSmallChar(x, py, *s, color, scale);
        x += 4 * scale;
        s++;
    }
}

static uint64_t menuTextWidth(const char *s, uint64_t scale) {
    uint64_t n = 0;
    while (s && *s) { n++; s++; }
    return n * 4 * scale;
}

void drawCenteredSmallText(uint64_t centerX, uint64_t y, const char *s, uint32_t color, uint64_t scale) {
    uint64_t w = menuTextWidth(s, scale);
    uint64_t x = centerX > w / 2 ? centerX - w / 2 : 0;
    drawSmallText(x, y, s, color, scale);
}

static void drawDigit(uint64_t px, uint64_t py, int d, uint32_t color, uint64_t segW, uint64_t segH) {
    if (d < 0 || d > 9) d = 0;
    int m = DIGIT_SEGMENTS[d];
    uint64_t w = segW, h = segH;
    if (m & (1<<0)) drawRect(px + w, py, h, w, color);
    if (m & (1<<1)) drawRect(px, py + w, w, h, color);
    if (m & (1<<2)) drawRect(px + w + h, py + w, w, h, color);
    if (m & (1<<3)) drawRect(px + w, py + w + h, h, w, color);
    if (m & (1<<4)) drawRect(px, py + 2 * w + h, w, h, color);
    if (m & (1<<5)) drawRect(px + w + h, py + 2 * w + h, w, h, color);
    if (m & (1<<6)) drawRect(px + w, py + 2 * (w + h), h, w, color);
}

static void drawNumber(uint64_t px, uint64_t py, uint64_t value, uint32_t color, uint64_t segW, uint64_t segH) {
    int digits[6] = {0, 0, 0, 0, 0, 0};
    int idx = 5;
    while (value > 0 && idx >= 0) { digits[idx--] = value % 10; value /= 10; }
    uint64_t x = px;
    for (int i = 0; i < 6; i++) {
        drawDigit(x, py, digits[i], color, segW, segH);
        x += segH + segW * 3;
    }
}

void drawCherryCell(uint64_t x, uint64_t y) {
    uint64_t u = CHERRY_UNIT;

    drawRect(x + 0*u, y + 4*u, 2*u, 3*u, COLOR_CHERRY_RED);
    drawRect(x + 1*u, y + 3*u, 3*u, 5*u, COLOR_CHERRY_RED);
    drawRect(x + 3*u, y + 4*u, 2*u, 3*u, COLOR_CHERRY_RED);

    drawRect(x + 1*u, y + 6*u, 1*u, 1*u, COLOR_CHERRY_DARK);

    drawRect(x + 5*u, y + 5*u, 3*u, 3*u, COLOR_CHERRY_RED);
    drawRect(x + 4*u, y + 6*u, 3*u, 3*u, COLOR_CHERRY_RED);

    drawRect(x + 5*u, y + 8*u, 1*u, 1*u, COLOR_CHERRY_DARK);

    drawRect(x + 3*u, y + 3*u, 1*u, 2*u, COLOR_CHERRY_RED);
    drawRect(x + 4*u, y + 2*u, 1*u, 2*u, COLOR_CHERRY_STEM);
    drawRect(x + 5*u, y + 1*u, 2*u, 1*u, COLOR_CHERRY_STEM);
    drawRect(x + 6*u, y + 0*u, 2*u, 1*u, COLOR_CHERRY_STEM);

    drawRect(x + 6*u, y + 2*u, 1*u, 4*u, COLOR_CHERRY_STEM);
}

static void drawWallCell(uint64_t px, uint64_t py) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_WALL);
    uint64_t m = gCellSize / 8;
    if (m < 1) m = 1;
    if (gCellSize > 2 * m)
        drawRect(px + m, py + m, gCellSize - 2 * m, gCellSize - 2 * m, COLOR_WALL_INNER);
}

static void drawPelletCell(uint64_t px, uint64_t py) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_BLACK);
    uint64_t s = gCellSize / 5;
    if (s < 2) s = 2;
    drawRect(px + (gCellSize - s) / 2, py + (gCellSize - s) / 2, s, s, COLOR_PELLET);
}

static void drawPowerPelletCell(uint64_t px, uint64_t py) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_BLACK);
    uint64_t s = gCellSize / 3;
    if (s < 4) s = 4;
    drawRect(px + (gCellSize - s) / 2, py + (gCellSize - s) / 2, s, s, COLOR_PPELLET);
}

static void drawEmptyCell(uint64_t px, uint64_t py) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_BLACK);
}

static void drawDoorCell(uint64_t px, uint64_t py) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_BLACK);
    uint64_t thick = gCellSize / 6;
    if (thick < 2) thick = 2;
    drawRect(px, py + (gCellSize - thick) / 2, gCellSize, thick, COLOR_DOOR);
}

static void drawMapCell(int row, int col) {
    uint64_t px = cellToPixelX(col);
    uint64_t py = cellToPixelY(row);
    char cell   = GAME_MAP[row][col];
    switch (cell) {
        case '#': drawWallCell(px, py);        break;
        case '.': drawPelletCell(px, py);      break;
        case 'o': drawPowerPelletCell(px, py); break;
        case 'c': drawCherryCell(px, py);      break;
        case '-': drawDoorCell(px, py);        break;
        default:  drawEmptyCell(px, py);       break;
    }
}

static void drawBoard(void) {
    for (int r = 0; r < MAP_ROWS; r++)
        for (int c = 0; c < MAP_COLS; c++)
            drawMapCell(r, c);
}

static uint64_t getMouthOpen(uint64_t r) {
    switch (mouthFrame) {
        case 0: return r / 8;
        case 1: return r / 2;
        case 2: return r;
        case 3: return r / 2;
    }
    return r / 2;
}

void drawPacmanMouth(uint64_t cx, uint64_t cy, uint64_t r, int dir) {
    uint64_t mouthLen  = r;
    uint64_t mouthOpen = getMouthOpen(r);

    switch (dir) {
        case DIR_RIGHT:
            for (uint64_t x = 0; x <= mouthLen; x++) {
                uint64_t halfH = mouthOpen * x / mouthLen;
                drawRect(cx + x, cy - halfH, 1, 2 * halfH + 1, COLOR_BLACK);
            }
            break;
        case DIR_LEFT:
            for (uint64_t x = 0; x <= mouthLen; x++) {
                uint64_t halfH = (mouthOpen * x + mouthLen - 1) / mouthLen;
                drawRect(cx - x, cy - halfH, 1, 2 * halfH + 1, COLOR_BLACK);
            }
            break;
        case DIR_UP:
            for (uint64_t y = 0; y <= mouthLen; y++) {
                uint64_t halfW = (mouthOpen * y + mouthLen - 1) / mouthLen;
                drawRect(cx - halfW, cy - y, 2 * halfW + 1, 1, COLOR_BLACK);
            }
            break;
        case DIR_DOWN:
            for (uint64_t y = 0; y <= mouthLen; y++) {
                uint64_t halfW = (mouthOpen * y + mouthLen - 1) / mouthLen;
                drawRect(cx - halfW, cy + y, 2 * halfW + 1, 1, COLOR_BLACK);
            }
            break;
    }
}

static void drawPacmanAt(uint64_t px, uint64_t py, int dir) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_BLACK);
    uint64_t cx = px + gCellSize / 2;
    uint64_t cy = py + gCellSize / 2;
    uint64_t r  = gCellSize / 2 > 1 ? gCellSize / 2 - 1 : 1;
    fillCircle(cx, cy, r, COLOR_PACMAN_Y);
    drawPacmanMouth(cx, cy, r, dir);
}

static void drawPacman(void) {
    drawPacmanAt(gOffsetX + (uint64_t)gState.pacman.px,
                 gOffsetY + (uint64_t)gState.pacman.py,
                 gState.pacman.dir);
}

static void drawGhostEyes(uint64_t px, uint64_t py) {
    uint64_t eyeS  = gCellSize / 5;
    if (eyeS < 2) eyeS = 2;
    uint64_t eyeY  = py + gCellSize / 5;
    uint64_t leftX = px + gCellSize * 3 / 10;
    uint64_t rightX= px + gCellSize * 6 / 10;
    drawRect(leftX,  eyeY, eyeS, eyeS, COLOR_EYE_W);
    drawRect(rightX, eyeY, eyeS, eyeS, COLOR_EYE_W);
    uint64_t pupilS = eyeS / 2;
    if (pupilS < 1) pupilS = 1;
    uint64_t pOff = (eyeS - pupilS) / 2;
    drawRect(leftX  + pOff, eyeY + pOff, pupilS, pupilS, COLOR_EYE_B);
    drawRect(rightX + pOff, eyeY + pOff, pupilS, pupilS, COLOR_EYE_B);
}

static void drawSingleGhost(uint64_t px, uint64_t py, uint32_t color) {
    drawRect(px, py, gCellSize, gCellSize, COLOR_BLACK);
    if (gCellSize < 6) { drawRect(px, py, gCellSize, gCellSize, color); return; }
    uint64_t r  = gCellSize * 3 / 10;
    if (r < 2) r = 2;
    uint64_t cx = px + gCellSize / 2;
    uint64_t cy = py + r;
    uint64_t bX = cx > r ? cx - r : 0;
    uint64_t bW = 2 * r + 1;
    fillCircle(cx, cy, r, color);
    uint64_t skirtH = gCellSize / 5;
    if (skirtH < 2) skirtH = 2;
    uint64_t bodyBot = py + gCellSize > skirtH ? py + gCellSize - skirtH : py + gCellSize;
    if (bodyBot > cy) drawRect(bX, cy, bW, bodyBot - cy, color);
    uint64_t bumpW = bW > 2 ? (bW - 2) / 3 : 1;
    for (int i = 0; i < 3; i++)
        drawRect(bX + (uint64_t)i * (bumpW + 1), bodyBot, bumpW, skirtH, color);
    drawGhostEyes(px, py);
}

static void drawGhosts(void) {
    int frightened = gState.frightenedTicks > 0;
    uint32_t frightColor = frightened
        ? ((gState.frightenedTicks <= GHOST_FRIGHT_FLASH && (gState.frightenedTicks / 6) % 2 == 0)
            ? COLOR_EYE_W : COLOR_GHOST_FRIGHT)
        : 0;
    for (int i = 0; i < NUM_GHOSTS; i++) {
        uint64_t px = gOffsetX + (uint64_t)gState.ghosts[i].px;
        uint64_t py = gOffsetY + (uint64_t)gState.ghosts[i].py;
        drawSingleGhost(px, py, frightened ? frightColor : gState.ghosts[i].color);
    }
}

static void drawActors(void) { drawPacman(); drawGhosts(); }

static void drawScorePanel(uint64_t leftCX, uint64_t rightCX,
                            uint64_t numY,   uint64_t labelY,
                            uint64_t numTotalW, uint64_t digitH,
                            uint64_t scale, uint64_t segW, uint64_t segH) {
    uint64_t x1upLabel = leftCX  > 11 * scale / 2 ? leftCX  - 11 * scale / 2 : 2;
    uint64_t xhiLabel  = rightCX >  7 * scale / 2 ? rightCX -  7 * scale / 2 : 2;
    uint64_t x1upNum   = leftCX  > numTotalW / 2   ? leftCX  - numTotalW / 2  : 2;
    uint64_t xhiNum    = rightCX > numTotalW / 2   ? rightCX - numTotalW / 2  : 2;

    drawRect(x1upNum, numY, numTotalW, digitH, COLOR_BLACK);
    drawRect(xhiNum,  numY, numTotalW, digitH, COLOR_BLACK);
    drawSmallText(x1upLabel, labelY, "1UP", COLOR_PPELLET, scale);
    drawNumber(x1upNum, numY, gState.score,     COLOR_PELLET,  segW, segH);
    drawSmallText(xhiLabel,  labelY, "HI",  COLOR_PPELLET, scale);
    drawNumber(xhiNum,  numY, gState.highScore, COLOR_PPELLET, segW, segH);
}

static void drawLivesDisplay(uint64_t lifeCX, uint64_t lifeY, uint64_t iconR) {
    int lives = gState.lives > 5 ? 5 : gState.lives;
    if (lives <= 0) return;
    uint64_t lifeSpacingX = iconR * 3;
    uint64_t totalW       = (uint64_t)(lives - 1) * lifeSpacingX;
    uint64_t lifeXStart   = lifeCX > totalW / 2 ? lifeCX - totalW / 2 : lifeCX;
    drawRect(lifeXStart - iconR, lifeY - iconR, totalW + iconR * 2, iconR * 2 + 1, COLOR_BLACK);
    for (int i = 0; i < lives; i++)
        fillCircle(lifeXStart + (uint64_t)i * lifeSpacingX, lifeY, iconR, COLOR_PACMAN_Y);
}

void drawScoresGraphical(void) {
    ScreenInfo si;
    getScreenInfo(&si);
    if (si.width == 0) si.width = 1024;
    if (gOffsetY < 8) return;

    uint64_t boardW  = (uint64_t)MAP_COLS * gCellSize;
    uint64_t halfW   = boardW / 2;
    uint64_t splitY  = gOffsetY / 3;
    uint64_t numRowH = gOffsetY - splitY;

    uint64_t segH = numRowH > 8 ? (numRowH - 8) / 3 : 2;
    if (segH < 2) segH = 2;
    uint64_t segW = segH / 3;
    if (segW < 1) segW = 1;

    uint64_t digitH    = 3 * segW + 2 * segH;
    uint64_t numTotalW = 6 * (segH + 3 * segW);
    uint64_t numY      = splitY + (numRowH > digitH ? (numRowH - digitH) / 2 : 2);

    uint64_t scale  = splitY > 7 ? splitY / 7 : 1;
    uint64_t labelY = (5 * scale) < splitY ? (splitY - 5 * scale) / 2 : 2;

    uint64_t leftCX  = gOffsetX + halfW / 2;
    uint64_t rightCX = gOffsetX + halfW + halfW / 2;

    uint64_t lifeR = gCellSize / 3;
    uint64_t maxLifeR = splitY / 3;

    if (lifeR < 4) lifeR = 4;
    if (maxLifeR > 0 && lifeR > maxLifeR) lifeR = maxLifeR;

    drawScorePanel(leftCX, rightCX, numY, labelY, numTotalW, digitH, scale, segW, segH);
    drawLivesDisplay(gOffsetX + boardW / 2, splitY / 2, lifeR);
}

static void computeBoardOffsets(void) {
    ScreenInfo si;
    getScreenInfo(&si);
    if (si.width  == 0) si.width  = 1024;
    if (si.height == 0) si.height = 768;

    uint64_t headerH = 2 * getFontSize() * (uint64_t)FONT_CELL_H + 10;
    uint64_t availW  = si.width  > (uint64_t)(2 * BOARD_MARGIN) ? si.width  - (uint64_t)(2 * BOARD_MARGIN) : si.width;
    uint64_t availH  = si.height > headerH + (uint64_t)BOARD_MARGIN ? si.height - headerH - (uint64_t)BOARD_MARGIN : si.height / 2;

    uint64_t byW = availW / (uint64_t)MAP_COLS;
    uint64_t byH = availH / (uint64_t)MAP_ROWS;
    gCellSize = byW < byH ? byW : byH;
    if (gCellSize < 4) gCellSize = 4;

    uint64_t boardW = (uint64_t)MAP_COLS * gCellSize;
    uint64_t boardH = (uint64_t)MAP_ROWS * gCellSize;
    gOffsetX = si.width > boardW ? (si.width - boardW) / 2 : (uint64_t)BOARD_MARGIN;
    gOffsetY = headerH + (si.height > headerH + boardH ? (si.height - headerH - boardH) / 2 : 0);
}

void drawGameScreen(void) {
    computeBoardOffsets();
    ScreenInfo si;
    getScreenInfo(&si);
    drawRect(0, 0, si.width, si.height, COLOR_BLACK);
    syncActorPixelsFromGrid();
    drawBoard();
    drawActors();
    drawScoresGraphical();
    gNeedFullRedraw = 0;
}

static void restoreCellsUnder(uint64_t px, uint64_t py) {
    if (px < gOffsetX || py < gOffsetY) return;
    int c1 = (int)((px - gOffsetX) / gCellSize);
    int r1 = (int)((py - gOffsetY) / gCellSize);
    int c2 = (int)((px + gCellSize - 1 - gOffsetX) / gCellSize);
    int r2 = (int)((py + gCellSize - 1 - gOffsetY) / gCellSize);
    for (int rr = r1; rr <= r2; rr++)
        for (int cc = c1; cc <= c2; cc++)
            if (rr >= 0 && rr < MAP_ROWS && cc >= 0 && cc < MAP_COLS)
                drawMapCell(rr, cc);
}

void renderPixelFrame(void) {
    if (gNeedFullRedraw) { drawGameScreen(); return; }
    restoreCellsUnder(gPacmanRX, gPacmanRY);
    for (int i = 0; i < NUM_GHOSTS; i++) restoreCellsUnder(gGhostRX[i], gGhostRY[i]);
    drawPacman();
    drawGhosts();
    gPacmanRX = gOffsetX + (uint64_t)gState.pacman.px;
    gPacmanRY = gOffsetY + (uint64_t)gState.pacman.py;
    for (int i = 0; i < NUM_GHOSTS; i++) {
        gGhostRX[i] = gOffsetX + (uint64_t)gState.ghosts[i].px;
        gGhostRY[i] = gOffsetY + (uint64_t)gState.ghosts[i].py;
    }
}

static void drawOverlayBox(uint64_t x, uint64_t y, uint64_t w, uint64_t h,
                            uint32_t borderColor, int doubleBorder) {
    drawRect(x, y, w, h, COLOR_BLACK);
    drawRect(x,         y,         w, 2, borderColor);
    drawRect(x,         y + h - 2, w, 2, borderColor);
    drawRect(x,         y,         2, h, borderColor);
    drawRect(x + w - 2, y,         2, h, borderColor);
    if (doubleBorder) {
        drawRect(x + 4,     y + 4,     w - 8, 1, borderColor);
        drawRect(x + 4,     y + h - 5, w - 8, 1, borderColor);
        drawRect(x + 4,     y + 4,     1, h - 8, borderColor);
        drawRect(x + w - 5, y + 4,     1, h - 8, borderColor);
    }
}

static void drawCenteredScore(uint64_t cx, uint64_t overlayX, uint64_t y,
                               const char *label, uint64_t value,
                               uint32_t labelColor, uint32_t valueColor, uint64_t scale) {
    uint64_t numSegW = scale, numSegH = scale * 3;
    uint64_t labelW  = menuTextWidth(label, scale);
    uint64_t numW    = 6 * (numSegH + 3 * numSegW);
    uint64_t totalW  = labelW + 2 * scale + numW;
    uint64_t x       = cx > totalW / 2 ? cx - totalW / 2 : overlayX + 4;
    drawSmallText(x, y, label, labelColor, scale);
    drawNumber(x + labelW + 2 * scale, y, value, valueColor, numSegW, numSegH);
}

GameResult showWinScreen(void) {
    int savedMode = gState.mode;
    updateHighScore();
    music_play_win();

    uint64_t boardW     = (uint64_t)MAP_COLS * gCellSize;
    uint64_t boardH     = (uint64_t)MAP_ROWS * gCellSize;
    uint64_t titleScale = gCellSize / 3 > 2 ? gCellSize / 3 : 2;
    uint64_t optScale   = gCellSize / 6 > 1 ? gCellSize / 6 : 1;
    uint64_t lineGap    = titleScale;
    uint64_t numH       = 9 * optScale;
    uint64_t contentH   = (5 * titleScale + 2 * lineGap)
                        + (numH + 2 * lineGap)
                        + 2 * (5 * optScale + lineGap)
                        + 2 * lineGap;
    uint64_t overlayW = boardW * 2 / 3;
    uint64_t overlayH = contentH + 2 * lineGap;
    uint64_t overlayX = gOffsetX + (boardW > overlayW ? (boardW - overlayW) / 2 : 0);
    uint64_t overlayY = gOffsetY + (boardH > overlayH ? (boardH - overlayH) / 2 : 0);

    drawOverlayBox(overlayX, overlayY, overlayW, overlayH, COLOR_GHOST_C, 1);

    uint64_t cx = overlayX + overlayW / 2;
    uint64_t y  = overlayY + lineGap * 2;

    drawCenteredSmallText(cx, y, "YOU WON!", COLOR_PACMAN_Y, titleScale);
    y += 5 * titleScale + 2 * lineGap;

    drawCenteredScore(cx, overlayX, y, "SCORE", gState.score, COLOR_GHOST_C, COLOR_PACMAN_Y, optScale);
    y += numH + 2 * lineGap;

    drawCenteredSmallText(cx, y, "ENTER RESTART", COLOR_PPELLET, optScale);
    y += 5 * optScale + lineGap;
    drawCenteredSmallText(cx, y, "BS MENU", COLOR_PPELLET, optScale);

    return waitFinalScreenInput(savedMode, 1, 0, 0);
}

GameResult showGameOverScreen(void) {
    int savedMode = gState.mode;
    updateHighScore();

    uint64_t boardW     = (uint64_t)MAP_COLS * gCellSize;
    uint64_t boardH     = (uint64_t)MAP_ROWS * gCellSize;
    uint64_t titleScale = gCellSize / 3 > 2 ? gCellSize / 3 : 2;
    uint64_t optScale   = gCellSize / 6 > 1 ? gCellSize / 6 : 1;
    uint64_t lineGap    = titleScale;
    uint64_t numH       = 9 * optScale;
    uint64_t contentH   = 2 * (5 * titleScale + lineGap)
                        + (numH + 2 * lineGap)
                        + 2 * (5 * optScale + lineGap)
                        + 2 * lineGap;
    uint64_t overlayW = boardW * 2 / 3;
    uint64_t overlayH = contentH + 2 * lineGap;
    uint64_t overlayX = gOffsetX + (boardW - overlayW) / 2;
    uint64_t overlayY = gOffsetY + (boardH > overlayH ? (boardH - overlayH) / 2 : 0);

    drawOverlayBox(overlayX, overlayY, overlayW, overlayH, COLOR_WALL, 0);

    uint64_t cx     = overlayX + overlayW / 2;
    uint64_t y      = overlayY + lineGap;
    uint64_t titleW = 4 * 4 * titleScale;

    drawSmallText(cx - titleW / 2, y, "GAME", COLOR_PACMAN_Y, titleScale);
    y += 5 * titleScale + lineGap;
    drawSmallText(cx - titleW / 2, y, "OVER", COLOR_PACMAN_Y, titleScale);
    y += 5 * titleScale + 2 * lineGap;

    drawCenteredScore(cx, overlayX, y, "SCORE", gState.score, COLOR_PPELLET, COLOR_PELLET, optScale);
    y += numH + 2 * lineGap;

    drawCenteredSmallText(cx, y, "R RESTART", COLOR_PPELLET, optScale);
    y += 5 * optScale + lineGap;
    drawCenteredSmallText(cx, y, "BS MENU", COLOR_PPELLET, optScale);

    return waitFinalScreenInput(savedMode, 0, 1, 1);
}
