#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>

#define CONSOLE_NODE DT_CHOSEN(zephyr_console)

void main(void)
{
    const struct device *uart = DEVICE_DT_GET(CONSOLE_NODE);

    if (!device_is_ready(uart)) {
        printk("Console UART not ready\n");
        return;
    }

    char *mesg = "hello imran\n";

    printk("UART ready. Start sending data from Putty!\n");

    /* Send the message over UART */
    while (*mesg) {
        uart_poll_out(uart, *mesg++);
    }

    printk("Message sent!\n");
}

