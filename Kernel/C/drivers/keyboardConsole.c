#include "drivers/keyboardConsole.h"
#include "drivers/keyboardInput.h"
#include "drivers/videoDriver.h"
#include "process/processManager.h"
#include "process/scheduler.h"

static void echoOnScreen(char character) {
	vdPutChar((unsigned char) character, processManager_fontColorOf(scheduler_getCurrentPid()));
}

ConsoleIO keyboardConsole(void) {
	return (ConsoleIO){
		.nextKey = keyboardInput_getchar,
		.echo = echoOnScreen};
}
