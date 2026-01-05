/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   1000

void led_blink_thread(void *arg1, void *arg2, void *arg3)
{
    bool led_state = false;

    while (1) {
        led_state = !led_state;
        printk("Simulated LED state: %s\n", led_state ? "ON" : "OFF");
        k_msleep(SLEEP_TIME_MS);
    }
}

/* Define the LED blink thread */
#define STACK_SIZE      1024
#define THREAD_PRIORITY 7
K_THREAD_DEFINE(led_thread, STACK_SIZE, led_blink_thread, NULL, NULL, NULL, THREAD_PRIORITY, 0, 0);

void main(void)
{
    printk("Starting Zephyr LED Blink Simulation\n");
//K_THREAD_DEFINE(led_thread, STACK_SIZE, led_blink_thread, NULL, NULL, NULL, THREAD_PRIORITY, 0, 0);
}

