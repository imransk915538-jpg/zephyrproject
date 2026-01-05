/*
 * Copyright (c) 2012-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>

int main(void)
{
// __enable_irq(); // Enable global interrupts
       while(1)
       {
	printf("Hello World! %s\n", CONFIG_BOARD_TARGET);

	k_sleep(K_MSEC(1000));  // Wait 1 second
//k_busy_wait(1000000); // ~1 sec
       }

	return 0;
}
