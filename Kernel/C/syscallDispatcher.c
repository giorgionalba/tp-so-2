#include <stdint.h>
#include <syscalls.h>
#include <videoDriver.h>
#include <keyboardDriver.h>
#include <RTCdriver.h>
#include <time.h>
#include <stdarg.h>
#include <cracker.h>
#include <soundDriver.h>


static uint64_t sys_read(uint64_t fd, char *buffer, uint64_t count);
static uint64_t sys_write(uint64_t fd, const char *buffer, uint64_t count);
static uint64_t sys_registers(uint64_t *buffer);

uint64_t syscallDispatcher(uint64_t syscallNumber, ...) {
    va_list args; 

    va_start(args, syscallNumber); 

    switch (syscallNumber) {
        case SYS_READ: {
            uint64_t fd = va_arg(args, uint64_t);
            char *buffer = (char *)va_arg(args, uint64_t);
            uint64_t count = va_arg(args, uint64_t);
            va_end(args);
            return sys_read(fd, buffer, count);
        }

        case SYS_WRITE:
        {
            uint64_t fd = va_arg(args, uint64_t);
            const char *buffer = (const char *) va_arg(args, uint64_t);
            uint64_t count = va_arg(args, uint64_t);
            return sys_write(fd, buffer, count);
        }

        case SYS_CLEAR:
            vdClear();
            va_end(args);
            return 0;

        case SYS_TIME: {
            TimeStruct *ts = (TimeStruct *)va_arg(args, uint64_t);
            va_end(args);
            if (ts == 0)
                return (uint64_t)-1;
            time_getTime(ts);
            return 0;
        }
        case SYS_REGISTERS: {
            uint64_t *registerBuffer = va_arg(args, uint64_t *);
            va_end(args);
            return sys_registers(registerBuffer);
        }

        case SYS_GET_FONT_SIZE: {
            va_end(args);
            return vdGetFontSize();
        }

        case SYS_SET_FONT_SIZE: {
            uint64_t size = va_arg(args, uint64_t);
            va_end(args);
            vdSetFontSize(size);
            return 0;
        }

        case SYS_TICKS: {
            va_end(args);
            return (uint64_t)ticks_elapsed();
        }

        case SYS_SCREEN_INFO: {
            uint64_t *buf = (uint64_t *)va_arg(args, uint64_t);
            va_end(args);
            if (!buf)
                return (uint64_t)-1;
            buf[0] = vdGetScreenWidth();
            buf[1] = vdGetScreenHeight();
            return 0;
        }

        case SYS_DRAW_RECT: {
            uint64_t x     = va_arg(args, uint64_t);
            uint64_t y     = va_arg(args, uint64_t);
            uint64_t w     = va_arg(args, uint64_t);
            uint64_t h     = va_arg(args, uint64_t);
            uint32_t color = (uint32_t)va_arg(args, uint64_t);
            va_end(args);
            uint64_t x_end = x + w;
            uint64_t y_end = y + h;
            for (uint64_t py = y; py < y_end; py++)
                for (uint64_t px = x; px < x_end; px++)
                    vdPutPixel(color, px, py);
            return 0;
        }
        case SYS_SET_HASH: {
            uint64_t hash = va_arg(args, uint64_t);
            va_end(args);
            cracker_setHash(hash);
            return 0;
        }

        case SYS_GET_HASH: {
            va_end(args);
            return cracker_getHash();
        }

        case SYS_PEEK_KEY: {
            char *buf = (char *)va_arg(args, uint64_t);
            va_end(args);
            if (!buf) return 0;
            return (uint64_t)kb_tryRead(buf);
        }

        case SYS_SOUND: {
            uint32_t freq = (uint32_t)va_arg(args, uint64_t);
            va_end(args);
            sound_play(freq);
            return 0;
        }

        case SYS_SET_FONT_COLOR: {
            uint32_t color = (uint32_t)va_arg(args, uint64_t);
            va_end(args);
            vdChangeFontColor(color);
            return 0;
        }

        default:
            va_end(args);
            return (uint64_t)-1;

    }
}

static uint64_t sys_read(uint64_t fd, char *buffer, uint64_t count) {
    if (fd != STDIN || buffer == 0) {
        return (uint64_t)-1;
    }

    for (uint64_t i = 0; i < count; i++) {
        buffer[i] = keyboard_getchar();

        if (buffer[i] == '\n') { 
            return i + 1;
        }
    }

    return count;
}

static uint64_t sys_registers(uint64_t *buffer) {
    if (!buffer)
        return 0;
    uint64_t *saved = kb_getRegsBackup();
    if (!saved)
        return 0;
    for (int i = 0; i < REGS; i++)
        buffer[i] = saved[i];
    return 1;
}

static uint64_t sys_write(uint64_t fd, const char *buffer, uint64_t count) {
    if (fd != STDOUT && fd != STDERR) {
        return -1;
    }

    if (buffer == 0) {
        return -1;
    }

    for (uint64_t i = 0; i < count; i++) {
        vdPutChar(buffer[i]);
    }

    return count;
}
