#pragma once

// True while the BOOTSEL button is held. Takes tens of microseconds with
// interrupts off.
bool bootsel_pressed();
