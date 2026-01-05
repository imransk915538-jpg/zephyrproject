#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

#define GPIO_PIN 25 // GPIO pin number
#define GPIO_PORT "GPIO_0" // GPIO port name for RP2040

void main(void)
{
    const struct device *gpio_dev;
    int ret;

    // Get the GPIO device
    gpio_dev = device_get_binding(GPIO_PORT);
    if (gpio_dev == NULL) {
        printk("Error: GPIO device not found\n");
        return;
    }

    // Configure GPIO as output
    ret = gpio_pin_configure(gpio_dev, GPIO_PIN, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printk("Error: Failed to configure GPIO pin\n");
        return;
    }

    while (1) {
        // Toggle GPIO pin state
        gpio_pin_toggle(gpio_dev, GPIO_PIN);
        k_sleep(K_MSEC(500));
    }
}
