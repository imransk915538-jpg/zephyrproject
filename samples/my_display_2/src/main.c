#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>

#define DC_PIN    3
#define RESET_PIN 2

#define USB_UART_DEVICE DT_NODELABEL(cdc_acm_uart0)

static const struct device *spi_dev;
static const struct device *gpio_dev;

static struct spi_config spi_cfg = {
    .frequency = 1000000,
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER,
    .slave = 0,
    .cs = NULL
};

static int ili9225_spi_write16(uint16_t value) {
    uint8_t tx_buf[2] = {
        value >> 8,
        value & 0xFF
    };

    struct spi_buf buf = { .buf = tx_buf, .len = 2 };
    struct spi_buf_set tx = { .buffers = &buf, .count = 1 };

    int err = spi_write(spi_dev, &spi_cfg, &tx);
    if (err != 0) {
        printk("SPI write error: %d\n", err);
    }
    return err;
}

static void ili9225_write_command(uint16_t cmd) {
    printk("[CMD] 0x%04X\n", cmd);
    gpio_pin_set(gpio_dev, DC_PIN, 0);
  //  k_msleep(20);
    ili9225_spi_write16(cmd);
}

static void ili9225_write_data(uint16_t data) {
    printk("[DATA] 0x%04X\n", data);
    gpio_pin_set(gpio_dev, DC_PIN, 1);
//    k_msleep(20);
    ili9225_spi_write16(data);
}

static void ili9225_reset(void) {
    printk("Performing display reset\n");
    gpio_pin_set(gpio_dev, RESET_PIN, 0);
    k_msleep(20);
    gpio_pin_set(gpio_dev, RESET_PIN, 1);
    k_msleep(20);
}
static void ili9225_init_sequence(void) {
    printk("ILI9225 init sequence start\n");

    k_msleep(20);

    ili9225_write_command(0x01); ili9225_write_data(0x011C);
    ili9225_write_command(0x02); ili9225_write_data(0x0100);
    ili9225_write_command(0x03); ili9225_write_data(0x1030);
    ili9225_write_command(0x08); ili9225_write_data(0x0808);
    ili9225_write_command(0x0B); ili9225_write_data(0x1100);
    ili9225_write_command(0x0C); ili9225_write_data(0x0000);
    ili9225_write_command(0x0F); ili9225_write_data(0x0D01);

    k_msleep(20);

    ili9225_write_command(0x11); ili9225_write_data(0x001A);
    k_msleep(20);

    ili9225_write_command(0x12); ili9225_write_data(0x3121);
    ili9225_write_command(0x13); ili9225_write_data(0x006D);
    ili9225_write_command(0x14); ili9225_write_data(0x4249);

    ili9225_write_command(0x30); ili9225_write_data(0x0000);
    ili9225_write_command(0x31); ili9225_write_data(0x00DB);
    ili9225_write_command(0x32); ili9225_write_data(0x0000);
    ili9225_write_command(0x33); ili9225_write_data(0x0000);
    ili9225_write_command(0x34); ili9225_write_data(0x00DB);
    ili9225_write_command(0x35); ili9225_write_data(0x0000);

    ili9225_write_command(0x36); ili9225_write_data(0x00AF);
    ili9225_write_command(0x37); ili9225_write_data(0x0000);
    ili9225_write_command(0x38); ili9225_write_data(0x00DB);
    ili9225_write_command(0x39); ili9225_write_data(0x0000);

    ili9225_write_command(0x50); ili9225_write_data(0x0000);
    ili9225_write_command(0x51); ili9225_write_data(0x00DB);
    ili9225_write_command(0x52); ili9225_write_data(0x0000);
    ili9225_write_command(0x53); ili9225_write_data(0x00AF);

    k_msleep(20);

    ili9225_write_command(0x07); ili9225_write_data(0x1017);

    printk("ILI9225 init sequence complete\n");
}

static void ili9225_fill_screen(uint16_t color) {
    printk("Filling screen with color 0x%04X\n", color);

    ili9225_write_command(0x20); ili9225_write_data(0);
    ili9225_write_command(0x21); ili9225_write_data(0);
    ili9225_write_command(0x22); // RAM write

    for (int i = 0; i < 200 * 220; i++) {
        ili9225_write_data(color);
    }

    printk("Screen fill complete\n");
}

void main(void) {
    // Enable USB CDC ACM so logs show up in PC terminal
    if (usb_enable(NULL)) {
        printk("USB initialization failed!\n");
        return;
    }

    printk("USB CDC initialized, waiting for host...\n");

    const struct device *usb_dev = DEVICE_DT_GET(USB_UART_DEVICE);
    if (!device_is_ready(usb_dev)) {
        printk("USB UART device not ready!\n");
        return;
    }

    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection over USB CDC...\n");
        k_msleep(100);
    }

    printk("Terminal connected over USB CDC!\n");

    // SPI and GPIO setup
    spi_dev = DEVICE_DT_GET(DT_NODELABEL(spi0));
    gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

    if (!device_is_ready(spi_dev) || !device_is_ready(gpio_dev)) {
        printk("SPI or GPIO device not ready!\n");
        return;
    }

    gpio_pin_configure(gpio_dev, DC_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio_dev, RESET_PIN, GPIO_OUTPUT_ACTIVE);

    printk("ILI9225 initialization starting...\n");
    ili9225_reset();
    ili9225_init_sequence();

    ili9225_fill_screen(0xF800);  // Red

    printk("ILI9225 setup complete!\n");

    while (1) {
        k_msleep(1000);
    }
}

