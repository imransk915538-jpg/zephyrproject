#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

#define LED_NODE DT_NODELABEL(gpio0)  // Directly use gpio0 label

static const struct device *gpio;

void main(void)
{
    gpio = DEVICE_DT_GET(LED_NODE);

    if (!device_is_ready(gpio)) {
        printk("GPIO device not found\n");
        return;
    }

    // Configure pin 25 for LED
    gpio_pin_configure(gpio, 25, GPIO_OUTPUT);

    while (1) {
        gpio_pin_set(gpio, 25, 1); // Turn on LED
        k_sleep(K_MSEC(500));
        gpio_pin_set(gpio, 25, 0); // Turn off LED
        k_sleep(K_MSEC(500));
    }
}

