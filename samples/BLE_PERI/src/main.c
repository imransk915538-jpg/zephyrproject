#if 0
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>

static struct bt_conn *current_conn = NULL;

static void connected(struct bt_conn *conn, uint8_t err)
{
    char addr[BT_ADDR_LE_STR_LEN];
    
    if (err) {
        printk("Connection failed: err 0x%02x\n", err);
        return;
    }
    
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    printk("\n=== Central Connected ===\n");
    printk("Address: %s\n", addr);
    printk("=========================\n\n");
    
    current_conn = bt_conn_ref(conn);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];
    
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    printk("\n=== Disconnected ===\n");
    printk("Address: %s\n", addr);
    printk("Reason: 0x%02x\n", reason);
    printk("====================\n\n");
    
    if (current_conn) {
        bt_conn_unref(current_conn);
        current_conn = NULL;
    }
    
    printk("Restarting advertising...\n");
}

BT_CONN_CB_DEFINE(conn_cb) = {
    .connected = connected,
    .disconnected = disconnected,
};

void main(void)
{
    int err;
    
    /* Enable USB CDC console */
    const struct device *usb_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    if (usb_enable(NULL)) {
        printk("USB enable failed\n");
    }
    
    k_msleep(1000);  // Wait for USB enumeration
    
    printk("\n\n");
    printk("========================================\n");
    printk("   BLE Peripheral - GHOST\n");
    printk("   No Security/Pairing\n");
    printk("========================================\n");
    
    err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return;
    }
    
    printk("Bluetooth initialized\n");
    
    /* Advertising data with device name in advertising packet */
    const struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
        BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
                sizeof(CONFIG_BT_DEVICE_NAME) - 1),
    };
    
    /* Connectable advertising */
    struct bt_le_adv_param adv_param = {
        .options = BT_LE_ADV_OPT_CONNECTABLE,
        .interval_min = BT_GAP_ADV_FAST_INT_MIN_2,
        .interval_max = BT_GAP_ADV_FAST_INT_MAX_2,
    };
    
    err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        printk("Advertising failed to start (err %d)\n", err);
        return;
    }
    
    printk("Advertising started: %s\n", CONFIG_BT_DEVICE_NAME);
    printk("Waiting for connection...\n\n");
    
    /* Main loop - auto-restart advertising on disconnect */
    while (1) {
        k_msleep(1000);
        
        if (!current_conn) {
            err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
            if (err && err != -EALREADY) {
                printk("Restart advertising failed (err %d)\n", err);
            }
        }
    }
}
#endif


// ------------------------------------ Code for just works -------------------------------------------------------------------
#if 1
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>

static struct bt_conn *current_conn = NULL;

/* Auth callbacks for Just Works */
static void auth_cancel(struct bt_conn *conn)
{
    printk("Pairing cancelled\n");
}

static void pairing_complete(struct bt_conn *conn, bool bonded)
{
    printk("Pairing complete %s\n", bonded ? "(bonded)" : "(not bonded)");
}

static void pairing_failed(struct bt_conn *conn, enum bt_security_err reason)
{
    printk("Pairing failed (reason %d)\n", reason);
}

static struct bt_conn_auth_cb auth_cb = {
    .cancel = auth_cancel,
};

static struct bt_conn_auth_info_cb auth_info_cb = {
    .pairing_complete = pairing_complete,
    .pairing_failed = pairing_failed,
};

static void security_changed(struct bt_conn *conn, bt_security_t level,
                            enum bt_security_err err)
{
    if (err) {
        printk("Security failed: level %u err %d\n", level, err);
    } else {
        printk("Security level changed: %u (Just Works)\n", level);
    }
}

static void connected(struct bt_conn *conn, uint8_t err)
{
    char addr[BT_ADDR_LE_STR_LEN];

    if (err) {
        printk("Connection failed: err 0x%02x\n", err);
        return;
    }

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    printk("\n=== Central Connected ===\n");
    printk("Address: %s\n", addr);
    printk("=========================\n\n");

    current_conn = bt_conn_ref(conn);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];

    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    printk("\n=== Disconnected ===\n");
    printk("Address: %s\n", addr);
    printk("Reason: 0x%02x\n", reason);
    printk("====================\n\n");

    if (current_conn) {
        bt_conn_unref(current_conn);
        current_conn = NULL;
    }

    printk("Restarting advertising...\n");
}

BT_CONN_CB_DEFINE(conn_cb) = {
    .connected = connected,
    .disconnected = disconnected,
    .security_changed = security_changed,
};

void main(void)
{
    int err;

    /* Enable USB CDC console */
    const struct device *usb_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    if (usb_enable(NULL)) {
        printk("USB enable failed\n");
    }

    k_msleep(1000);

    printk("\n\n");
    printk("========================================\n");
    printk("   BLE Peripheral - ble\n");
    printk("   Security: Just Works SMP\n");
    printk("========================================\n");

    err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return;
    }

    printk("Bluetooth initialized\n");

    /* Register auth callbacks */
    bt_conn_auth_cb_register(&auth_cb);
    bt_conn_auth_info_cb_register(&auth_info_cb);
    printk("Just Works SMP auth callbacks registered\n");

    /* Advertising data */
/*    const struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
        BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
                sizeof(CONFIG_BT_DEVICE_NAME) - 1),
    };

    static const struct bt_le_adv_param adv_param =
    BT_LE_ADV_PARAM(
        BT_LE_ADV_OPT_CONNECTABLE | BT_LE_ADV_OPT_USE_NAME,
        BT_GAP_ADV_FAST_INT_MIN_2,
        BT_GAP_ADV_FAST_INT_MAX_2,
        NULL
    );
*/static const struct bt_le_adv_param adv_param = BT_LE_ADV_DIR;

static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
            sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};
    static const struct bt_le_adv_param adv_param = BT_LE_ADV_CONN_NAME;

    err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        printk("Advertising failed (err %d)\n", err);
        return;
    }

    printk("Advertising started: %s\n", CONFIG_BT_DEVICE_NAME);
    printk("Waiting for connection...\n\n");

    while (1) {
        k_msleep(1000);

        if (!current_conn) {
            err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
            if (err && err != -EALREADY) {
                printk("Restart advertising failed (err %d)\n", err);
            }
        }
    }
}
#endif
