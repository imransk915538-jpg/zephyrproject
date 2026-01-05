#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/mbox.h>
#include <string.h>

/* Devicetree mailbox spec */
#define MBX_SPEC MBOX_DT_SPEC_GET(DT_NODELABEL(mailbox0_cluster3), mbox_main_r5_0)

static void mbox_cb(const struct device *dev,
                    mbox_channel_id_t channel_id,
                    void *user_data,
                    struct mbox_msg *msg)
{
    printk("Received message: %s\n", (char *)msg->data);

    /* Echo back */
    int ret = mbox_send(dev, channel_id, msg);
    if (ret) {
        printk("Failed to send mailbox message: %d\n", ret);
    }
}

void main(void)
{
    const struct device *mbx = MBX_SPEC.dev;
    mbox_channel_id_t ch = MBX_SPEC.channel_id;

    if (!device_is_ready(mbx)) {
        printk("Mailbox device not ready\n");
        return;
    }

    printk("MAIN R5F RPMsg example starting...\n");

    /* Register callback and enable channel */
    mbox_register_callback(mbx, ch, mbox_cb, NULL);
    mbox_set_enabled(mbx, ch, true);

    while (1) {
        k_sleep(K_SECONDS(1));
    }
}

