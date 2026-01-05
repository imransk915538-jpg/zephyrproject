#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/printk.h>
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>

#define USB_UART_DEVICE DT_NODELABEL(cdc_acm_uart0)
#define DC_PIN    3
#define RESET_PIN 2

static const struct device *spi_dev;
static const struct device *gpio_dev;

static struct spi_config spi_cfg = {
    .frequency = 8000000,
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER,
    .slave = 0,
    .cs = NULL
};

static int ili9225_spi_write16(uint16_t value) {
    uint8_t tx_buf[2] = {
        value >> 8, value & 0xFF
    };

    struct spi_buf buf = {
        .buf = tx_buf,
        .len = 2
    };
    struct spi_buf_set tx = {
        .buffers = &buf,
        .count = 1
    };

    int err = spi_write(spi_dev, &spi_cfg, &tx);
    if (err != 0) {
        printk("SPI write error: %d\n", err);
    }
    return err;
}

static void ili9225_write_command(uint16_t cmd) {
    gpio_pin_set(gpio_dev, DC_PIN, 0);  // Command
    ili9225_spi_write16(cmd);
}

static void ili9225_write_data(uint16_t data) {
    gpio_pin_set(gpio_dev, DC_PIN, 1);  // Data
    ili9225_spi_write16(data);
}

static void ili9225_reset(void) {
    gpio_pin_set(gpio_dev, RESET_PIN, 0);
    k_msleep(20);
    gpio_pin_set(gpio_dev, RESET_PIN, 1);
    k_msleep(20);
}

static void ili9225_init_sequence(void) {
    ili9225_write_command(0x01);
    ili9225_write_data(0x011C);
    ili9225_write_command(0x02);
    ili9225_write_data(0x0100);
    ili9225_write_command(0x03);
    ili9225_write_data(0x1030);
    ili9225_write_command(0x08);
    ili9225_write_data(0x0808);
    ili9225_write_command(0x0F);
    ili9225_write_data(0x0D01);
    ili9225_write_command(0x20);
    ili9225_write_data(0x0000);
    ili9225_write_command(0x21);
    ili9225_write_data(0x0000);

    ili9225_write_command(0x10);
    ili9225_write_data(0x17B0);
    ili9225_write_command(0x11);
    ili9225_write_data(0x0037);
    k_msleep(10);
    ili9225_write_command(0x12);
    ili9225_write_data(0x013C);
    k_msleep(10);
    ili9225_write_command(0x13);
    ili9225_write_data(0x1A00);
    ili9225_write_command(0x29);
    ili9225_write_data(0x000F);
    ili9225_write_command(0x07);
    ili9225_write_data(0x0017);

    // Gamma setup (optional)
    ili9225_write_command(0x30); ili9225_write_data(0x0000);
    ili9225_write_command(0x31); ili9225_write_data(0x0505);
    ili9225_write_command(0x32); ili9225_write_data(0x0004);
    ili9225_write_command(0x33); ili9225_write_data(0x0405);
    ili9225_write_command(0x34); ili9225_write_data(0x0004);
    ili9225_write_command(0x35); ili9225_write_data(0x0404);
    ili9225_write_command(0x36); ili9225_write_data(0x0707);
    ili9225_write_command(0x37); ili9225_write_data(0x0505);
    ili9225_write_command(0x38); ili9225_write_data(0x0202);
    ili9225_write_command(0x39); ili9225_write_data(0x0707);
}

static void ili9225_fill_screen(uint16_t color) {
    ili9225_write_command(0x20); // X
    ili9225_write_data(0);
    ili9225_write_command(0x21); // Y
    ili9225_write_data(0);
    ili9225_write_command(0x22); // RAM Write

    for (int i = 0; i < 176 * 220; i++) {
        ili9225_write_data(color);
    }
}

void main(void) 
{
    // Enable USB device stack
    if (usb_enable(NULL)) {
        printk("USB initialization failed\n");
        return;
    }

    printk("USB CDC initialized, waiting for host...\n");

    // Get the USB CDC ACM device
    const struct device *dev = DEVICE_DT_GET(USB_UART_DEVICE);
    if (!device_is_ready(dev)) {
        printk("USB UART device not ready!\n");
        return;
    }

    // Wait for Data Terminal Ready (DTR) signal
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(100));
    }

    printk("Terminal connected!\n");

    // Send data to the connected terminal
    const uint8_t data[] = "Hello from Zephyr USB CDC!\r\n";
    size_t i;
    for (i = 0; data[i] != '\0'; i++) {
        uart_poll_out(dev, data[i]);
        printk("\n");
    }

    // Enter an infinite loop to keep the program running
    while (1) {
        k_sleep(K_SECONDS(1));
    printk("ILI9225 init start\n");

    spi_dev = DEVICE_DT_GET(DT_NODELABEL(spi0));
    gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

    if (!device_is_ready(spi_dev) || !device_is_ready(gpio_dev)) {
        printk("SPI or GPIO not ready!\n");
        return;
    }

    gpio_pin_configure(gpio_dev, DC_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio_dev, RESET_PIN, GPIO_OUTPUT_ACTIVE);

    ili9225_reset();
    ili9225_init_sequence();

    printk("ILI9225 display initialized\n");

    ili9225_fill_screen(0xF800);  // Fill screen with red
    }
}

