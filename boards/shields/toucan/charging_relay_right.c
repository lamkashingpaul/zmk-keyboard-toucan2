#include <zephyr/bluetooth/gatt.h>
#include <zephyr/kernel.h>

#include <zmk/workqueue.h>

#include "charging_relay.h"
#include "charging_state.h"

static ssize_t read_charging(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf,
                             uint16_t len, uint16_t offset) {
    uint8_t charging = toucan_charging_state().right;

    return bt_gatt_attr_read(conn, attr, buf, len, offset, &charging, sizeof(charging));
}

// Services are laid out by name. This one must sort after ZMK's split_svc, so that it does not shift the
// handles that existing pairings between the halves have stored.
BT_GATT_SERVICE_DEFINE(
    toucan_charging_svc, BT_GATT_PRIMARY_SERVICE(BT_UUID_DECLARE_128(TOUCAN_CHARGING_SERVICE_UUID)),
    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_128(TOUCAN_CHARGING_STATE_UUID),
                           BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY, BT_GATT_PERM_READ_ENCRYPT,
                           read_charging, NULL, NULL),
    BT_GATT_CCC(NULL, BT_GATT_PERM_READ_ENCRYPT | BT_GATT_PERM_WRITE_ENCRYPT), );

static void notify_charging(struct k_work *work) {
    uint8_t charging = toucan_charging_state().right;

    bt_gatt_notify(NULL, &toucan_charging_svc.attrs[1], &charging, sizeof(charging));
}

static K_WORK_DEFINE(notify_charging_work, notify_charging);

static int charging_relay_listener(const zmk_event_t *eh) {
    k_work_submit_to_queue(zmk_workqueue_lowprio_work_q(), &notify_charging_work);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(charging_relay, charging_relay_listener);
ZMK_SUBSCRIPTION(charging_relay, toucan_charging_state_changed);
