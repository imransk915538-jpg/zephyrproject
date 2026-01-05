#include <zephyr/kernel.h>
  #include <zephyr/device.h>
  #include <zephyr/drivers/uart.h>
  #include <zephyr/usb/usb_device.h>
  #include <zephyr/sys/printk.h>
 
  #define USB_UART_DEVICE DT_NODELABEL(cdc_acm_uart0)
 
  void main(void) {
      const struct device *dev = DEVICE_DT_GET(USB_UART_DEVICE);
      if (!device_is_ready(dev)) {
          printk("USB CDC ACM device not ready!\n");
           return;
      }
 
       if (usb_enable(NULL)) {
           printk("Failed to enable USB\n");
           return;
       }
      uint32_t dtr = 0;
      while (uart_line_ctrl_get(dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
          k_sleep(K_MSEC(100));
      }
 
      printk("USB CDC Virtual COM Port Ready! Check in Device Manager.\n");
 
        while (1) {
            uart_fifo_fill(dev, (const uint8_t *)"Hello from Zephyr USB CDC!\r\n", 28);
            k_sleep(K_SECONDS(2));
        }
  }
