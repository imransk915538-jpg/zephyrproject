#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>

#define LED_PIN 1
#define GPIO_PORT "GPIO_0"

const struct device *dev;

void main(void) {
    dev = device_get_binding(GPIO_PORT);
    if (!dev) {
        printk("Failed to get GPIO device binding\n");
        return;
    }

    /* Configure as output */
    gpio_pin_configure(dev, LED_PIN, GPIO_OUTPUT_ACTIVE);

    /* Toggle pin */
    gpio_pin_set(dev, LED_PIN, 1); /* Set high */
    k_sleep(K_MSEC(1000));
    gpio_pin_set(dev, LED_PIN, 0); /* Set low */
}
