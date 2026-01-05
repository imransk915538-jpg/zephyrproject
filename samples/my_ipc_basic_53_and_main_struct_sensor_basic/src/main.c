#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_ADDR 0x00A2000000ULL

typedef struct {
    volatile uint32_t timestamp;
    volatile uint32_t value;
} sensor_data_t;

#define SHARED_SENSOR ((volatile sensor_data_t *)SHARED_ADDR)

void main(void) {
    printk("R5F sensor producer ready\n");

    uint32_t counter = 0;

    while (1) {
        SHARED_SENSOR->timestamp = k_uptime_get_32();
        SHARED_SENSOR->value = counter++;

        printk("R5F: wrote value=%u\n", SHARED_SENSOR->value);

        k_sleep(K_MSEC(100)); // 10 Hz
    }
}

