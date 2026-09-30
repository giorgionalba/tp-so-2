#include <shellUtils.h>
#include <std_lib.h>
#include <stdint.h>

int shell_strcmp(const char *a, const char *b) {
    while (*a && *b && *a == *b) {
        a++;
        b++;
    }
    return *a - *b;
}

int readLine(char *buffer, int maxLen) {
    int i = 0;
    unsigned char c = 0;

    while (1) {
        if (readChar(&c) <= 0)
            continue;

        if (c == '\n') {
            buffer[i] = '\0';
            putChar('\n');
            return i;
        }

        if (c == '\b') {
            if (i > 0) {
                i--;
                buffer[i] = '\0';
                putChar('\b');
            }
            continue;
        }

        if (c >= 32 && c <= 126 && i < maxLen - 1) {
            buffer[i++] = (char)c;
            putChar(c);
        }
    }
}

void shell_printHelp(void) {
    printString("Commands available:\n"
                "help        - Display this help.\n"
                "clear       - Clear screen.\n"
                "inforeg     - Print registers saved by pressing ESC.\n"
                "time        - Print current time.\n"
                "echo        - Print a message.\n"
                "testdiv     - Trigger division by zero exception.\n"
                "testop      - Trigger invalid opcode exception.\n"
                "fontsize    - Get or set text size (1-4).\n"
                "sethash     - Set hash value for cracker.\n"
                "gethash     - Get stored hash value.\n"
                "crack       - Brute-force crack a n-char hash.\n"
                "pacman      - Run the Pacman game.\n");
}

void shell_printUnknownCommand(const char *line) {
    printString("Unknown command: ");
    printString(line);
    printString("\n");
}

void shell_printTime(void) {
    TimeStruct ts;
    if (getTime(&ts) == 0) {
        printUint2(ts.hours);
        putChar(':');
        printUint2(ts.minutes);
        putChar(':');
        printUint2(ts.seconds);
        putChar('\n');
    } else {
        printString("Error reading time\n");
    }
}

void shell_clear(void) {
    clearShell();
}

void shell_printEcho(const char *args) {
    printString(args);
    putChar('\n');
}

extern void test_div_by_zero(void);
extern void test_invalid_op_code(void);

void shell_fontsize(const char *args) {
    while (*args == ' ' || *args == '\t') args++;

    if (*args == '\0') {
        printString("Current font size: ");
        printUint64(getFontSize());
        printString("\nUsage: fontsize <1-4>\n");
        return;
    }

    uint64_t size = 0;
    while (*args >= '0' && *args <= '9')
        size = size * 10 + (unsigned char)(*args++ - '0');

    if (size < 1 || size > 4) {
        printString("Invalid size. Use a value between 1 and 4.\n");
        return;
    }

    setFontSize(size);
}

void shell_testDivByZero(void) {
    test_div_by_zero();
}

void shell_testInvalidOp(void) {
    test_invalid_op_code();
}

void shell_printRegisters(void) {
    static const char *regNames[REGS] = {
        "RAX", "RBX", "RCX", "RDX",
        "RSI", "RDI", "RBP",
        "R8 ", "R9 ", "R10", "R11",
        "R12", "R13", "R14", "R15",
        "RSP", "RIP", "RFLAGS"
    };

    uint64_t regs[REGS];

    if (!getRegisters(regs)) {
        printString("No register snapshot. Press ESC first.\n");
        return;
    }

    printString("Saved registers:\n");
    for (int i = 0; i < REGS; i++) {
        printString(regNames[i]);
        printString(": 0x");
        printHex64(regs[i]);
        putChar('\n');
    }
}

void cmd_sethash(const char *arg) {
    uint64_t hash = strToHex64(arg);

    setHash(hash);

    printString("Hash set: 0x");
    printHex64(hash);
    printString("\n");
}


void cmd_gethash() {
    uint64_t h = getHash();

    printString("Hash: 0x");
    printHex64(h);
    printString("\n");
}

void cmd_crack() {
    crack();   
}

#define HASH_INIT 5381
#define HASH_MULTIPLIER 33
#define KEY_LENGTH 5

static uint64_t hashPrefix(uint64_t currentHash, char c) {
    return currentHash * HASH_MULTIPLIER + (unsigned char)c;
}

uint64_t hash(unsigned char *str) {
    uint64_t h = HASH_INIT;
    int c;

    while ((c = *str++)) {
        h = hashPrefix(h, c);
    }

    return h;
}

static int crackHelper(char *key, int pos, int len, uint64_t currentHash, uint64_t target) {
    if (pos == len)
        return currentHash == target;

    for (char c = 'a'; c <= 'z'; c++) {
        key[pos] = c;
        if (crackHelper(key, pos + 1, len, hashPrefix(currentHash, c), target))
            return 1;
    }
    return 0;
}

void crack(void) {
    char key[KEY_LENGTH + 1];
    uint64_t target = getHash();
    uint64_t start = rdtsc();

    for (int len = 1; len <= KEY_LENGTH; len++) {
        key[len] = '\0';
        if (crackHelper(key, 0, len, HASH_INIT, target)) {
            uint64_t end = rdtsc();
            printString("Found: ");
            printString(key);
            printString("\nCycles: ");
            printUint64(end - start);
            printString("\n");
            return;
        }
    }

    printString("Not found\n");
}
