#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>

#define SLEEP_TIME_MS   1000

/* Get GPIO device and pin from device tree */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_NODELABEL(leda), gpios);

void main(void) {
    int ret;

    /* Check if GPIO device is ready */
    if (!device_is_ready(led.port)) {
        printk("Error: GPIO device not ready\n");
        return;
    }

    /* Configure GPIO pin as output */
    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printk("Error configuring GPIO pin\n");
        return;
    }

    while (1) {
        /* Toggle the LED state */
        gpio_pin_toggle_dt(&led);
        k_msleep(SLEEP_TIME_MS);
    }
}

