#if 1

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <string.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/hci.h>

#define TARGET_DEVICE_NAME "ble"

static struct bt_conn *default_conn;
static bt_addr_le_t target_addr;
static bool device_found_flag;

/* Forward declaration */
static int scan_start(void);

/* ===================== SMP / AUTH (JUST WORKS) ===================== */

static void auth_cancel(struct bt_conn *conn)
{
    printk("Pairing cancelled\n");
}

static void pairing_confirm(struct bt_conn *conn)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    printk("Just Works pairing confirm for %s\n", addr);

    /* REQUIRED for Just Works */
    bt_conn_auth_pairing_confirm(conn);
}


static struct bt_conn_auth_cb auth_cb = {
    .pairing_confirm = pairing_confirm,
    .cancel = auth_cancel,
};


/* ===================== CONNECTION CALLBACKS ===================== */

static void security_changed(struct bt_conn *conn, bt_security_t level,
                             enum bt_security_err err)
{
    printk("Security changed: level %d err %d\n", level, err);
}

static void connected(struct bt_conn *conn, uint8_t conn_err)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    if (conn_err) {
        printk("Connection failed (%u)\n", conn_err);
        bt_conn_unref(default_conn);
        default_conn = NULL;
        device_found_flag = false;
        scan_start();
        return;
    }

    printk("Connected to %s\n", addr);

    /* Trigger Just Works pairing (Security Level 2) */
    bt_conn_set_security(conn, BT_SECURITY_L2);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    printk("Disconnected (reason 0x%02x)\n", reason);

    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }

    device_found_flag = false;
    scan_start();
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
    .security_changed = security_changed,
};

/* ===================== SCAN / ADV PARSING ===================== */

static bool check_device_name(struct bt_data *data, void *user_data)
{
    char *name = user_data;
    uint8_t len;

    if (data->type == BT_DATA_NAME_COMPLETE ||
        data->type == BT_DATA_NAME_SHORTENED) {

        len = MIN(data->data_len, 30);
        memcpy(name, data->data, len);
        name[len] = '\0';
        return false; /* Stop parsing */
    }

    return true;
}

static void device_found(const bt_addr_le_t *addr, int8_t rssi,
                         uint8_t type, struct net_buf_simple *ad)
{
    char name[31] = {0};

    if (device_found_flag) {
        return;
    }

    if (type != BT_GAP_ADV_TYPE_ADV_IND &&
        type != BT_GAP_ADV_TYPE_ADV_DIRECT_IND &&
        type != BT_GAP_ADV_TYPE_ADV_SCAN_IND) {
        return;
    }

    bt_data_parse(ad, check_device_name, name);

    if (strcmp(name, TARGET_DEVICE_NAME) == 0) {
        char addr_str[BT_ADDR_LE_STR_LEN];

        bt_addr_le_to_str(addr, addr_str, sizeof(addr_str));
        printk("Found target %s (RSSI %d)\n", addr_str, rssi);

        device_found_flag = true;
        bt_le_scan_stop();
        bt_addr_le_copy(&target_addr, addr);

        if (bt_conn_le_create(&target_addr,
                              BT_CONN_LE_CREATE_CONN,
                              BT_LE_CONN_PARAM_DEFAULT,
                              &default_conn)) {
            printk("Connection failed\n");
            device_found_flag = false;
            scan_start();
        }
    }
}

static int scan_start(void)
{
    struct bt_le_scan_param scan_param = {
        .type     = BT_LE_SCAN_TYPE_ACTIVE,
        .options  = BT_LE_SCAN_OPT_FILTER_DUPLICATE,
        .interval = 0x0050,
        .window   = 0x0030,
    };

    printk("Scanning...\n");
    return bt_le_scan_start(&scan_param, device_found);
}

/* ===================== MAIN ===================== */

