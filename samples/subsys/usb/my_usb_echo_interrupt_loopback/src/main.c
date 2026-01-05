#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <hardware/regs/uart.h>
#include <hardware/structs/uart.h>
const struct device *usb_uart_dev;
const struct device *hw_uart_dev;
    uint8_t c;
    uint8_t ch;
void usb_isr_handler(const struct device *dev, void *user_data)
{
    //uint8_t c;
    uart_irq_update(usb_uart_dev);
    if(uart_irq_rx_ready(usb_uart_dev))
    {
	uart_fifo_read(usb_uart_dev,&c,1);
	printk("charecter  recived %c\n",c);
	uart_fifo_fill(hw_uart_dev,&c,1);
    }
    if(uart_irq_tx_ready(usb_uart_dev))
    {
	uart_fifo_fill(usb_uart_dev,&ch,1);
	uart_irq_tx_disable(usb_uart_dev);

    }

}
void uart_isr_handler(const struct device *dev,void *user_data)
{
    if(uart_irq_rx_ready(hw_uart_dev))
    {
	uart_fifo_read(hw_uart_dev,&ch,1);
	printk("read charecter uart %c\n",ch);
	uart_fifo_fill(usb_uart_dev,&ch,1);
	uart_irq_tx_enable(usb_uart_dev);
    }

}
void enable_loopback(const struct device *dev)
{
    if(dev==device_get_binding("UART_1"))
    {
	uart1_hw->cr|=0x80;
    }
}
int main(void)
{

    int ret;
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
    enable_loopback(hw_uart_dev);
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_uart_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(500));
    }
    

    printk("Terminal connected!\n");
    printk("USB and UART ready. Start sending data from Putty!\n");
    printk("UART echo started\n");
    uart_irq_callback_set(usb_uart_dev,usb_isr_handler);
    uart_irq_rx_enable(usb_uart_dev);
    uart_irq_callback_set(hw_uart_dev,uart_isr_handler);
    uart_irq_rx_enable(hw_uart_dev);
    while (1) {
        k_sleep(K_MSEC(1000));

    }
    return 0;
}


