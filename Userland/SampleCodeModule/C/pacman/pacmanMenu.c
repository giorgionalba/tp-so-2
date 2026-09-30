#include <pacman_internal.h>
#include <music.h>

static int gMenuSelection = MENU_SELECT_1P;

static void drawMazeH(uint64_t x, uint64_t y, uint64_t w) {
    drawRect(x, y, w, 7, COLOR_MENU_BLUE_D);
    drawRect(x, y + 2, w, 3, COLOR_WALL);
    drawRect(x, y + 3, w, 1, COLOR_MENU_CYAN);
}

static void drawMazeV(uint64_t x, uint64_t y, uint64_t h) {
    drawRect(x, y, 7, h, COLOR_MENU_BLUE_D);
    drawRect(x + 2, y, 3, h, COLOR_WALL);
    drawRect(x + 3, y, 1, h, COLOR_MENU_CYAN);
}

static void drawMenuSideMaze(uint64_t x, uint64_t y, uint64_t w, uint64_t h, int mirror) {
    (void)mirror;
    if (w < 120 || h < 260) return;
    uint64_t t  = w / 12; if (t < 18) t = 18;
    uint64_t x0 = x + 12, x1 = x + w - 12;
    uint64_t y0 = y + 12, y1 = y + h - 12;

    drawMazeH(x0, y0, w - 24);
    drawMazeV(x0, y0, t * 3);
    drawMazeH(x0, y0 + t * 3, t * 5);
    drawMazeV(x0 + t * 5, y0 + t, t * 4);
    drawMazeH(x0 + t * 2, y0 + t, t * 4);
    drawMazeH(x0 + t * 6, y0 + t * 4, t * 3);
    drawMazeV(x0 + t * 9, y0 + t * 3, t * 3);
    drawMazeH(x0, y1 - t * 3, t * 6);
    drawMazeV(x0, y1 - t * 3, t * 3);
    drawMazeH(x0, y1, w - 24);
    drawMazeV(x1 - 8, y1 - t * 4, t * 4);
    drawMazeH(x1 - t * 6, y1 - t * 4, t * 6);
    drawMazeV(x1 - t * 6, y1 - t * 6, t * 2);

    uint64_t pr = 4;
    for (int row = 0; row < 6; row++)
        for (int col = 0; col < 3; col++)
            fillCircle(x0 + t + (uint64_t)col * t * 2, y0 + t * 2 + (uint64_t)row * t, pr, COLOR_MENU_YELLOW);
    for (int row = 0; row < 5; row++)
        fillCircle(x1 - t - (uint64_t)(row % 2) * t, y0 + t * 2 + (uint64_t)row * t * 2, pr, COLOR_MENU_YELLOW);
}

static void drawMenuBackground(uint64_t w, uint64_t h) {
    drawRect(0, 0, w, h, COLOR_MENU_BG);
    for (uint64_t y = 0; y < h; y += 8) drawRect(0, y, w, 1, 0x050515u);
    uint64_t sideW = w / 4;
    if (sideW > 300) sideW = 300;
    if (sideW >= 140 && h >= 420) {
        drawMenuSideMaze(20, 25, sideW, h > 80 ? h - 80 : h, 0);
        drawMenuSideMaze(w > sideW + 20 ? w - sideW - 20 : 20, 25, sideW, h > 80 ? h - 80 : h, 1);
    }
}

static void drawNeonFrame(uint64_t x, uint64_t y, uint64_t w, uint64_t h,
                           uint32_t fill, uint32_t glow, uint32_t border) {
    if (w < 8 || h < 8) return;
    drawRect(x, y, w, h, glow);
    drawRect(x + 3, y + 3, w - 6, h - 6, border);
    drawRect(x + 6, y + 6, w - 12, h - 12, fill);
    if (w > 24 && h > 24) {
        drawRect(x + 10, y + 10,     w - 20, 2, border);
        drawRect(x + 10, y + h - 12, w - 20, 2, border);
        drawRect(x + 10, y + 10,     2, h - 20, border);
        drawRect(x + w - 12, y + 10, 2, h - 20, border);
    }
}

static void drawNeonButton(uint64_t x, uint64_t y, uint64_t w, uint64_t h,
                            const char *text, int selected, uint32_t accent) {
    uint32_t glow   = selected ? COLOR_MENU_YELLOW_D : COLOR_MENU_BLUE_D;
    uint32_t border = selected ? COLOR_MENU_YELLOW   : accent;
    uint32_t fill   = selected ? 0x100A00u : COLOR_MENU_PANEL_D;
    uint32_t textC  = selected ? COLOR_MENU_YELLOW   : COLOR_MENU_CYAN;
    drawNeonFrame(x, y, w, h, fill, glow, border);
    uint64_t scale = h >= 56 ? 7 : 5;
    uint64_t textH = 5 * scale;
    uint64_t textY = y + (h > textH ? (h - textH) / 2 : 2);
    if (selected) {
        uint64_t ax = x + 24, ay = y + h / 2, ah = h / 3;
        for (uint64_t i = 0; i < ah; i++) {
            uint64_t len = i + 1;
            if (ay >= ah / 2 && ay - ah / 2 + i < y + h)
                drawRect(ax, ay - ah / 2 + i, len, 1, COLOR_MENU_YELLOW);
        }
        for (uint64_t i = 0; i < ah; i++)
            drawRect(ax, ay + i, ah - i, 1, COLOR_MENU_YELLOW);
    }
    drawCenteredSmallText(x + w / 2, textY, text, textC, scale);
}

