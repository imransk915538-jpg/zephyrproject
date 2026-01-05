#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_BUFFER ((volatile uint32_t *)0x00A1000000ULL)

void main(void) {
    printk("R5F ready for char-by-char IPC\n");

    char buf[128];
    int idx = 0;

    while (1) {
        if (SHARED_BUFFER[1] == 1) {
            char c = (char)SHARED_BUFFER[0];
            SHARED_BUFFER[1] = 0;  // clear flag

            if (c == 0) 
	    {
                buf[idx] = '\0';
                printk("R5F received full message: %s\n", buf);
                idx = 0;  // reset for next message
            } 
	    else 
	    {
                if (idx < sizeof(buf) - 1) 
		{
                    buf[idx++] = c;
                }
            }
        }
//        k_sleep(K_MSEC(1));

	k_busy_wait(1000);  // ~1 milli second
    }
}

