#include <gb/gb.h>
#include "core.h"

void splitshift_run(void) BANKED;

void core_reset_hook(void) {
    core_reset();
}

void main(void) {
    splitshift_run();
}
