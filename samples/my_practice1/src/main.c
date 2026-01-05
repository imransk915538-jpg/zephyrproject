#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

#define UART_DEV_NODE DT_NODELABEL(uart0)  // Use UART1 for TX/RX

void uart_send(const struct device *uart_dev, char *msg) {
    for (int i = 0; msg[i] != '\0'; i++) {
        uart_poll_out(uart_dev, msg[i]);  // Send character
    }
}

void uart_receive(const struct device *uart_dev) {
    uint8_t c;
    if (uart_poll_in(uart_dev, &c) == 0) {
        printk("%c", c); // Print received character
    }
}

int main(void) {
    const struct device *uart_dev = DEVICE_DT_GET(UART_DEV_NODE);

    if (!device_is_ready(uart_dev)) {
        printk("UART device not ready!\n");
        return 0;
    }

    printk("UART Communication Started\n");

    while (1) {
        uart_send(uart_dev, "Hello from RP2040!\n");
        k_sleep(K_SECONDS(1));  // Delay of 1 second
        uart_receive(uart_dev);
    }
    return 0;
}

