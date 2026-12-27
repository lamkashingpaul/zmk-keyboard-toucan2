#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "charging_relay.h"
#include "charging_state.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static const struct bt_uuid_128 charging_state_uuid =
    BT_UUID_INIT_128(TOUCAN_CHARGING_STATE_UUID);

static struct bt_conn *right_half;
static struct bt_gatt_discover_params discover_params;
static struct bt_gatt_discover_params ccc_discover_params;
static struct bt_gatt_subscribe_params subscribe_params;
static struct bt_gatt_read_params read_params;

static bool right_half_charging;

static void publish_right_half_charging(struct k_work *work) {
    toucan_set_charging(TOUCAN_HALF_RIGHT, right_half_charging);
}

static K_WORK_DEFINE(publish_right_half_charging_work, publish_right_half_charging);

static void update_right_half_charging(bool charging) {
    right_half_charging = charging;
    k_work_submit(&publish_right_half_charging_work);
}

static uint8_t on_charging_notified(struct bt_conn *conn, struct bt_gatt_subscribe_params *params,
                                    const void *data, uint16_t length) {
    if (data == NULL) {
        return BT_GATT_ITER_STOP;
    }

    if (length > 0) {
        update_right_half_charging(*(const uint8_t *)data);
    }

    return BT_GATT_ITER_CONTINUE;
}

static uint8_t on_charging_read(struct bt_conn *conn, uint8_t err,
                                struct bt_gatt_read_params *params, const void *data,
                                uint16_t length) {
    if (err || data == NULL || length == 0) {
        return BT_GATT_ITER_STOP;
    }

    update_right_half_charging(*(const uint8_t *)data);
    return BT_GATT_ITER_STOP;
}

static uint8_t on_charging_discovered(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                                      struct bt_gatt_discover_params *params) {
    if (attr == NULL) {
        LOG_WRN("The right half's firmware does not report charging");
        return BT_GATT_ITER_STOP;
    }

    uint16_t value_handle = bt_gatt_attr_value_handle(attr);

    ccc_discover_params = (struct bt_gatt_discover_params){0};
    subscribe_params = (struct bt_gatt_subscribe_params){
        .notify = on_charging_notified,
        .value = BT_GATT_CCC_NOTIFY,
        .value_handle = value_handle,
        .disc_params = &ccc_discover_params,
        .end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE,
    };
    atomic_set_bit(subscribe_params.flags, BT_GATT_SUBSCRIBE_FLAG_VOLATILE);

    int err = bt_gatt_subscribe(conn, &subscribe_params);
    if (err) {
        LOG_ERR("Failed to subscribe to the right half's charging state (%d)", err);
    }

    read_params = (struct bt_gatt_read_params){
        .func = on_charging_read,
        .handle_count = 1,
        .single = {.handle = value_handle},
    };

    err = bt_gatt_read(conn, &read_params);
    if (err) {
        LOG_ERR("Failed to read the right half's charging state (%d)", err);
    }

    return BT_GATT_ITER_STOP;
}

static bool is_split_link(struct bt_conn *conn) {
    struct bt_conn_info info;

    return bt_conn_get_info(conn, &info) == 0 && info.role == BT_CONN_ROLE_CENTRAL;
}

static void on_security_changed(struct bt_conn *conn, bt_security_t level,
                                enum bt_security_err err) {
    if (err || level < BT_SECURITY_L2 || right_half != NULL || !is_split_link(conn)) {
        return;
    }

    discover_params = (struct bt_gatt_discover_params){
        .uuid = &charging_state_uuid.uuid,
        .func = on_charging_discovered,
        .start_handle = BT_ATT_FIRST_ATTRIBUTE_HANDLE,
        .end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE,
        .type = BT_GATT_DISCOVER_CHARACTERISTIC,
    };

    int discover_err = bt_gatt_discover(conn, &discover_params);
    if (discover_err) {
        LOG_ERR("Failed to look up the right half's charging state (%d)", discover_err);
        return;
    }

    right_half = conn;
}

static void on_disconnected(struct bt_conn *conn, uint8_t reason) {
    if (conn != right_half) {
        return;
    }

    right_half = NULL;
    update_right_half_charging(false);
}

BT_CONN_CB_DEFINE(charging_relay_conn_callbacks) = {
    .security_changed = on_security_changed,
    .disconnected = on_disconnected,
};
