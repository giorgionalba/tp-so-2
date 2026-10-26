#include "drivers/modernDos.h"
#include "drivers/textCursor.h"
#include "drivers/videoDriver.h"
#include "lib/memUtils.h"

#define FONT_WIDTH       8
#define FONT_HEIGHT      15
#define FONT_CELL_HEIGHT 16

#define TEXT_MARGIN           32
#define TEXT_MARGINS_PER_AXIS 2

VBEInfoPtr VBE_mode_info = (VBEInfoPtr)0x0000000000005C00;

static TextCursor cursor;

#define FONT_SCALE 2

static const uint64_t fontSize   = FONT_SCALE;
static const uint64_t charWidth  = FONT_WIDTH       * FONT_SCALE;
static const uint64_t charHeight = FONT_CELL_HEIGHT * FONT_SCALE;

static uint32_t fontColor       = 0xFFFFFF;
static uint32_t backgroundColor = 0x000000;



static uint8_t *vdFramebuffer(void) {
    return (uint8_t *)(uintptr_t)VBE_mode_info->framebuffer;
}

static uint64_t vdBytesPerPixel(void) {
    return (uint64_t)(VBE_mode_info->bpp / 8);
}

static uint64_t vdPitch(void) {
    return (uint64_t)VBE_mode_info->pitch;
}

static uint64_t vdScreenWidth(void) {
    return (uint64_t)VBE_mode_info->width;
}

static uint64_t vdScreenHeight(void) {
    return (uint64_t)VBE_mode_info->height;
}

static int vdIsInsideScreen(uint64_t x, uint64_t y) {
    return (x < vdScreenWidth() && y < vdScreenHeight());
}

static uint64_t vdTextColumns(void) {
    return (vdScreenWidth() - TEXT_MARGINS_PER_AXIS * TEXT_MARGIN) / charWidth;
}

static uint64_t vdTextRows(void) {
    return (vdScreenHeight() - TEXT_MARGINS_PER_AXIS * TEXT_MARGIN) / charHeight;
}

static void vdResetCursor(void) {
    cursor = textCursor_create(vdTextColumns(), vdTextRows());
}

static TextCursor *vdCursor(void) {
    if (cursor.columns == 0)
        vdResetCursor();
    return &cursor;
}

static uint64_t vdCellX(uint64_t column) {
    return TEXT_MARGIN + column * charWidth;
}

static uint64_t vdCellY(uint64_t row) {
    return TEXT_MARGIN + row * charHeight;
}



void vdPutPixel(uint32_t color, uint64_t x, uint64_t y) {
    if (!vdIsInsideScreen(x, y))
        return;

    uint8_t  *fb  = vdFramebuffer();
    uint64_t  bpp = vdBytesPerPixel();
    uint64_t  off = y * vdPitch() + x * bpp;

    fb[off]     = (uint8_t)(color & 0xFF);
    if (bpp > 1) fb[off + 1] = (uint8_t)((color >> 8)  & 0xFF);
    if (bpp > 2) fb[off + 2] = (uint8_t)((color >> 16) & 0xFF);
    if (bpp > 3) fb[off + 3] = 0x00;
}



void vdClear(void) {
    uint8_t  *fb    = vdFramebuffer();
    uint64_t  total = vdScreenHeight() * vdPitch();

    if (backgroundColor == 0) {
        memset(fb, 0, total);
    } else {
        for (uint64_t y = 0; y < vdScreenHeight(); y++)
            for (uint64_t x = 0; x < vdScreenWidth(); x++)
                vdPutPixel(backgroundColor, x, y);
    }

    vdResetCursor();
}



void vdChangeFontColor(uint32_t color)  { fontColor       = color; }
void vdChangeBackgColor(uint32_t color) { backgroundColor = color; }



static const unsigned char *vdGetGlyph(unsigned char c) {
    return modernDos_bmp[c];
}

static void vdDrawGlyphAt(const unsigned char *glyph, uint32_t color, uint64_t x, uint64_t y) {
    for (uint64_t row = 0; row < FONT_HEIGHT; row++) {
        unsigned char rowData = glyph[row];
        for (uint64_t col = 0; col < FONT_WIDTH; col++) {
            uint32_t px = (rowData & (1 << col)) ? color : backgroundColor;
            for (uint64_t dy = 0; dy < fontSize; dy++)
                for (uint64_t dx = 0; dx < fontSize; dx++)
                    vdPutPixel(px, x + col * fontSize + dx, y + row * fontSize + dy);
        }
    }
}



static void vdScrollUp(void) {
    uint64_t  pitch     = vdPitch();
    uint8_t  *textTop   = vdFramebuffer() + TEXT_MARGIN * pitch;
    uint64_t  rowBytes  = charHeight * pitch;
    uint64_t  textBytes = vdTextRows() * rowBytes;
    uint64_t  toMove    = textBytes - rowBytes;
    uint8_t  *last      = textTop + toMove;

    memcpy(textTop, textTop + rowBytes, toMove);

    if (backgroundColor == 0) {
        memset(last, 0, rowBytes);
    } else {
        uint64_t bpp = vdBytesPerPixel();
        for (uint64_t i = 0; i < rowBytes; i += bpp) {
            last[i]     = (uint8_t)(backgroundColor & 0xFF);
            if (bpp > 1) last[i + 1] = (uint8_t)((backgroundColor >> 8)  & 0xFF);
            if (bpp > 2) last[i + 2] = (uint8_t)((backgroundColor >> 16) & 0xFF);
            if (bpp > 3) last[i + 3] = 0x00;
        }
    }
}

static void vdApplyLineBreak(LineBreak lineBreak) {
    if (lineBreak == SCROLLS_ONE_ROW)
        vdScrollUp();
}

static void vdNewLine(void) {
    vdApplyLineBreak(textCursor_newLine(vdCursor()));
}



static void vdClearCharCell(uint64_t x, uint64_t y) {
    for (uint64_t row = 0; row < charHeight; row++)
        for (uint64_t col = 0; col < charWidth; col++)
            vdPutPixel(backgroundColor, x + col, y + row);
}

void vdDelete(void) {
    if (!textCursor_moveBack(vdCursor()))
        return;

    vdClearCharCell(vdCellX(cursor.column), vdCellY(cursor.row));
}



int vdPutChar(unsigned char c) {
    if (c == '\n') { vdNewLine(); return 1; }
    if (c == '\r') { textCursor_returnToLineStart(vdCursor()); return 1; }
    if (c == '\b') { vdDelete(); return -1; }
    if (c == '\t') {
        for (int i = 0; i < 4; i++) vdPutChar(' ');
        return 4;
    }
    if (c < 32) return 0;

    vdApplyLineBreak(textCursor_makeRoomForGlyph(vdCursor()));

    vdDrawGlyphAt(vdGetGlyph(c), fontColor, vdCellX(cursor.column), vdCellY(cursor.row));
    textCursor_advance(vdCursor());
    return 1;
}

int vdPrint(const char *str) {
    if (!str) return 0;
    int count = 0;
    while (*str) {
        if (vdPutChar((unsigned char)*str++) > 0)
            count++;
    }
    return count;
}

void vdPrintHex(uint64_t value) {
    const char digits[] = "0123456789ABCDEF";
    for (int i = 15; i >= 0; i--)
        vdPutChar(digits[(value >> (i * 4)) & 0xF]);
}
