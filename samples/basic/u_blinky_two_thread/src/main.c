/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   1000

/* LED 1 Blink Thread */
void led1_blink_thread(void *arg1, void *arg2, void *arg3)
{
    bool led1_state = false;

    while (1) {
	printk("in thread1\n");
        led1_state = !led1_state;
        printk("LED 1 state: %s\n", led1_state ? "ON" : "OFF");
        k_msleep(SLEEP_TIME_MS);
    }
}

/* LED 2 Blink Thread */
void led2_blink_thread(void *arg1, void *arg2, void *arg3)
{
    bool led2_state = false;

    while (1) {
	printk("in thread2\n");
        led2_state = !led2_state;
        printk("LED 2 state: %s\n", led2_state ? "ON" : "OFF");
        k_msleep(SLEEP_TIME_MS * 2);  // LED 2 blinks slower
    }
}

/* Define the LED blink threads */
#define STACK_SIZE      1024
#define THREAD_PRIORITY 7

K_THREAD_DEFINE(led1_thread, STACK_SIZE, led1_blink_thread, NULL, NULL, NULL, THREAD_PRIORITY, 0, 0);
K_THREAD_DEFINE(led2_thread, STACK_SIZE, led2_blink_thread, NULL, NULL, NULL, THREAD_PRIORITY, 0, 0);

void main(void)
{
    printk("Starting Zephyr Dual LED Blink Simulation\n");
}

