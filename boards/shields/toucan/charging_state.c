#include <zephyr/kernel.h>

#include "charging_state.h"

ZMK_EVENT_IMPL(toucan_charging_state_changed);

static struct toucan_charging_state_changed charging_state;

struct toucan_charging_state_changed toucan_charging_state(void) { return charging_state; }

void toucan_set_charging(enum toucan_half half, bool charging) {
    bool *half_charging = half == TOUCAN_HALF_LEFT ? &charging_state.left : &charging_state.right;

    if (*half_charging == charging) {
        return;
    }

    *half_charging = charging;
    raise_toucan_charging_state_changed(charging_state);
}