static void drawMenuPacmanIcon(uint64_t cx, uint64_t cy, uint64_t r, int dir) {
    if (r < 4) return;
    fillCircle(cx + 2, cy + 2, r + 2, COLOR_MENU_YELLOW_D);
    fillCircle(cx, cy, r, COLOR_MENU_YELLOW);
    drawPacmanMouth(cx + 2, cy + 2, r + 2, dir);
}

static void drawMenuGhostIcon(uint64_t x, uint64_t y, uint64_t size, uint32_t color) {
    if (size < 12) return;
    uint64_t r  = size / 3;
    uint64_t cx = x + size / 2, cy = y + r;
    uint64_t bodyX = cx > r ? cx - r : x, bodyW = 2 * r;
    uint64_t bodyH = size - r - size / 6;
    fillCircle(cx + 2, cy + 2, r, 0x100010u);
    fillCircle(cx, cy, r, color);
    drawRect(bodyX, cy, bodyW, bodyH, color);
    uint64_t footH = size / 7; if (footH < 2) footH = 2;
    uint64_t footW = bodyW / 4;
    for (int i = 0; i < 4; i++) {
        uint64_t fx = bodyX + (uint64_t)i * footW;
        if (i % 2 == 0) drawRect(fx, cy + bodyH, footW, footH, color);
        else             drawRect(fx, cy + bodyH - footH / 2, footW, footH + footH / 2, color);
    }
    uint64_t eyeS = size / 6; if (eyeS < 3) eyeS = 3;
    uint64_t eyeY = y + size / 4;
    uint64_t eye1 = x + size / 3 - eyeS / 2, eye2 = x + size * 2 / 3 - eyeS / 2;
    drawRect(eye1, eyeY, eyeS, eyeS, COLOR_EYE_W);
    drawRect(eye2, eyeY, eyeS, eyeS, COLOR_EYE_W);
    drawRect(eye1 + eyeS / 2, eyeY + eyeS / 3, eyeS / 2, eyeS / 2, COLOR_EYE_B);
    drawRect(eye2 + eyeS / 2, eyeY + eyeS / 3, eyeS / 2, eyeS / 2, COLOR_EYE_B);
}

