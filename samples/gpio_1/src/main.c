#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

#define GPIO_PIN 25

void main(void)
{
    const struct device *gpio_dev;
    int ret;

    // Get GPIO device using DEVICE_DT_GET()
    gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
    if (!device_is_ready(gpio_dev)) {
        printk("Error: GPIO device not ready\n");
        return;
    }

    // Configure GPIO pin
    ret = gpio_pin_configure(gpio_dev, GPIO_PIN, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printk("Error: Failed to configure GPIO pin\n");
        return;
    }

    while (1) {
        gpio_pin_toggle(gpio_dev, GPIO_PIN);
        k_sleep(K_MSEC(500));
    }
}