#if 0
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>

#define DC_PIN     14
#define RESET_PIN  13

//#define GPIO_PORT  DT_NODELABEL(gpio0)
//#define SPI_LABEL  DT_NODELABEL(spi0)

static const struct device *spi_dev;
static const struct device *gpio_dev;

static struct spi_config spi_cfg = {
    .frequency = 8000000,
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER,
    .slave = 0,
    .cs = NULL
};

static int ili9225_spi_write16(uint16_t value) {
    uint8_t tx_buf[2] = {
        (uint8_t)(value >> 8),
        (uint8_t)(value & 0xFF)
    };

    struct spi_buf buf = {
        .buf = tx_buf,
        .len = 2
    };
    struct spi_buf_set tx = {
        .buffers = &buf,
        .count = 1
    };

    return spi_write(spi_dev, &spi_cfg, &tx);
}

static void ili9225_write_command(uint16_t cmd) {
    gpio_pin_set(gpio_dev, DC_PIN, 0);  // DC = 0 for command
    ili9225_spi_write16(cmd);
}

static void ili9225_write_data(uint16_t data) {
    gpio_pin_set(gpio_dev, DC_PIN, 1);  // DC = 1 for data
    ili9225_spi_write16(data);
}

static void ili9225_reset(void) {
    gpio_pin_set(gpio_dev, RESET_PIN, 0);
    k_msleep(20);
    gpio_pin_set(gpio_dev, RESET_PIN, 1);
    k_msleep(20);
}

static void ili9225_init_sequence(void) {
    // Based on common ILI9225 datasheet power-on sequence

    ili9225_write_command(0x01); // Driver output control
    ili9225_write_data(0x011C);

    ili9225_write_command(0x02); // LCD Driving Control
    ili9225_write_data(0x0100);

    ili9225_write_command(0x03); // Entry mode
    ili9225_write_data(0x1030);

    ili9225_write_command(0x08); // Display Control 2
    ili9225_write_data(0x0808);

    ili9225_write_command(0x0B); // Frame cycle control
    ili9225_write_data(0x1100);

    ili9225_write_command(0x0C); // Power control 2
    ili9225_write_data(0x0000);

    ili9225_write_command(0x0F); // Gate scan control
    ili9225_write_data(0x0D01);

    ili9225_write_command(0x11); // Sleep exit
    ili9225_write_data(0x0000);
    k_msleep(50);

    ili9225_write_command(0x12); // Power control 3
    ili9225_write_data(0x0000);

    ili9225_write_command(0x13); // Power control 4
    ili9225_write_data(0x0F00);

    ili9225_write_command(0x14); // Power control 5
    ili9225_write_data(0x0010);

    ili9225_write_command(0x10); // Power control 1
    ili9225_write_data(0x17A0);
    k_msleep(50);

    ili9225_write_command(0x11);
    ili9225_write_data(0x0000);
    k_msleep(50);

    ili9225_write_command(0x20); // Horizontal GRAM Address
    ili9225_write_data(0x0000);

    ili9225_write_command(0x21); // Vertical GRAM Address
    ili9225_write_data(0x0000);

    // Set GRAM area
    ili9225_write_command(0x36);
    ili9225_write_data(0x0000);

    ili9225_write_command(0x37);
    ili9225_write_data(0x00AF);

    ili9225_write_command(0x38);
    ili9225_write_data(0x0000);

    ili9225_write_command(0x39);
    ili9225_write_data(0x00DB);

    // Display ON
    ili9225_write_command(0x07);
    ili9225_write_data(0x1017);
}

void main(void) {
    spi_dev = device_get_binding("spi0");
    gpio_dev = device_get_binding("gpio0");

    if (!spi_dev || !gpio_dev) {
        printk("Failed to bind SPI or GPIO devices\n");
        return;
    }

    gpio_pin_configure(gpio_dev, DC_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio_dev, RESET_PIN, GPIO_OUTPUT_ACTIVE);

    ili9225_reset();
    ili9225_init_sequence();

    printk("ILI9225 display initialized\n");
}
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/printk.h>

