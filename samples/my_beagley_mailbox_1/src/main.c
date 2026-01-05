#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/mbox.h>

/* Get RX and TX channels from the mbox_consumer node */
static const struct mbox_dt_spec rx_channel =
    MBOX_DT_SPEC_GET(DT_NODELABEL(mbox_consumer), rx);

static const struct mbox_dt_spec tx_channel =
    MBOX_DT_SPEC_GET(DT_NODELABEL(mbox_consumer), tx);

static void rx_callback(const struct device *dev,
                        mbox_channel_id_t channel_id,
                        void *user_data,
                        struct mbox_msg *msg)
{
    printk("Received message on channel %d: %s\n",
           channel_id, msg && msg->data ? (char *)msg->data : "<empty>");

    /* Echo back */
    int ret = mbox_send_dt(&tx_channel, msg);
    if (ret < 0) {
        printk("Failed to send response (%d)\n", ret);
    }
}

void main(void)
{
    int ret;

    printk("MAIN R5F mailbox example starting...\n");

    if (!device_is_ready(rx_channel.dev)) {
        printk("RX mailbox device not ready\n");
        return;
    }
    if (!device_is_ready(tx_channel.dev)) {
        printk("TX mailbox device not ready\n");
        return;
    }

    /* Register RX callback */
    ret = mbox_register_callback_dt(&rx_channel, rx_callback, NULL);
    if (ret < 0) {
        printk("Could not register RX callback (%d)\n", ret);
        return;
    }

    /* Enable RX */
    ret = mbox_set_enabled_dt(&rx_channel, true);
    if (ret < 0) {
        printk("Could not enable RX channel (%d)\n", ret);
        return;
    }

    /* Periodically send pings */
    while (1) {
        printk("Sending ping on channel %d\n", tx_channel.channel_id);
        ret = mbox_send_dt(&tx_channel, NULL);
        if (ret < 0) {
            printk("Could not send ping (%d)\n", ret);
        }
        k_sleep(K_SECONDS(2));
    }
}

