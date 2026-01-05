#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

//#define LED_PIN_11 14
#define LED_PIN_12 18

const struct device *gpio;

void main(void)
{
    printk("entering main\n");
    printk("entering main\n");
    printk("entering main\n");
    printk("entering main\n");
    //gpio = DEVICE_DT_GET(DT_NODELABEL(gpio0)); // Get gpio0 device
    gpio = DEVICE_DT_GET(DT_NODELABEL(mcu_gpio0)); // Get gpio0 device
//    gpio = DEVICE_DT_GET(DT_NODELABEL(psgpio)); // Get gpio0 device
    if (!device_is_ready(gpio)) {
        printk("GPIO device not ready\n");
        return;
    }
    printk("device is read now\n");

    // Configure pin 11 and pin 12 as output directly in code
    int ret = gpio_pin_configure(gpio, LED_PIN_12, GPIO_OUTPUT);
    if (ret < 0) {
        printk("Failed to configure GPIO pin 11\n");
        return;
    }
    printk("gpio pin configires\n");

/*int    ret = gpio_pin_configure(gpio, LED_PIN_11, GPIO_OUTPUT);
    if (ret < 0) {
        printk("Failed to configure GPIO pin 12\n");
        return;
    }*/
    printf("entering in while\n");
    while (1) {
        // Blink LEDs alternately
       // gpio_pin_set(gpio, LED_PIN_11, 1);
        gpio_pin_set(gpio, LED_PIN_12, 1);
	printk("led is set\n");
//        k_sleep(K_MSEC(500));

       // gpio_pin_set(gpio, LED_PIN_11, 0);
        //gpio_pin_set(gpio, LED_PIN_12, 0);
	printk("led is reset\n");
      //  k_sleep(K_MSEC(500));
    }
}

