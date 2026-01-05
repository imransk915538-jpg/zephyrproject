#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>

const struct device *hw_uart_dev;
int main(void)
{

    int ret;
    uint8_t c,ch;
    /* Get device bindings */
    hw_uart_dev = device_get_binding("MAIN_UART6");

    /* Check if devices are ready */
    if ( !device_is_ready(hw_uart_dev)) {
        printk("Device not ready\n");
        return 0;
    }


    printk(" UART ready. Start sending data from Putty!\n");
    printk("UART echo started\n");
    printk("UART1 ready to receive from Beagley-AI TX\n");

    while (1) {
        ret = uart_poll_in(hw_uart_dev, &ch);
        if (ret == 0) {
            printk(" recived char is %c\n", ch);
            printk("recived charecter from UART6\n");
	    uart_poll_out(hw_uart_dev,ch+1);
	    printk("poll out is done\n");
	}
    }
}
