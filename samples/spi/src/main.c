#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>

#define SPI_NODE DT_NODELABEL(spi0)  // SPI0 from DTS
#define UART_NODE DT_CHOSEN(zephyr_console)
static struct spi_cs_control spi_cs = {
    .gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(spi0), cs_gpios),
    .delay = 0, // No delay before or after transfer
};

static const struct spi_config spi_cfg = {
    .frequency = 1000000,
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
    .slave = 0,
    .cs = &spi_cs, // Driver manages CS
};


void main(void) {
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

    usb_enable(NULL); // Enable USB

    uint8_t tx_buf[] = "Hello";  // SPI Command (Example)
    uint8_t rx_buf[5] = {0};

    struct spi_buf tx = {.buf = tx_buf, .len = sizeof(tx_buf)};
    struct spi_buf rx = {.buf = rx_buf, .len = sizeof(rx_buf)};
    struct spi_buf_set tx_set = {.buffers = &tx, .count = 1};
    struct spi_buf_set rx_set = {.buffers = &rx, .count = 1};

    while (1) {
        int ret = spi_transceive(spi_dev, &spi_cfg, &tx_set, &rx_set);
        if (ret == 0) {
            printk("SPI Success! Data: %02X %02X %02X\n", rx_buf[0], rx_buf[1], rx_buf[2]);

            
	    // Send "HELLO" over USB CDC
            for (int i = 0; i < 5; i++) {
                uart_poll_out(usb_dev, rx_buf[i]);
            }
            uart_poll_out(usb_dev, '\n'); // Newline for readability
        } else {
            printk("SPI Error: %d\n", ret);
        }

        k_sleep(K_SECONDS(1));
    }
}

