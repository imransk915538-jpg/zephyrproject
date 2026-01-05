/*
 * Copyright (c) 2012-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#define LARGE_ARRAY_SIZE (10 * 1024) // 35 KB > 32 KB ATCM

/* Large global array to force firmware size > 32 KB */
static uint8_t large_array[LARGE_ARRAY_SIZE];
//static uint32_t small_array[LARGE_ARRAY_SIZE]={100,200};
void fucn1(void)
{
    int x=10;
    printf("in ddr location -%p\n",&x);
}
void fucn2(void)
{
    int x=10;
    printf("in ddr location -%p\n",&x);
    printf("in ddr location\n");
}
void fucn3(void)
{
    int x=10;
    printf("in ddr location -%p\n",&x);
    printf("in ddr location\n");
}
int main(void)
{
	printf("Hello World! %s\n", CONFIG_BOARD_TARGET);

	printk("Hello Zephyr!\n");

    /* Initialize the large array to prevent optimization */
  /* for (int i = 0; i < 5; i++) {
    printk("Large array %d index %p ADDRES byte: %d\n", i,&small_array[i],small_array[i]);
    }*/

    for (int i = 0; i < 5; i++) {
	fucn1();
	fucn2();
	fucn3();
    printk("Large array %d index %p ADDRES byte: %d\n", i,&large_array[i],large_array[i]);
    }
   /* for (int i = 0; i < 5; i++) {
    printk("Large array %d index %p ADDRES byte: %d\n", i,&small_array[i],small_array[i]);
    }*/
	return 0;
}
