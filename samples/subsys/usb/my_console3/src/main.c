#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>

struct device *usb_uart_dev;
struct device *hw_uart_dev;

void main(void) {
    int ret;
    uint8_t c;
    /* Get device bindings */
    usb_uart_dev = device_get_binding("CDC_ACM_0");
    hw_uart_dev = device_get_binding("UART_1");
    ret = usb_enable(NULL);

    if (ret != 0) {
        printk("Failed to enable USB\n");
        return;
    }

    /* Check if devices are ready */
    if (!device_is_ready(usb_uart_dev) || !device_is_ready(hw_uart_dev)) {
        printk("Device not ready\n");
        return;
    }

    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_uart_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(5000));
    }

    printk("Terminal connected!\n");
    printk("USB and UART ready. Start sending data from Putty!\n");

    while (1) 
    {
        /* Read data from USB CDC ACM (Putty) */
	//printk("enter charecter\n");
        ret = uart_poll_in(usb_uart_dev, &c);
	//printk("recived chareter %c\r\n",c);
        if (ret == 0) {
            /* Send data to hardware UART */
	printk("recived chareter %c\r\n",c);
            uart_poll_out(hw_uart_dev, c);
	    //break;
            /* If UART TX and RX pins are shorted, the data will loop back */
            ret = uart_poll_in(hw_uart_dev, &c);
            if (ret == 0) {
                /* Echo the looped-back data back to USB CDC ACM (Putty) */
                uart_poll_out(usb_uart_dev, c);
//		printk("\r\n");
            }
        }
    }
}

