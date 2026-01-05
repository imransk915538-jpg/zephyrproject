/*
 * Copyright (c) 2012-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#define LARGE_ARRAY_SIZE (35 * 1024) // 35 KB > 32 KB ATCM

/* Large global array to force firmware size > 32 KB */
//static uint32_t large_array[LARGE_ARRAY_SIZE];
//static uint32_t small_array[LARGE_ARRAY_SIZE]={100,200};
void foo(void) {
    printk("Executing from DRSM FOO\n");
}

int main(void)
{
	printf("Hello World! %s\n", CONFIG_BOARD_TARGET);

	printk("Hello Zephyr!\n");
 foo();  // This function is in DDR


  /*  for (int i = 0; i < 10; i++) {
    printk("in ddr Large array %d index %p ADDRES byte: %d\n", i,&large_array[i],large_array[i]);
    }
    for (int i = 0; i < 5; i++) {
    printk("in ddr small array %d index %p ADDRES byte: %d\n", i,&small_array[i],small_array[i]);
    }*/
	return 0;
}
