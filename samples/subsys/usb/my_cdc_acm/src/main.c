#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>
#define UART_DEVICE_NAME DT_LABEL(DT_NODELABEL(uart0))  // UART device name
K_THREAD_STACK_DEFINE(uart_receive_stack, 1024);  // Stack for receive thread
struct k_thread uart_receive_thread;

const struct device *dev;  // UART device

// Function to send data via UART
void uart_send(const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        // Polling output buffer until UART is ready to send data
        uart_poll_out(dev, data[i]);
            k_msleep(10);  // Wait for UART to be ready to send
        
    }
}

// Function to receive data via UART
void uart_receive(void) {
    uint8_t recv_buffer[128];  // Buffer to store received data
    int len = 0;
    int i=0;

    while (1) {
        // Poll for incoming data
        len = uart_poll_in(dev, recv_buffer[i++]);
        if (len > 0) {
            printk("Received: %s\n", recv_buffer);
        }

        k_msleep(100);  // Delay to avoid busy-waiting
    }
}

void main(void) {
    // Get the UART device binding
    dev = device_get_binding("UART_0");
    if (!dev) {
        printk("UART device not found!\n");
        return;
    }

    printk("UART polling example\n");

    // Start the UART receive thread
    k_thread_create(&uart_receive_thread, uart_receive_stack, K_THREAD_STACK_SIZEOF(uart_receive_stack),
                    (k_thread_entry_t)uart_receive, NULL, NULL, NULL, 0, 0, K_FOREVER);

    // Example data to send over UART
    const uint8_t data[] = "Hello from Zephyr!";
    
    // Send data via UART
    uart_send(data, sizeof(data) - 1);
    
    // Start receiving data in the polling mode
    uart_receive();
}


