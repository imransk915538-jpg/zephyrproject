#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>

const struct device *usb_uart_dev;
const struct device *hw_uart_dev;

int main(void) {
    int ret;
    uint8_t c;
    /* Get device bindings */
    usb_uart_dev = device_get_binding("CDC_ACM_0");
    hw_uart_dev = device_get_binding("UART_1");
    ret = usb_enable(NULL);
    if (ret != 0) {
        printk("Failed to enable USB\n");
        return 0;
    }

    /* Check if devices are ready */
    if (!device_is_ready(usb_uart_dev) || !device_is_ready(hw_uart_dev)) {
        printk("Device not ready\n");
        return 0;
    }

    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_uart_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(5000));
    }

    printk("Terminal connected!\n");
    printk("USB and UART ready. Start sending data from Putty!\n");
    printk("UART echo started\n");

    while (1) {
	// read from laptop and store in uab cdc rx buffer  and 
	int ret=uart_poll_in(usb_uart_dev,&c); // by poll in that data store from rx buffer to c
	if(ret == 0)
	{
	    printk("recived charecter %c \n",c);
	    printk("sending back that charecter to laptop\n");
	    uart_poll_out(usb_uart_dev,(c+1));   // data in c which send back usb cdc tx buffer and that will shown in laptop tera term
	    printk("\n");

	}
        k_sleep(K_MSEC(100));  // Sleep for 100ms to avoid busy loop
    }
    return 0;
}

