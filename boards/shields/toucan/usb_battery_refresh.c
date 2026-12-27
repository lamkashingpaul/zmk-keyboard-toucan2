#include <zephyr/kernel.h>

#include <zmk/event_manager.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#include <zmk/workqueue.h>

// ZMK stops its own battery timer when idle, even on USB, and has no public call to request a reading.
// This is the work item from ZMK's app/src/battery.c; reusing it keeps ZMK's cached level in step.
extern struct k_work battery_work;

static void refresh_battery_while_usb_powered(struct k_work *work) {
    k_work_submit_to_queue(zmk_workqueue_lowprio_work_q(), &battery_work);

    if (!zmk_usb_is_powered()) {
        return;
    }

    k_work_schedule(k_work_delayable_from_work(work), K_SECONDS(CONFIG_ZMK_BATTERY_REPORT_INTERVAL));
}

static K_WORK_DELAYABLE_DEFINE(usb_battery_refresh_work, refresh_battery_while_usb_powered);

static int usb_battery_refresh_listener(const zmk_event_t *eh) {
    k_work_reschedule(&usb_battery_refresh_work, K_NO_WAIT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(usb_battery_refresh, usb_battery_refresh_listener);
ZMK_SUBSCRIPTION(usb_battery_refresh, zmk_usb_conn_state_changed);
