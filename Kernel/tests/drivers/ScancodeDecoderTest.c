#include <stddef.h>
#include <stdint.h>

#include "drivers/ScancodeDecoderTest.h"
#include "drivers/scancodeDecoder.h"
#include "support/CuTest.h"

#define SCANCODE_A 0x1E
#define SCANCODE_ENTER 0x1C
#define SCANCODE_ONE 0x02
#define SCANCODE_D 0x20
#define SCANCODE_C 0x2E
#define SCANCODE_CTRL_PRESSED 0x1D
#define SCANCODE_CTRL_RELEASED 0x9D
#define SCANCODE_UNMAPPED 0x6F
#define SCANCODE_LEFT_SHIFT_PRESSED 0x2A
#define SCANCODE_RIGHT_SHIFT_PRESSED 0x36
#define SCANCODE_LEFT_SHIFT_RELEASED 0xAA
#define SCANCODE_RIGHT_SHIFT_RELEASED 0xB6
#define SCANCODE_EXTENDED_PREFIX 0xE0
#define SCANCODE_PAUSE_PREFIX 0xE1
#define RELEASE_BIT 0x80

void testALetterIsDecoded(CuTest *const cuTest);
void testEnterIsDecodedAsNewLine(CuTest *const cuTest);
void testShiftedLetterIsUpperCase(CuTest *const cuTest);
void testShiftedDigitGivesItsSymbol(CuTest *const cuTest);
void testRightShiftAlsoShifts(CuTest *const cuTest);
void testReleasingShiftGoesBackToLowerCase(CuTest *const cuTest);
void testReleasingTheRightShiftGoesBackToLowerCase(CuTest *const cuTest);
void testPressingShiftProducesNoCharacter(CuTest *const cuTest);
void testKeyReleaseProducesNoCharacter(CuTest *const cuTest);
void testExtendedPrefixProducesNoCharacter(CuTest *const cuTest);
void testPausePrefixProducesNoCharacter(CuTest *const cuTest);
void testUnmappedScancodeProducesNoCharacter(CuTest *const cuTest);
void testTwoDecodersDoNotShareTheShiftState(CuTest *const cuTest);
void testCtrlDProducesEndOfTransmission(CuTest *const cuTest);
void testDWithoutCtrlIsALetter(CuTest *const cuTest);
void testPressingCtrlProducesNoCharacter(CuTest *const cuTest);
void testReleasingCtrlGoesBackToLetters(CuTest *const cuTest);
void testShiftedCtrlDProducesEndOfTransmission(CuTest *const cuTest);
void testTwoDecodersDoNotShareTheCtrlState(CuTest *const cuTest);
void testCtrlCProducesEndOfText(CuTest *const cuTest);
void testCWithoutCtrlIsALetter(CuTest *const cuTest);
void testReleasingCtrlGoesBackToTheLetterC(CuTest *const cuTest);
void testShiftedCtrlCProducesEndOfText(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ScancodeDecoderTests[] = {
	testALetterIsDecoded,
	testEnterIsDecodedAsNewLine,
	testShiftedLetterIsUpperCase,
	testShiftedDigitGivesItsSymbol,
	testRightShiftAlsoShifts,
	testReleasingShiftGoesBackToLowerCase,
	testReleasingTheRightShiftGoesBackToLowerCase,
	testPressingShiftProducesNoCharacter,
	testKeyReleaseProducesNoCharacter,
	testExtendedPrefixProducesNoCharacter,
	testPausePrefixProducesNoCharacter,
	testUnmappedScancodeProducesNoCharacter,
	testTwoDecodersDoNotShareTheShiftState,
	testCtrlDProducesEndOfTransmission,
	testDWithoutCtrlIsALetter,
	testPressingCtrlProducesNoCharacter,
	testReleasingCtrlGoesBackToLetters,
	testShiftedCtrlDProducesEndOfTransmission,
	testTwoDecodersDoNotShareTheCtrlState,
	testCtrlCProducesEndOfText,
	testCWithoutCtrlIsALetter,
	testReleasingCtrlGoesBackToTheLetterC,
	testShiftedCtrlCProducesEndOfText};
static const size_t TestQuantity = sizeof(ScancodeDecoderTests) / sizeof(ScancodeDecoderTests[0]);

static ScancodeDecoder decoder;
static char decoded;

static inline void givenANewDecoder(void);

static inline void whenTheKeyIsPressed(uint8_t scancode);

CuSuite *getScancodeDecoderTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ScancodeDecoderTests[i]);

	return suite;
}

void testALetterIsDecoded(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_A);

	CuAssertTrue(cuTest, decoded == 'a');
}

void testEnterIsDecodedAsNewLine(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_ENTER);

	CuAssertTrue(cuTest, decoded == '\n');
}

void testShiftedLetterIsUpperCase(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_PRESSED);

	whenTheKeyIsPressed(SCANCODE_A);

	CuAssertTrue(cuTest, decoded == 'A');
}

void testShiftedDigitGivesItsSymbol(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_PRESSED);

	whenTheKeyIsPressed(SCANCODE_ONE);

	CuAssertTrue(cuTest, decoded == '!');
}

