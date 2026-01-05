#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/sys_io.h>

#define UART_BASE_ADDR 0x40038000  // Base address for UART1 on RP2040
#define UART_CR_OFFSET 0x030       // UART Control Register offset
#define UART_CR_LBE (1 << 7)       // Loopback Enable bit

const struct device *usb_uart_dev;
const struct device *hw_uart_dev;

void enable_internal_loopback(void) {
    uint32_t reg = sys_read32(UART_BASE_ADDR + UART_CR_OFFSET);
    reg |= UART_CR_LBE; // Set loopback enable bit
    sys_write32(reg, UART_BASE_ADDR + UART_CR_OFFSET);
    printk("Internal loopback enabled\n");
}

int main(void) {
    int ret;
    uint8_t c, ch;

    /* Get device bindings */
    usb_uart_dev = device_get_binding("CDC_ACM_0");
    hw_uart_dev = DEVICE_DT_GET(DT_NODELABEL(uart1));

    if (!device_is_ready(usb_uart_dev) || !device_is_ready(hw_uart_dev)) {
        printk("Device not ready\n");
        return 0;
    }

    ret = usb_enable(NULL);
    if (ret != 0) {
        printk("Failed to enable USB\n");
        return 0;
    }

    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_uart_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(2000));
    }

    printk("Terminal connected!\n");

    enable_internal_loopback();
    k_sleep(K_MSEC(100)); // Give some time for loopback to enable

    printk("USB and UART ready. Start sending data from terminal!\n");

    while (1) {
        /* Read from CDC ACM (laptop) */
        if (uart_poll_in(usb_uart_dev, &c) == 0) {
            printk("Received character from USB: %c\n", c);

            /* Send to UART1 */
            uart_poll_out(hw_uart_dev, c);
            printk("Sent to UART1: %c\n", c);

            /* Loopback: Read from UART1 */
            if (uart_poll_in(hw_uart_dev, &ch) == 0) {
                printk("Loopback received from UART1: %c\n", ch);

                /* Send back to USB */
                uart_poll_out(usb_uart_dev, (ch + 1));
                printk("Sent back to USB: %c\n", (ch + 1));
            }
        }

        k_sleep(K_MSEC(100)); // Sleep to avoid busy loop
    }

    return 0;
}

