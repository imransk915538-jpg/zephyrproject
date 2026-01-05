#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>

const struct device *usb_uart_dev;
const struct device *hw_uart_dev;

uint8_t usb_char;
uint8_t uart_char;

#define UART_BASE_ADDR 0x40038000  // Base address for UART1 on RP2040
#define UART_CR_OFFSET 0x030       // UART Control Register offset
#define UART_CR_LBE (1 << 7)       // Loopback Enable bit
    void enable_internal_loopback(void) ;
    void enable_internal_loopback(void) {
    uint32_t reg = sys_read32(UART_BASE_ADDR + UART_CR_OFFSET);
    reg |= UART_CR_LBE; // Set loopback enable bit
    sys_write32(reg, UART_BASE_ADDR + UART_CR_OFFSET);
    printk("Internal loopback enabled\n");
}
// USB ISR handler
void usb_isr_handler(const struct device *dev, void *user_data)
{
    uart_irq_update(usb_uart_dev);

    // USB RX interrupt → First check if ready, then read
    if (uart_irq_rx_ready(usb_uart_dev)) {
        uart_fifo_read(usb_uart_dev, &usb_char, 1);
        printk("Received from USB: %c\n", usb_char);
        
        // Load into UART TX buffer first, then enable TX
        uart_fifo_fill(hw_uart_dev, &usb_char, 1);
        uart_irq_tx_enable(hw_uart_dev); // Enable UART TX interrupt
    }

    // USB TX interrupt → First load, then check if ready
    if (uart_irq_tx_ready(usb_uart_dev)) {
        uart_fifo_fill(usb_uart_dev, &uart_char, 1);
        uart_irq_tx_disable(usb_uart_dev); // Disable USB TX interrupt after sending
    }
}

// UART ISR handler
void uart_isr_handler(const struct device *dev, void *user_data)
{
    uart_irq_update(hw_uart_dev);

    // UART RX interrupt → First check if ready, then read
    if (uart_irq_rx_ready(hw_uart_dev)) {
        uart_fifo_read(hw_uart_dev, &uart_char, 1);
        printk("Received from UART: %c\n", uart_char);

        // Load into USB TX buffer first, then enable TX
//        uart_fifo_fill(usb_uart_dev, &uart_char, 1);
        uart_irq_tx_enable(usb_uart_dev); // Enable USB TX interrupt
    }

    // UART TX interrupt → First load, then check if ready
    if (uart_irq_tx_ready(hw_uart_dev)) {
        uart_irq_tx_disable(hw_uart_dev); // Disable UART TX interrupt after sending
//    uart_irq_rx_enable(hw_uart_dev);
    }
}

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
    enable_internal_loopback();
    printk("Terminal connected!\n");
    printk("Starting USB ↔ UART loopback...\n");

    // Register interrupt handlers
    uart_irq_callback_set(usb_uart_dev, usb_isr_handler);
    uart_irq_callback_set(hw_uart_dev, uart_isr_handler);

    // Enable RX interrupts for USB and UART
    uart_irq_rx_enable(usb_uart_dev);
    uart_irq_rx_enable(hw_uart_dev);

    while (1) {
        k_sleep(K_MSEC(1000));
    }

    return 0;
}