void printPacmanMenu(void) {
    ScreenInfo si;
    getScreenInfo(&si);
    if (si.width == 0)  si.width  = 1024;
    if (si.height == 0) si.height = 768;
    uint64_t w = si.width, h = si.height, cx = w / 2;

    drawMenuBackground(w, h);

    uint64_t titleScale = w / 58;
    if (titleScale < 10) titleScale = 10;
    if (titleScale > 28) titleScale = 28;
    uint64_t titleH = 5 * titleScale;
    uint64_t titleY = h / 22;

    drawCenteredSmallText(cx + 5, titleY + 7, "PACMAN", COLOR_MENU_ORANGE,   titleScale);
    drawCenteredSmallText(cx + 2, titleY + 3, "PACMAN", COLOR_MENU_YELLOW_D, titleScale);
    drawCenteredSmallText(cx,     titleY,     "PACMAN", COLOR_MENU_YELLOW,   titleScale);

    uint64_t dotsY    = titleY + titleH + 24;
    uint64_t dotStart = cx > 210 ? cx - 210 : 20;
    for (int i = 0; i < 13; i++)
        fillCircle(dotStart + (uint64_t)i * 35, dotsY, i == 6 ? 11 : 4, COLOR_MENU_YELLOW);

    uint64_t panelW = w * 48 / 100;
    if (panelW < 430) panelW = w > 460 ? 430 : w - 30;
    if (panelW > 720) panelW = 720;
    uint64_t panelH = h * 44 / 100;
    if (panelH < 300) panelH = 300;
    if (panelH > 430) panelH = 430;
    uint64_t panelX = cx > panelW / 2 ? cx - panelW / 2 : 10;
    uint64_t panelY = dotsY + 28;
    if (panelY + panelH + 90 > h && h > panelH + 120) panelY = h - panelH - 100;

    drawNeonFrame(panelX, panelY, panelW, panelH, COLOR_MENU_PANEL, COLOR_MENU_BLUE_D, COLOR_MENU_CYAN);

    uint64_t btnW = panelW * 74 / 100;
    uint64_t btnX = panelX + (panelW - btnW) / 2;
    uint64_t btnH = panelH / 6; if (btnH < 48) btnH = 48; if (btnH > 64) btnH = 64;
    uint64_t gap  = panelH / 34; if (gap < 8) gap = 8;
    uint64_t y    = panelY + 34;

    drawNeonButton(btnX, y, btnW, btnH, "1 VS IA", gMenuSelection == MENU_SELECT_1P, COLOR_MENU_YELLOW);

    uint64_t diffW = btnW * 70 / 100;
    uint64_t diffX = panelX + (panelW - diffW) / 2;
    uint64_t diffH = btnH * 75 / 100; if (diffH < 34) diffH = 34;
    y += btnH + gap + 8;
    drawNeonButton(diffX, y, diffW, diffH, "EASY",   gMenuSelection == MENU_SELECT_EASY   || gDifficulty == DIFFICULTY_EASY,   COLOR_MENU_BLUE);
    y += diffH + gap;
    drawNeonButton(diffX, y, diffW, diffH, "MEDIUM", gMenuSelection == MENU_SELECT_MEDIUM || gDifficulty == DIFFICULTY_MEDIUM, COLOR_MENU_BLUE);
    y += diffH + gap;
    drawNeonButton(diffX, y, diffW, diffH, "HARD",   gMenuSelection == MENU_SELECT_HARD   || gDifficulty == DIFFICULTY_HARD,   COLOR_MENU_BLUE);

    uint64_t branchX   = diffX > 28 ? diffX - 28 : diffX;
    uint64_t branchTop = panelY + 34 + btnH;
    uint64_t branchBot = y + diffH / 2;
    drawRect(branchX, branchTop, 4, branchBot - branchTop, COLOR_MENU_YELLOW);
    drawRect(branchX, panelY + 34 + btnH / 2, 28, 4, COLOR_MENU_YELLOW);
    drawRect(branchX, panelY + 34 + btnH + gap + 8 + diffH / 2, 28, 4, COLOR_MENU_YELLOW);
    drawRect(branchX, panelY + 34 + btnH + gap + 8 + diffH + gap + diffH / 2, 28, 4, COLOR_MENU_YELLOW);
    drawRect(branchX, y + diffH / 2, 28, 4, COLOR_MENU_YELLOW);

    y += diffH + gap + 12;
    drawNeonButton(btnX, y, btnW, btnH, "1 VS 1", gMenuSelection == MENU_SELECT_2P, COLOR_MENU_BLUE);

    uint64_t iconR = h / 13; if (iconR < 32) iconR = 32; if (iconR > 70) iconR = 70;
    if (panelX > iconR + 50) {
        drawMenuPacmanIcon(panelX - iconR - 75, panelY + panelH / 2, iconR, DIR_RIGHT);
        //drawMenuGhostIcon(panelX - iconR - 20, panelY + panelH - iconR, iconR, COLOR_MENU_ORANGE);
    }
    if (panelX + panelW + iconR + 85 < w ) {
        drawMenuGhostIcon(panelX + panelW + 50, panelY - 10, iconR, COLOR_GHOST_R);
        drawMenuGhostIcon(panelX + panelW + 95, panelY + panelH / 2 - iconR / 2, iconR, COLOR_GHOST_C);
        drawMenuGhostIcon(panelX + panelW + 35, panelY + panelH - iconR, iconR, COLOR_GHOST_P);
    }

    uint64_t barW = w * 50 / 100; if (barW < panelW) barW = panelW; if (barW > w - 40) barW = w - 40;
    uint64_t barH = h * 12 / 100;  if (barH < 50) barH = 50;
    uint64_t barX = cx > barW / 2 ? cx - barW / 2 : 20;
    uint64_t barY = h > barH + 24 ? h - barH - 24 : panelY + panelH + 15;
    drawNeonFrame(barX, barY, barW, barH, COLOR_MENU_PANEL_D, COLOR_MENU_PURPLE, COLOR_MENU_PINK);

    uint64_t instrScale = barH / 18;
    if (instrScale < 2) instrScale = 2;
    if (instrScale > 4) instrScale = 4;

    drawCenteredSmallText(cx, barY + barH * 3 / 10, "E EASY   M MEDIUM   H HARD", COLOR_MENU_PINK,  instrScale);
    drawCenteredSmallText(cx, barY + barH * 2 / 3,  "2P 2   1 VS IA 1   BKSP EXIT", COLOR_MENU_MUTED, instrScale - 1);
}

unsigned char readMenuOption(void) {
    while (1) {
        unsigned char c = 0;
        if (peekChar(&c) > 0) {
            if (c == '1' || c == '2') return c;
            c = lowerKey(c);
            if (c == 'e') { gMenuSelection = MENU_SELECT_EASY;   return 'e'; }
            if (c == 'm') { gMenuSelection = MENU_SELECT_MEDIUM; return 'm'; }
            if (c == 'h') { gMenuSelection = MENU_SELECT_HARD;   return 'h'; }
            if (c == 'q' || c == KEY_BACKSPACE || c == KEY_ESC) return 'q';
        }
        music_update();
    }
}
