#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>
#include <string.h>

#define SHARED_BUFFER ((volatile uint32_t *)0x00A1000000ULL)

void send_response(const char *msg) {
    for (int i = 0; msg[i] != '\0'; i++) {
        SHARED_BUFFER[2] = (uint32_t)msg[i];
        SHARED_BUFFER[3] = 1;
        while (SHARED_BUFFER[3] == 1) {
//            k_sleep(K_MSEC(1));
	    
k_busy_wait(1000);  // ~1 second
        }
    }
    SHARED_BUFFER[2] = 0;  // null terminator
    SHARED_BUFFER[3] = 1;
    while (SHARED_BUFFER[3] == 1) {
//        k_sleep(K_MSEC(1));

k_busy_wait(1000);  // ~1 second
    }
}

void main(void) {
    printk("R5F IPC ready\n");

    char buf[128];
    int idx = 0;

    while (1) {
        if (SHARED_BUFFER[1] == 1) {         // flag from A53
            char c = (char)SHARED_BUFFER[0];
            SHARED_BUFFER[1] = 0;            // clear flag

            if (c == 0) {                    // end of string
                buf[idx] = '\0';
                printk("R5F received: %s\n", buf);

                // Send reply back to Linux
                send_response("Hello back from R5F!");
                idx = 0;
            } else {
                if (idx < sizeof(buf) - 1) {
                    buf[idx++] = c;
                }
            }
        }
       // k_sleep(K_MSEC(1));
k_busy_wait(1000);  // ~1 second
    }
}

