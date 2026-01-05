#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>

const struct device *usb_uart_dev;
const struct device *hw_uart_dev;

int main(void)
{
    int ret;
    // Get device bindings
    usb_uart_dev = device_get_binding("CDC_ACM_0");
    hw_uart_dev = device_get_binding("UART_1");

    if (!usb_uart_dev || !hw_uart_dev) {
        printk("Failed to get device bindings\n");
        return -1;
    }

    // Enable USB connection
    ret = usb_enable(NULL);
    if (ret != 0) {
        printk("Failed to enable USB\n");
        return -1;
    }
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_uart_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(500));
    }
    printk("Terminal connected!\n");

  // int uart_config_get	(	const struct device *	dev,struct uart_config *	cfg )

    struct uart_config config = {
        .baudrate = 115200,
        .parity = UART_CFG_PARITY_EVEN,
        .stop_bits = UART_CFG_STOP_BITS_1,
        .data_bits = UART_CFG_DATA_BITS_8, // Define data_bits here directly
        .flow_ctrl = UART_CFG_FLOW_CTRL_NONE,
    };

    ret = uart_configure(hw_uart_dev, &config);
    if (ret != 0) {
        printk("Failed to configure UART: %d\n", ret);
    } else {
        printk("UART configured successfully!\n");
        printk("Baudrate: %d\n", config.baudrate);
        printk("Data bits: %d\n", config.data_bits);
        printk("Parity: %d\n", config.parity);
        printk("Stop bits: %d\n", config.stop_bits);
    }
    while (1)
        k_sleep(K_MSEC(1000));

    return 0;
}
