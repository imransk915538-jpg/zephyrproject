#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

//#define LED_PIN 25
#define LED_PIN 10

const struct device *gpio;

void main(void)
{
    //gpio = DEVICE_DT_GET(DT_NODELABEL(gpio0)); // Get gpio0 device
    gpio = DEVICE_DT_GET(DT_NODELABEL(mcu_gpio0)); // Get gpio0 device
    if (!device_is_ready(gpio)) {
        printk("GPIO device not ready\n");
        return;
    }

    // Configure pin 25 as output
    int ret = gpio_pin_configure(gpio, LED_PIN, GPIO_OUTPUT);
    if (ret < 0) {
        printk("Failed to configure GPIO pin\n");
        return;
    }

    while (1) {
        gpio_pin_set(gpio, LED_PIN, 1); // Turn on LED
        k_sleep(K_MSEC(500));
        gpio_pin_set(gpio, LED_PIN, 0); // Turn off LED
        k_sleep(K_MSEC(500));
    }
}