int main(void)
{
    int err;

    printk("BLE Central + Just Works Pairing\n");

    err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (%d)\n", err);
        return 0;
    }

    printk("Bluetooth initialized\n");

    bt_conn_auth_cb_register(&auth_cb);

    scan_start();

    while (1) {
        k_sleep(K_SECONDS(1));
    }

    return 0;
}
#endif


#if 0
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>

#define TARGET_DEVICE_NAME "ble"

static struct bt_conn *default_conn;
static bt_addr_le_t target_addr;
static bool device_found_flag = false;

/* Forward declaration */
static int scan_start(void);

/* Connected callback */
static void connected(struct bt_conn *conn, uint8_t conn_err)
{
    if (conn_err) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
        device_found_flag = false;
        scan_start();
        return;
    }

    printk("Connected, requesting security\n");

    /* Trigger Just Works pairing */
    bt_conn_set_security(conn, BT_SECURITY_L2);
}


/* Disconnected callback */
static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));


    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }

    device_found_flag = false;
    
    scan_start();
}

/* Parse advertisement data for device name */
static bool check_device_name(struct bt_data *data, void *user_data)
{
    char *name = user_data;
    uint8_t len;

    switch (data->type) {
    case BT_DATA_NAME_SHORTENED:
    case BT_DATA_NAME_COMPLETE:
        len = MIN(data->data_len, 30);
        memcpy(name, data->data, len);
        name[len] = '\0';
        return false;  // Stop parsing
    default:
        return true;   // Continue parsing
    }
}

/* Device found callback */
static void device_found(const bt_addr_le_t *addr, int8_t rssi, uint8_t type,
                         struct net_buf_simple *ad)
{
    char dev[BT_ADDR_LE_STR_LEN];
    char name[31] = {0};
    int err;

    if (device_found_flag) {
        return;  // Already found and connecting
    }

    // Parse advertising data for device name
    bt_data_parse(ad, check_device_name, name);

    // Check if this is our target device
    if (strlen(name) > 0 && strcmp(name, TARGET_DEVICE_NAME) == 0) {
        bt_addr_le_to_str(addr, dev, sizeof(dev));

        // Stop scanning
        bt_le_scan_stop();
        device_found_flag = true;

        // Save address for connection
        bt_addr_le_copy(&target_addr, addr);

        
        err = bt_conn_le_create(&target_addr, BT_CONN_LE_CREATE_CONN,
                               BT_LE_CONN_PARAM_DEFAULT, &default_conn);
        if (err) {
            device_found_flag = false;
            scan_start();
        }
    }
}

/* Start scanning */
static int scan_start(void)
{
    struct bt_le_scan_param scan_param = {
        .type       = BT_LE_SCAN_TYPE_ACTIVE,
        .options    = BT_LE_SCAN_OPT_FILTER_DUPLICATE,
        .interval   = 0x0050,  // 50ms
        .window     = 0x0030,  // 30ms
    };

    return bt_le_scan_start(&scan_param, device_found);
}

/* Connection callbacks */
BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected    = connected,
    .disconnected = disconnected,
};
/* ---------- Authentication callbacks (Just Works) ---------- */

static void auth_pairing_confirm(struct bt_conn *conn)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    printk("Just Works pairing confirmed with %s\n", addr);

    /* Accept pairing automatically */
    bt_conn_auth_pairing_confirm(conn);
}


static struct bt_conn_auth_cb auth_cb = {
    .pairing_confirm = auth_pairing_confirm,  // Just Works
};

/* Main entry */
int main(void)
{
   // const struct device *dev;
    int err;
    /* Bluetooth init */
    err = bt_enable(NULL);
    if (err) {
        return 0;
    }
    /* Register authentication callbacks */
    bt_conn_auth_cb_register(&auth_cb);

    /* Start scanning */
    err = scan_start();
    if (err) {
        return 0;
    }

    /* Main loop - just keep running */
    while (1) {
        k_msleep(1000);
    }

    return 0;
}
#endif
