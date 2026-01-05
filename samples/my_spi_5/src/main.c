#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>

#define SPI_NODE        DT_NODELABEL(spi1)
#define UART_NODE       DT_CHOSEN(zephyr_console)
#define SPI_MODE_LOOP BIT(3)
static const struct spi_config spi_cfg = {
    .frequency = 1000000,                      // 1 MHz clock
   // .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_MODE_LOOP,

    .slave = 0,                                 // Slave number 0
    .cs = NULL                          // Auto CS handling by driver
};

void main(void)
{
    const struct device *spi_dev = DEVICE_DT_GET(SPI_NODE);
    const struct device *usb_dev = DEVICE_DT_GET(UART_NODE);
    uint8_t ch;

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

    // Wait for terminal connection
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(2000));
    }

    printk("SPI ready for communication...\n");

    uint8_t tx_buf[1];
    uint8_t rx_buf[1];

    struct spi_buf tx = {.buf = tx_buf, .len = sizeof(tx_buf)};
    struct spi_buf rx = {.buf = rx_buf, .len = sizeof(rx_buf)};
    struct spi_buf_set tx_set = {.buffers = &tx, .count = 1};
    struct spi_buf_set rx_set = {.buffers = &rx, .count = 1};

    while (1) {
        // Read character from USB CDC
        if (uart_poll_in(usb_dev, &ch) == 0) {
            tx_buf[0] = ch;

            // SPI Transceive
            int ret = spi_transceive(spi_dev, &spi_cfg, &tx_set, &rx_set);
            if (ret == 0) {
                printk("Transfer successful\n");
                printk("Transferred character: %c\n", tx_buf[0]);
                printk("Received character: %c\n", rx_buf[0]);

                // Send received character back over USB
                uart_poll_out(usb_dev, rx_buf[0]);
                printk("\nLoopback successful\n");
            } else {
                printk("SPI transfer failed: %d\n", ret);
            }
        }

        k_sleep(K_MSEC(100));
    }
}

