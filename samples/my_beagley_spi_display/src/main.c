#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/printk.h>

#define DC_PIN    8
#define RST_PIN   9
#define CS_PIN   13

const struct device *gpio_dev;
const struct device *spi_dev;

// Manual Chip Select control
static void cs_low(void) {
    gpio_pin_set(gpio_dev, CS_PIN, 0);
}
static void cs_high(void) {
    gpio_pin_set(gpio_dev, CS_PIN, 1);
}

void ili9225_reset(void)
{
    gpio_pin_set(gpio_dev, RST_PIN, 0);
    k_msleep(10);
    gpio_pin_set(gpio_dev, RST_PIN, 1);
    k_msleep(10);
    printk("Reset done\n");
}

void send_command(uint8_t cmd)
{
    gpio_pin_set(gpio_dev, DC_PIN, 0);  // Command
    cs_low();

    struct spi_buf tx_buf = { .buf = &cmd, .len = 1 };
    struct spi_buf_set tx = { .buffers = &tx_buf, .count = 1 };

    spi_write(spi_dev, &(struct spi_config){
        .frequency = 1000000,
        .operation = SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
        .slave = 0,
        .cs = NULL
    }, &tx);

    cs_high();
}

void send_data(uint16_t data)
{
    gpio_pin_set(gpio_dev, DC_PIN, 1);  // Data
    cs_low();

    uint8_t buf[2] = { data >> 8, data & 0xFF };
    struct spi_buf tx_buf = { .buf = buf, .len = 2 };
    struct spi_buf_set tx = { .buffers = &tx_buf, .count = 1 };

    spi_write(spi_dev, &(struct spi_config){
        .frequency = 1000000,
        .operation = SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
        .slave = 0,
        .cs = NULL
    }, &tx);

    cs_high();
}

void ili9225_init(void)
{
    send_command(0x01); send_data(0x011C);
    send_command(0x02); send_data(0x0100);
    send_command(0x03); send_data(0x1030);
    send_command(0x08); send_data(0x0808);
    send_command(0x0B); send_data(0x1100);
    send_command(0x0C); send_data(0x0000);
    send_command(0x0F); send_data(0x1401);
    send_command(0x20); send_data(0x0000);
    send_command(0x21); send_data(0x0000);
    send_command(0x10); send_data(0x0800);
    send_command(0x11); send_data(0x1F90);
    send_command(0x12); send_data(0x011E);
    send_command(0x13); send_data(0x1F00);
    send_command(0x14); send_data(0x2020);
    send_command(0x30); send_data(0x0000);
    send_command(0x31); send_data(0x00DB);
    send_command(0x32); send_data(0x0000);
    send_command(0x33); send_data(0x0000);
    send_command(0x34); send_data(0x00DB);
    send_command(0x35); send_data(0x0000);
    send_command(0x36); send_data(0x00AF);
    send_command(0x37); send_data(0x0000);
    send_command(0x38); send_data(0x00DB);
    send_command(0x39); send_data(0x0000);
    send_command(0x50); send_data(0x0000);
    send_command(0x51); send_data(0x00AF);
    send_command(0x52); send_data(0x0000);
    send_command(0x53); send_data(0x00DB);
    send_command(0x07); send_data(0x1017);
    k_msleep(50);
}

void ili9225_fill_screen(uint16_t color)
{
    send_command(0x20); send_data(0x0000);
    send_command(0x21); send_data(0x0000);
    send_command(0x22); // write data to GRAM

    for (int i = 0; i < 176 * 220; i++) {
        send_data(color);
    }
}

void main(void)
{
    printk("ILI9225 Display Init on Pico2W\n");

    spi_dev = DEVICE_DT_GET(DT_NODELABEL(spi0));
    gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

    if (!device_is_ready(spi_dev) || !device_is_ready(gpio_dev)) {
        printk("SPI or GPIO not ready\n");
        return;
    }

    gpio_pin_configure(gpio_dev, DC_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio_dev, RST_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio_dev, CS_PIN, GPIO_OUTPUT_ACTIVE);

    cs_high();  // default

    ili9225_reset();
    ili9225_init();
    ili9225_fill_screen(0xF800);  // Red

    printk("Display updated\n");

    while (1) {
        k_msleep(1000);
    }
}


