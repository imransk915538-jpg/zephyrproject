#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#define LED_PIN 12

const struct device *gpio;
const struct device *uart1;

void main(void)
{
    printk("BeagleY-AI R5 UART1 RTS/CTS loopback test\n");

    gpio = DEVICE_DT_GET(DT_NODELABEL(gpio1));
    uart1 = DEVICE_DT_GET(DT_NODELABEL(uart1));

    if (!device_is_ready(gpio)) {
        printk("GPIO not ready\n");
        return;
    }

    if (!device_is_ready(uart1)) {
        printk("UART1 not ready\n");
        return;
    }

    gpio_pin_configure(gpio, LED_PIN, GPIO_OUTPUT_INACTIVE);

    printk("Sending test data on UART1...\n");
    char ch = 'A';

    while (1) {
        /* Send character out of UART1 */
        uart_poll_out(uart1, ch);

        /* Toggle LED after each send */
        gpio_pin_toggle(gpio, LED_PIN);

        printk("Sent: %c\n", ch);

        k_sleep(K_MSEC(500));
        ch++;
        if (ch > 'Z') {
            ch = 'A';
        }
    }
}

