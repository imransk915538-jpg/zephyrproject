#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>

#define SPI_NODE        DT_NODELABEL(spi0)
#define UART_NODE       DT_CHOSEN(zephyr_console)

static const struct spi_config spi_cfg = {
    .frequency = 1000000,  // 1 MHz
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_MODE_CPOL | SPI_MODE_CPHA | SPI_OP_MODE_SLAVE,
    .slave = 1,
    .cs = NULL,
};

void main(void)
{
    const struct device *spi_dev = DEVICE_DT_GET(SPI_NODE);
    const struct device *usb_dev = DEVICE_DT_GET(UART_NODE);

    if (!device_is_ready(spi_dev)) {
        printk("SPI device not ready!\n");
        return;
    }

    if (!device_is_ready(usb_dev)) {
        printk("USB device not ready!\n");
        return;
    }

    if (usb_enable(NULL) != 0) {
        printk("Failed to enable USB\n");
        return;
    }

    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(2000));
    }

    printk("SPI Slave ready for communication...\n");

    uint8_t tx_buf[50] = "Hi from Slave";
    uint8_t rx_buf[50] = {0};

    struct spi_buf tx = {.buf = tx_buf, .len = sizeof(tx_buf)};
    struct spi_buf rx = {.buf = rx_buf, .len = sizeof(rx_buf)};
    struct spi_buf_set tx_set = {.buffers = &tx, .count = 1};
    struct spi_buf_set rx_set = {.buffers = &rx, .count = 1};

    while (1) {
/*        int ret = spi_transceive(spi_dev, &spi_cfg, &tx_set, &rx_set);
        if (ret == 0) {
            printk("Slave: Received -> %s\n", rx_buf);
            printk("Slave: Sent -> %s\n", tx_buf);
        } else {
          printk("SPI transceive failed: %d\n", ret);
        }*/
	int ret = spi_read(spi_dev, &spi_cfg, &rx_set); // Use spi_read instead
    if (ret == 0) {
        printk("Slave: Received -> %s\n", rx_buf);
    } else {
        printk("SPI read failed: %d\n", ret);
    }

        k_sleep(K_MSEC(1000));
    }
}

