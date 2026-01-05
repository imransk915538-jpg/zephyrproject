#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/sys_io.h>

#define SPI_BASE_ADDR   0x40040000
#define SSPCR1_OFFSET   0x004
#define SSPCR1_LBM      (1 << 0)  // Bit 0 = Enable loopback
#define SPI_NODE        DT_NODELABEL(spi1)
#define UART_NODE       DT_CHOSEN(zephyr_console)

int flag = 0;

// Enable SPI internal loopback
void loop_back(void)
{
    uint32_t reg = sys_read32(SPI_BASE_ADDR + SSPCR1_OFFSET);
    printk("Before Loopback Enable: 0x%08X\n", reg);

    reg |= SSPCR1_LBM;
    sys_write32(reg, SPI_BASE_ADDR + SSPCR1_OFFSET);

    reg = sys_read32(SPI_BASE_ADDR + SSPCR1_OFFSET);
    printk("After Loopback Enable: 0x%08X\n", reg);

    printk("Loopback enabled\n");
    flag = 1;
}

// SPI Configuration
static const struct spi_config spi_cfg = {
    .frequency = 1000000,  // 1 MHz
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_MODE_CPOL | SPI_MODE_CPHA,
    .slave = 0,
    .cs = NULL,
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

    // Enable SPI Loopback Mode
    loop_back();

    uint8_t tx_buf[4] = {0};
    uint8_t rx_buf[4] = {0};

    struct spi_buf tx = {.buf = tx_buf, .len = sizeof(tx_buf)};
    struct spi_buf rx = {.buf = rx_buf, .len = sizeof(rx_buf)};
    struct spi_buf_set tx_set = {.buffers = &tx, .count = 1};
    struct spi_buf_set rx_set = {.buffers = &rx, .count = 1};

    while (1) {
        int ret1 = uart_poll_in(usb_dev, &ch);
        if (ret1 == 0) {
            // Fill the transmit buffer with received character
            tx_buf[0] = ch;

            // SPI Transfer
            int ret = spi_transceive(spi_dev, &spi_cfg, &tx_set, &rx_set);
            if (ret == 0) {
                printk("Transfer successful\n");
                printk("Transferred character: %c\n", tx_buf[0]);
                printk("Received character: %c\n", rx_buf[0]);
            } else {
                printk("SPI transfer failed: %d\n", ret);
            }

            // Send received character back over USB CDC
            uart_poll_out(usb_dev, rx_buf[0]);
            printk("Loopback successful\n");
        }

        k_sleep(K_SECONDS(1)); // Add small delay
    }
}

