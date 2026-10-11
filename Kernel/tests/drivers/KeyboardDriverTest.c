#include <stddef.h>
#include <stdint.h>

#include "drivers/KeyboardDriverTest.h"
#include "drivers/keyboardDriver.h"
#include "drivers/scancodeDecoder.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/KeyboardFake.h"

#define SCANCODE_A 0x1E
#define SCANCODE_C 0x2E
#define SCANCODE_D 0x20
#define SCANCODE_CTRL_PRESSED 0x1D
#define SCANCODE_CTRL_RELEASED 0x9D
#define SCANCODE_LEFT_SHIFT_RELEASED 0xAA
#define NO_TYPED_INPUT ""
#define CHARACTER_FROM_AN_EMPTY_KEYBOARD '\n'
#define NOT_SEEN 0

void testATypedKeyReachesTheReader(CuTest *const cuTest);
void testATypedKeyDoesNotInterrupt(CuTest *const cuTest);
void testCtrlCInterrupts(CuTest *const cuTest);
void testCtrlCDoesNotReachTheReader(CuTest *const cuTest);
void testCtrlCDiscardsThePendingKeys(CuTest *const cuTest);
void testCtrlCDiscardsThePendingKeysBeforeInterrupting(CuTest *const cuTest);
void testCtrlCWithoutAnInterruptHandlerStillDiscardsThePendingKeys(CuTest *const cuTest);
void testCtrlDReachesTheReaderAsEndOfTransmission(CuTest *const cuTest);
void testCtrlDDoesNotInterrupt(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test KeyboardDriverTests[] = {
	testATypedKeyReachesTheReader,
	testATypedKeyDoesNotInterrupt,
	testCtrlCInterrupts,
	testCtrlCDoesNotReachTheReader,
	testCtrlCDiscardsThePendingKeys,
	testCtrlCDiscardsThePendingKeysBeforeInterrupting,
	testCtrlCWithoutAnInterruptHandlerStillDiscardsThePendingKeys,
	testCtrlDReachesTheReaderAsEndOfTransmission,
	testCtrlDDoesNotInterrupt};
static const size_t TestQuantity = sizeof(KeyboardDriverTests) / sizeof(KeyboardDriverTests[0]);

static int interrupts;
static char characterSeenByTheHandler;

static void recordTheInterrupt(void) {
	interrupts++;
	characterSeenByTheHandler = keyboardFakeNextCharacter();
}

static inline void givenAKeyboardWithAnInterruptHandler(void);
static inline void givenAKeyboardWithoutAnInterruptHandler(void);

static inline void whenTheKeyboardSends(uint8_t scancode);
static inline void whenCtrlIsHeldWith(uint8_t scancode);

CuSuite *getKeyboardDriverTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, KeyboardDriverTests[i]);

	return suite;
}

void testATypedKeyReachesTheReader(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();

	whenTheKeyboardSends(SCANCODE_A);

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == 'a');
}

void testATypedKeyDoesNotInterrupt(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();

	whenTheKeyboardSends(SCANCODE_A);

	CuAssertIntEquals(cuTest, 0, interrupts);
}

void testCtrlCInterrupts(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();

	whenCtrlIsHeldWith(SCANCODE_C);

	CuAssertIntEquals(cuTest, 1, interrupts);
}

void testCtrlCDoesNotReachTheReader(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();

	whenCtrlIsHeldWith(SCANCODE_C);

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == CHARACTER_FROM_AN_EMPTY_KEYBOARD);
}

void testCtrlCDiscardsThePendingKeys(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();
	whenTheKeyboardSends(SCANCODE_A);
	whenTheKeyboardSends(SCANCODE_A);

	whenCtrlIsHeldWith(SCANCODE_C);

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == CHARACTER_FROM_AN_EMPTY_KEYBOARD);
}

void testCtrlCDiscardsThePendingKeysBeforeInterrupting(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();
	whenTheKeyboardSends(SCANCODE_A);

	whenCtrlIsHeldWith(SCANCODE_C);

	CuAssertTrue(cuTest, characterSeenByTheHandler == CHARACTER_FROM_AN_EMPTY_KEYBOARD);
}

void testCtrlCWithoutAnInterruptHandlerStillDiscardsThePendingKeys(CuTest *const cuTest) {
	givenAKeyboardWithoutAnInterruptHandler();
	whenTheKeyboardSends(SCANCODE_A);

	whenCtrlIsHeldWith(SCANCODE_C);

	CuAssertIntEquals(cuTest, 0, interrupts);
	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == CHARACTER_FROM_AN_EMPTY_KEYBOARD);
}

void testCtrlDReachesTheReaderAsEndOfTransmission(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();

	whenCtrlIsHeldWith(SCANCODE_D);

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == END_OF_TRANSMISSION);
}

void testCtrlDDoesNotInterrupt(CuTest *const cuTest) {
	givenAKeyboardWithAnInterruptHandler();

	whenCtrlIsHeldWith(SCANCODE_D);

	CuAssertIntEquals(cuTest, 0, interrupts);
}

inline void givenAKeyboardWithAnInterruptHandler(void) {
	givenAKeyboardWithoutAnInterruptHandler();
	keyboard_setInterruptHandler(recordTheInterrupt);
}

inline void givenAKeyboardWithoutAnInterruptHandler(void) {
	cpuFakeReset(true);
	keyboardFakeReset(NO_TYPED_INPUT);
	keyboard_setInterruptHandler(NULL);
	whenTheKeyboardSends(SCANCODE_CTRL_RELEASED);
	whenTheKeyboardSends(SCANCODE_LEFT_SHIFT_RELEASED);
	interrupts = 0;
	characterSeenByTheHandler = NOT_SEEN;
}

inline void whenTheKeyboardSends(uint8_t scancode) {
	keyboardFakeSetNextScancode(scancode);
	readKeyboard();
}

inline void whenCtrlIsHeldWith(uint8_t scancode) {
	whenTheKeyboardSends(SCANCODE_CTRL_PRESSED);
	whenTheKeyboardSends(scancode);
}
