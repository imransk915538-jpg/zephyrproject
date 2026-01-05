#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_ADDR 0x00A1000000ULL

// Shared data structure
typedef struct {
    volatile uint32_t status;    // 0=EMPTY, 1=FULL
    volatile uint32_t timestamp;
    volatile uint32_t value;
} sensor_data_t;

#define SHARED_SENSOR ((volatile sensor_data_t *)SHARED_ADDR)

void main(void) {
    printk("R5F Producer: sensor simulation ready\n");

    uint32_t counter = 0;
    SHARED_SENSOR->status = 0;  // mark EMPTY initially

    while (1) {
        if (SHARED_SENSOR->status == 0) {  // Only write if EMPTY
            SHARED_SENSOR->timestamp = k_uptime_get_32();
            SHARED_SENSOR->value = counter++;
            SHARED_SENSOR->status = 1;  // Mark as FULL

            printk("R5F: produced ts=%u value=%u\n",
                   SHARED_SENSOR->timestamp, SHARED_SENSOR->value);
        }

//        k_sleep(K_MSEC(100));  // simulate sensor sampling rate (10 Hz)
	k_busy_wait(100000);
    }
}

