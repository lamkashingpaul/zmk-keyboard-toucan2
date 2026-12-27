#pragma once

#include <stdbool.h>
#include <zmk/event_manager.h>

enum toucan_half {
    TOUCAN_HALF_LEFT,
    TOUCAN_HALF_RIGHT,
};

#define TOUCAN_THIS_HALF                                                                           \
    (IS_ENABLED(CONFIG_SHIELD_TOUCAN_LEFT) ? TOUCAN_HALF_LEFT : TOUCAN_HALF_RIGHT)

struct toucan_charging_state_changed {
    bool left;
    bool right;
};

ZMK_EVENT_DECLARE(toucan_charging_state_changed);

struct toucan_charging_state_changed toucan_charging_state(void);

/* Call from the system work queue: ZMK event listeners expect to run there. */
void toucan_set_charging(enum toucan_half half, bool charging);
