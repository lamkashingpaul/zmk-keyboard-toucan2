#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

#include "charging_state.h"

#define CHARGER_SETTLE_TIME K_MSEC(500)
#define CHARGER_POLL_INTERVAL K_SECONDS(1)

// The XIAO's charger chip pulls P0.17 low while it is charging the battery.
static const struct gpio_dt_spec charging_pin = {
    .port = DEVICE_DT_GET(DT_NODELABEL(gpio0)),
    .pin = 17,
    .dt_flags = GPIO_ACTIVE_LOW,
};

static void poll_charger(struct k_work *work) {
    if (!zmk_usb_is_powered()) {
        toucan_set_charging(TOUCAN_THIS_HALF, false);
        return;
    }

    toucan_set_charging(TOUCAN_THIS_HALF, gpio_pin_get_dt(&charging_pin) == 1);
    k_work_schedule(k_work_delayable_from_work(work), CHARGER_POLL_INTERVAL);
}

static K_WORK_DELAYABLE_DEFINE(poll_charger_work, poll_charger);

static int charger_pin_listener(const zmk_event_t *eh) {
    // The charger is unpowered without USB, and could sink the pull-up's current from the battery.
    gpio_flags_t flags = zmk_usb_is_powered() ? (GPIO_INPUT | GPIO_PULL_UP) : GPIO_DISCONNECTED;

    gpio_pin_configure_dt(&charging_pin, flags);
    k_work_reschedule(&poll_charger_work, CHARGER_SETTLE_TIME);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(charger_pin, charger_pin_listener);
ZMK_SUBSCRIPTION(charger_pin, zmk_usb_conn_state_changed);
