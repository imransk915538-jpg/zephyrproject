/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/__assert.h>
#include <string.h>

/* Stack size and priority */
#define STACKSIZE 1024
#define PRIORITY 7

/* FIFO queue to store LED toggle messages */
struct printk_data_t {
    void *fifo_reserved; /* 1st word reserved for use by FIFO */
    uint32_t led;
    uint32_t cnt;
};

K_FIFO_DEFINE(printk_fifo);

/* Simulated LED blink function */
void blink_simulated(uint32_t sleep_ms, uint32_t id)
{
    int cnt = 0;

    while (1) {
        /* Simulate LED toggling */
        struct printk_data_t tx_data = { .led = id, .cnt = cnt };

        size_t size = sizeof(struct printk_data_t);
        char *mem_ptr = k_malloc(size);
        __ASSERT_NO_MSG(mem_ptr != 0);

        memcpy(mem_ptr, &tx_data, size);

        k_fifo_put(&printk_fifo, mem_ptr);

        k_msleep(sleep_ms);
        cnt++;
    }
}

/* Blink thread for LED 0 */
void blink0(void)
{
    blink_simulated(500, 0);
}

/* Blink thread for LED 1 */
void blink1(void)
{
    blink_simulated(1000, 1);
}

/* UART Output Thread - Prints LED state */
void uart_out(void)
{
    while (1) {
        struct printk_data_t *rx_data = k_fifo_get(&printk_fifo, K_FOREVER);
        printk("Simulated LED%d toggled; counter=%d\n", rx_data->led, rx_data->cnt);
        k_free(rx_data);
    }
}

/* Define threads */
K_THREAD_DEFINE(blink0_id, STACKSIZE, blink0, NULL, NULL, NULL, PRIORITY, 0, 0);
K_THREAD_DEFINE(blink1_id, STACKSIZE, blink1, NULL, NULL, NULL, PRIORITY, 0, 0);
K_THREAD_DEFINE(uart_out_id, STACKSIZE, uart_out, NULL, NULL, NULL, PRIORITY, 0, 0);

void main(void)
{
    printk("Starting Zephyr LED Simulation on QEMU/native_posix\n");
}

