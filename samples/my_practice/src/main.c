
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

void main(void)
{
    const struct device *uart0 = DEVICE_DT_GET(DT_NODELABEL(uart0));
//   const struct device *uart1 = DEVICE_DT_GET(DT_NODELABEL(uart1));

    if (!device_is_ready(uart0)) {
        printk("UART0 is NOT ready!\n");
    } else {
        printk("UART0 is ready!\n");
    }

  /*  if (!device_is_ready(uart1)) {
        printk("UART1 is NOT ready!\n");
    } else {
        printk("UART1 is ready!\n");
    }*/
}

