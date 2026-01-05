#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/sys_io.h>

#define SPI_NODE DT_NODELABEL(spi1)  // SPI0 from DTS
#define UART_NODE DT_CHOSEN(zephyr_console)
#define base  0x40040000
#define offset 0x004
#define mask   1
int flag=0;
void loop_back(void)
{
    uint32_t reg=sys_read32(base+offset);
    reg=reg|mask;
    sys_write32(reg,base+offset);
    printk("loop back enable\n");
    flag=1;

}
static const struct spi_config spi_cfg = {
    .frequency = 1000000,  
    .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
    .slave = 0,
    .cs = NULL,
};

void main(void) {
    const struct device *spi_dev = DEVICE_DT_GET(SPI_NODE);
    const struct device *usb_dev = DEVICE_DT_GET(UART_NODE);
    uint8_t ch;
    if (!device_is_ready(spi_dev)) {
        printk("SPI device not ready!\n");
        return;
    }

    if (!device_is_ready(usb_dev)) {
        printk("USB device not ready!\n");
        return;
    }

    usb_enable(NULL); // Enable USB
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(usb_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(2000));
    }
    loop_back();
    uint8_t tx_buf[1] ;  // SPI Command (Example)
    uint8_t rx_buf[1] ;

    struct spi_buf tx = {.buf = tx_buf, .len = sizeof(tx_buf)};
    struct spi_buf rx = {.buf = rx_buf, .len = sizeof(rx_buf)};
    struct spi_buf_set tx_set = {.buffers = &tx, .count = 1};
    struct spi_buf_set rx_set = {.buffers = &rx, .count = 1};

    while (1) {
	int ret1=uart_poll_in(usb_dev,&ch);
	if(ret1==0)
	{
	     tx_buf[0]=ch;
             int ret=spi_transceive(spi_dev,&spi_cfg,&tx_set,&rx_set);
	     if(ret == 0)
	     {
		 printk("tranfer is succeful\n");
		 printk("the tranfered charecter is %c\n",tx_buf[0]);
		 printk("the recived charecter is %c\n",rx_buf[0]);
	     }
            
	    // Send "HELLO" over USB CDC
         //   for (int i = 0; i < 5; i++) 
//	     if(flag==1)
		printk("loop back\n");
                uart_poll_out(usb_dev, rx_buf[0]);
//	    printk("\r\n");
        } 

        k_sleep(K_SECONDS(1));
    }
}

