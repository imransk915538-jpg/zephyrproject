/*
 * Copyright (c) 2016 Intel Corporation.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>

#define USB_UART_DEVICE DT_NODELABEL(cdc_acm_uart0)

void main(void) {
    // Enable USB device stack
const    struct device *uart_dev=DEVICE_DT_GET(DT_NODELABEL(uart0));
    if (usb_enable(NULL)) {
        printk("USB initialization failed\n");
        return;
    }

    printk("USB CDC initialized, waiting for host...\n");

    // Get the USB CDC ACM device
    const struct device *dev = DEVICE_DT_GET(USB_UART_DEVICE);
    if (!device_is_ready(dev)) {
        printk("USB UART device not ready!\n");
        return;
    }

    // Wait for Data Terminal Ready (DTR) signal
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
        printk("Waiting for terminal connection...\n");
        k_sleep(K_MSEC(100));
    }

    printk("Terminal connected!\n");

    // Send data to the connected terminal
    const uint8_t data[] = "Hello from Zephyr USB CDC!\r\n";
    size_t i;
    for (i = 0; data[i] != '\0'; i++) {
        uart_poll_out(dev, data[i]);
//	printk("\n");
    }
    uint8_t data1[10];
    for (i = 0; i < 10; i++) {
    printk("Waiting for character %d...\n", i + 1);

    // Poll for data and read it when available
    while (uart_poll_in(dev, &data1[i]) != 0) {
        // No data available yet, so print a message and wait
        printk("No data available yet...\n");
        k_sleep(K_MSEC(100));  // Adjust sleep for timing if needed
    }

    printk("Received char: %c\n", data1[i]);
}
    for (i = 0; data1[i] != '\0'; i++) {
        uart_poll_out(dev, data1[i]);
	printk("\n");
    }
    // Enter an infinite loop to keep the program running
    while (1) {
        k_sleep(K_SECONDS(1));
    }
}

