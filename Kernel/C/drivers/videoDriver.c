#include <videoDriver.h>
#include <modernDos.h>
#include <lib.h>

#define FONT_WIDTH       8
#define FONT_HEIGHT      15
#define FONT_CELL_HEIGHT 16

VBEInfoPtr VBE_mode_info = (VBEInfoPtr)0x0000000000005C00;

static uint64_t cursorX = 0;
static uint64_t cursorY = 0;

static uint64_t fontSize   = 2;
static uint64_t charWidth  = FONT_WIDTH       * 2;
static uint64_t charHeight = FONT_CELL_HEIGHT * 2;

static uint32_t fontColor       = 0xFFFFFF;
static uint32_t backgroundColor = 0x000000;



static uint8_t *vdFramebuffer(void) {
    return (uint8_t *)VBE_mode_info->framebuffer;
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

    cursorX = 0;
    cursorY = 0;
}



uint64_t vdGetScreenWidth(void)  { return vdScreenWidth(); }
uint64_t vdGetScreenHeight(void) { return vdScreenHeight(); }

void vdChangeFontColor(uint32_t color)  { fontColor       = color; }
void vdChangeBackgColor(uint32_t color) { backgroundColor = color; }



void vdSetFontSize(uint64_t size) {
    if (size < 1 || size > 4)
        return;
    fontSize   = size;
    charWidth  = FONT_WIDTH       * size;
    charHeight = FONT_CELL_HEIGHT * size;
}

uint64_t vdGetFontSize(void) {
    return fontSize;
}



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
    uint8_t  *fb         = vdFramebuffer();
    uint64_t  pitch      = vdPitch();
    uint64_t  rowBytes   = charHeight * pitch;
    uint64_t  totalBytes = vdScreenHeight() * pitch;
    uint64_t  toMove     = totalBytes - rowBytes;

    memcpy(fb, fb + rowBytes, toMove);

    if (backgroundColor == 0) {
        memset(fb + toMove, 0, rowBytes);
    } else {
        uint64_t bpp = vdBytesPerPixel();
        uint8_t *last = fb + toMove;
        for (uint64_t i = 0; i < rowBytes; i += bpp) {
            last[i]     = (uint8_t)(backgroundColor & 0xFF);
            if (bpp > 1) last[i + 1] = (uint8_t)((backgroundColor >> 8)  & 0xFF);
            if (bpp > 2) last[i + 2] = (uint8_t)((backgroundColor >> 16) & 0xFF);
            if (bpp > 3) last[i + 3] = 0x00;
        }
    }
}

static void vdNewLine(void) {
    cursorX  = 0;
    cursorY += charHeight;

    if (cursorY + charHeight > vdScreenHeight()) {
        vdScrollUp();
        cursorY = (cursorY >= charHeight) ? cursorY - charHeight : 0;
    }
}



static void vdClearCharCell(uint64_t x, uint64_t y) {
    for (uint64_t row = 0; row < charHeight; row++)
        for (uint64_t col = 0; col < charWidth; col++)
            vdPutPixel(backgroundColor, x + col, y + row);
}

void vdDelete(void) {
    if (cursorX == 0 && cursorY == 0)
        return;

    if (cursorX >= charWidth) {
        cursorX -= charWidth;
    } else {
        cursorY -= charHeight;
        uint64_t charsPerLine = vdScreenWidth() / charWidth;
        cursorX = (charsPerLine - 1) * charWidth;
    }

    vdClearCharCell(cursorX, cursorY);
}



int vdPutChar(unsigned char c) {
    if (c == '\n') { vdNewLine(); return 1; }
    if (c == '\r') { cursorX = 0; return 1; }
    if (c == '\b') { vdDelete(); return -1; }
    if (c == '\t') {
        for (int i = 0; i < 4; i++) vdPutChar(' ');
        return 4;
    }
    if (c < 32) return 0;

    if (cursorX + charWidth > vdScreenWidth())
        vdNewLine();

    vdDrawGlyphAt(vdGetGlyph(c), fontColor, cursorX, cursorY);
    cursorX += charWidth;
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
