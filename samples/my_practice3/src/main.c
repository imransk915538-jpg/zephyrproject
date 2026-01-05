#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

#define UART_DEV_NODE DT_NODELABEL(uart1)  // Ensure this matches your overlay file

void uart_send(const struct device *uart_dev, char *msg)
{
    for (int i = 0; msg[i] != '\0'; i++) {
        uart_poll_out(uart_dev, msg[i]);  // Correct function
    }
}

void uart_receive(const struct device *uart_dev)
{
    uint8_t c;
    while (uart_poll_in(uart_dev, &c) == 0) { // Correct function
        printk("%c", c);  // Print received character
    }
}

void main(void)
{
    const struct device *uart_dev = DEVICE_DT_GET(UART_DEV_NODE);

    if (!device_is_ready(uart_dev)) {
        printk("UART1 is not ready!\n");
        return;
    }

    printk("UART Bidirectional Communication Started!\n");

    while (1) {
        uart_send(uart_dev, "Hello from Device!\n");
        k_sleep(K_SECONDS(1));  // Wait for a second
        uart_receive(uart_dev); // Receive data
    }
}

