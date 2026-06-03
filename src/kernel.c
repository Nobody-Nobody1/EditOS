#include "pymini.h"
#include "textmode.h"

void kernel_main(void) {
    tm_clear(TM_MAKE_ATTR(TM_WHITE, TM_BLUE));

    pymini_init();
    pymini_repl();

    while (1) {}
}