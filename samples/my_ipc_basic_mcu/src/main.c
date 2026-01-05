#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>

#include <zephyr/sys/atomic.h>
#include <stdint.h>

#define SHARED_BUFFER ((volatile uint32_t*)0x00A1000000)

void main(void) {
    while(1) {
        if(SHARED_BUFFER[1] == 1) {  // Check flag
            uint32_t msg = SHARED_BUFFER[0];
            printk("R5F received: %c\n", msg);

            SHARED_BUFFER[1] = 0;   // Clear flag
        }
        //k_sleep(K_MSEC(10));        // Reduce CPU usage
k_busy_wait(1000000);  // ~1 second
    }
}

