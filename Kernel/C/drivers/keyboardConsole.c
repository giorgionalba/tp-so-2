#include "drivers/keyboardConsole.h"
#include "drivers/keyboardInput.h"
#include "drivers/videoDriver.h"

static void echoOnScreen(char character) {
	vdPutChar((unsigned char) character);
}

ConsoleIO keyboardConsole(void) {
	return (ConsoleIO){
		.nextKey = keyboardInput_getchar,
		.echo = echoOnScreen};
}