void testRightShiftAlsoShifts(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_RIGHT_SHIFT_PRESSED);

	whenTheKeyIsPressed(SCANCODE_A);

	CuAssertTrue(cuTest, decoded == 'A');
}

void testReleasingShiftGoesBackToLowerCase(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_PRESSED);
	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_RELEASED);

	whenTheKeyIsPressed(SCANCODE_A);

	CuAssertTrue(cuTest, decoded == 'a');
}

void testReleasingTheRightShiftGoesBackToLowerCase(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_RIGHT_SHIFT_PRESSED);
	whenTheKeyIsPressed(SCANCODE_RIGHT_SHIFT_RELEASED);

	whenTheKeyIsPressed(SCANCODE_A);

	CuAssertTrue(cuTest, decoded == 'a');
}

void testPressingShiftProducesNoCharacter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_PRESSED);

	CuAssertTrue(cuTest, decoded == NO_CHARACTER);
}

void testKeyReleaseProducesNoCharacter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_A | RELEASE_BIT);

	CuAssertTrue(cuTest, decoded == NO_CHARACTER);
}

void testExtendedPrefixProducesNoCharacter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_EXTENDED_PREFIX);

	CuAssertTrue(cuTest, decoded == NO_CHARACTER);
}

void testPausePrefixProducesNoCharacter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_PAUSE_PREFIX);

	CuAssertTrue(cuTest, decoded == NO_CHARACTER);
}

void testUnmappedScancodeProducesNoCharacter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_UNMAPPED);

	CuAssertTrue(cuTest, decoded == NO_CHARACTER);
}

void testTwoDecodersDoNotShareTheShiftState(CuTest *const cuTest) {
	ScancodeDecoder shifted = {.shiftPressed = false, .ctrlPressed = false};
	ScancodeDecoder plain = {.shiftPressed = false, .ctrlPressed = false};
	scancodeDecoder_feed(&shifted, SCANCODE_LEFT_SHIFT_PRESSED);

	CuAssertTrue(cuTest, scancodeDecoder_feed(&shifted, SCANCODE_A) == 'A');
	CuAssertTrue(cuTest, scancodeDecoder_feed(&plain, SCANCODE_A) == 'a');
}

void testCtrlDProducesEndOfTransmission(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);

	whenTheKeyIsPressed(SCANCODE_D);

	CuAssertTrue(cuTest, decoded == END_OF_TRANSMISSION);
}

void testDWithoutCtrlIsALetter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_D);

	CuAssertTrue(cuTest, decoded == 'd');
}

void testPressingCtrlProducesNoCharacter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);

	CuAssertTrue(cuTest, decoded == NO_CHARACTER);
}

void testReleasingCtrlGoesBackToLetters(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);
	whenTheKeyIsPressed(SCANCODE_CTRL_RELEASED);

	whenTheKeyIsPressed(SCANCODE_D);

	CuAssertTrue(cuTest, decoded == 'd');
}

void testShiftedCtrlDProducesEndOfTransmission(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_PRESSED);
	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);

	whenTheKeyIsPressed(SCANCODE_D);

	CuAssertTrue(cuTest, decoded == END_OF_TRANSMISSION);
}

void testTwoDecodersDoNotShareTheCtrlState(CuTest *const cuTest) {
	ScancodeDecoder withCtrl = {.shiftPressed = false, .ctrlPressed = false};
	ScancodeDecoder plain = {.shiftPressed = false, .ctrlPressed = false};
	scancodeDecoder_feed(&withCtrl, SCANCODE_CTRL_PRESSED);

	CuAssertTrue(cuTest, scancodeDecoder_feed(&withCtrl, SCANCODE_D) == END_OF_TRANSMISSION);
	CuAssertTrue(cuTest, scancodeDecoder_feed(&plain, SCANCODE_D) == 'd');
}

void testCtrlCProducesEndOfText(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);

	whenTheKeyIsPressed(SCANCODE_C);

	CuAssertTrue(cuTest, decoded == END_OF_TEXT);
}

void testCWithoutCtrlIsALetter(CuTest *const cuTest) {
	givenANewDecoder();

	whenTheKeyIsPressed(SCANCODE_C);

	CuAssertTrue(cuTest, decoded == 'c');
}

void testReleasingCtrlGoesBackToTheLetterC(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);
	whenTheKeyIsPressed(SCANCODE_CTRL_RELEASED);

	whenTheKeyIsPressed(SCANCODE_C);

	CuAssertTrue(cuTest, decoded == 'c');
}

void testShiftedCtrlCProducesEndOfText(CuTest *const cuTest) {
	givenANewDecoder();
	whenTheKeyIsPressed(SCANCODE_LEFT_SHIFT_PRESSED);
	whenTheKeyIsPressed(SCANCODE_CTRL_PRESSED);

	whenTheKeyIsPressed(SCANCODE_C);

	CuAssertTrue(cuTest, decoded == END_OF_TEXT);
}

inline void givenANewDecoder(void) {
	decoder = (ScancodeDecoder){.shiftPressed = false, .ctrlPressed = false};
}

inline void whenTheKeyIsPressed(uint8_t scancode) {
	decoded = scancodeDecoder_feed(&decoder, scancode);
}
