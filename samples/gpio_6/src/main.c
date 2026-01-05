#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/devicetree.h>

#define LED_NODE DT_NODELABEL(led1) // Referencing the direct node (not alias)

int main(void) {
    struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);
    int ret;

    // Check if GPIO pin is valid
    if (!device_is_ready(led.port)) {
        printk("Error: GPIO device not ready\n");
        return -1;  // Return error code
    }

    // Configure the pin as output
    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT);
    if (ret < 0) {
        printk("Error: Failed to configure pin\n");
        return -1;  // Return error code
    }

    while (1) {
        // Toggle the LED
        gpio_pin_toggle_dt(&led);
        k_sleep(K_MSEC(500)); // Wait for 500 ms
    }

    return 0;  // Return success
}