#define DC_PIN     14
#define RESET_PIN  13

static const struct device *spi_dev;
static const struct device *gpio_dev;

static struct spi_config spi_cfg = {
    .frequency = 8000000,
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER,
    .slave = 0,
    .cs = NULL
};

static int ili9225_spi_write16(uint16_t value) {
    uint8_t tx_buf[2] = {
        (uint8_t)(value >> 8),
        (uint8_t)(value & 0xFF)
    };

    struct spi_buf buf = {
        .buf = tx_buf,
        .len = 2
    };
    struct spi_buf_set tx = {
        .buffers = &buf,
        .count = 1
    };

    return spi_write(spi_dev, &spi_cfg, &tx);
}

static void ili9225_write_command(uint16_t cmd) {
    gpio_pin_set(gpio_dev, DC_PIN, 0);
    ili9225_spi_write16(cmd);
}

static void ili9225_write_data(uint16_t data) {
    gpio_pin_set(gpio_dev, DC_PIN, 1);
    ili9225_spi_write16(data);
}

static void ili9225_reset(void) {
    gpio_pin_set(gpio_dev, RESET_PIN, 0);
    k_msleep(20);
    gpio_pin_set(gpio_dev, RESET_PIN, 1);
    k_msleep(20);
}

static void ili9225_init_sequence(void) {
    printk("Running ILI9225 init sequence\n");

    ili9225_write_command(0x01); // Driver Output Control
    ili9225_write_data(0x011C);
    ili9225_write_command(0x02); // LCD Driving Waveform Control
    ili9225_write_data(0x0100);
    ili9225_write_command(0x03);
    ili9225_write_data(0x1030);
    ili9225_write_command(0x08);
    ili9225_write_data(0x0808);
    ili9225_write_command(0x0F);
    ili9225_write_data(0x0D01);

    ili9225_write_command(0x11);
    ili9225_write_data(0x001C);
    ili9225_write_command(0x15);
    ili9225_write_data(0x0020);
    ili9225_write_command(0x12);
    ili9225_write_data(0x1030);
    ili9225_write_command(0x13);
    ili9225_write_data(0x0404);
    ili9225_write_command(0x14);
    ili9225_write_data(0x4F00);

    ili9225_write_command(0x30);
    ili9225_write_data(0x0000);
    ili9225_write_command(0x31);
    ili9225_write_data(0x00DB);
    ili9225_write_command(0x32);
    ili9225_write_data(0x0000);
    ili9225_write_command(0x33);
    ili9225_write_data(0x0000);
    ili9225_write_command(0x34);
    ili9225_write_data(0x00DB);

    ili9225_write_command(0x20);
    ili9225_write_data(0x0000);
    ili9225_write_command(0x21);
    ili9225_write_data(0x0000);

    ili9225_write_command(0x07);
    ili9225_write_data(0x1017);

    k_msleep(50);
}

// --- Drawing helpers ---

static void ili9225_set_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) {
    ili9225_write_command(0x36);
    ili9225_write_data(x1);

    ili9225_write_command(0x37);
    ili9225_write_data(x2);

    ili9225_write_command(0x38);
    ili9225_write_data(y1);

    ili9225_write_command(0x39);
    ili9225_write_data(y2);

    ili9225_write_command(0x20);
    ili9225_write_data(x1);
    ili9225_write_command(0x21);
    ili9225_write_data(y1);

    ili9225_write_command(0x22);
}

static void ili9225_fill_rect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color) {
    int n_pixels = (x2 - x1 + 1) * (y2 - y1 + 1);

    ili9225_set_window(x1, y1, x2, y2);

    gpio_pin_set(gpio_dev, DC_PIN, 1);

    for (int i = 0; i < n_pixels; i++) {
        ili9225_spi_write16(color);
    }
}

// --- Main ---

void main(void) {
    printk("Starting ILI9225 example\n");

    spi_dev = device_get_binding("spi0");
    gpio_dev = device_get_binding("gpio0");

    if (!spi_dev || !gpio_dev) {
        printk("Failed to bind SPI or GPIO devices\n");
        return;
    }

    gpio_pin_configure(gpio_dev, DC_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio_dev, RESET_PIN, GPIO_OUTPUT_ACTIVE);

    ili9225_reset();
    ili9225_init_sequence();

    printk("ILI9225 initialized. Filling screen...\n");

    ili9225_fill_rect(0, 0, 175, 219, 0x001F);   // Fill screen blue
    ili9225_fill_rect(20, 20, 80, 80, 0xF800);   // Draw red square

    printk("Done!\n");
}
#endif
