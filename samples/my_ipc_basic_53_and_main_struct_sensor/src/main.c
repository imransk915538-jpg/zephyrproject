#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_ADDR 0x00A2000000ULL

#define CMD_SENSOR_DATA 1
#define CMD_LINUX_REPLY 2

typedef struct {
    volatile uint32_t status;
    volatile uint32_t cmd_id;
    volatile uint32_t args[4];
    volatile uint32_t result;
} ipc_msg_t;

#define SHARED_MSG ((volatile ipc_msg_t *)SHARED_ADDR)

void main(void) {
    printk("** R5F IPC example booting **\n");

    uint32_t last_linux_cmd = 0;

    while (1) {
        // 1️⃣ Send sensor data when buffer EMPTY
        if (SHARED_MSG->status == 0) {
            SHARED_MSG->cmd_id = CMD_SENSOR_DATA;
            SHARED_MSG->args[0] = 1234;  // sensor1
            SHARED_MSG->args[1] = 5678;  // sensor2
            SHARED_MSG->status = 1;      // REQUEST
            printk("R5F: Sensor data sent: %u, %u\n",
                   SHARED_MSG->args[0], SHARED_MSG->args[1]);
        }

        // 2️⃣ Process Linux command only once
        if (SHARED_MSG->status == 1 && SHARED_MSG->cmd_id == CMD_LINUX_REPLY
            && SHARED_MSG->cmd_id != last_linux_cmd) {

            last_linux_cmd = SHARED_MSG->cmd_id;
            printk("R5F: Received Linux command: args[0]=%u\n",
                   SHARED_MSG->args[0]);

            SHARED_MSG->result = SHARED_MSG->args[0] + 100; // example response
            SHARED_MSG->status = 2; // RESPONSE
        }

        // 3️⃣ Clear last command after Linux acknowledged
        if (SHARED_MSG->status == 0 && last_linux_cmd != 0) {
            last_linux_cmd = 0;
        }

        k_sleep(K_MSEC(500)); // send every 500ms
// k_busy_wait(1000000);
    }
}




#if 0
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_ADDR 0x00A2000000ULL

#define CMD_SENSOR_DATA 1
#define CMD_LINUX_REPLY 2

typedef struct {
    volatile uint32_t status;
    volatile uint32_t cmd_id;
    volatile uint32_t args[4];
    volatile uint32_t result;
} ipc_msg_t;

#define SHARED_MSG ((volatile ipc_msg_t *)SHARED_ADDR)

void main(void) {
    printk("** R5F IPC example booting **\n");

    while (1) {
        // 1️⃣ Send sensor data when buffer EMPTY
        if (SHARED_MSG->status == 0) {
            SHARED_MSG->cmd_id = CMD_SENSOR_DATA;
            SHARED_MSG->args[0] = 1234;  // sensor1
            SHARED_MSG->args[1] = 5678;  // sensor2
            SHARED_MSG->status = 1;      // REQUEST
            printk("R5F: Sensor data sent: %u, %u\n",
                   SHARED_MSG->args[0], SHARED_MSG->args[1]);
        }

        // 2️⃣ Check for Linux command
        if (SHARED_MSG->status == 1 && SHARED_MSG->cmd_id == CMD_LINUX_REPLY) {
            printk("R5F: Received Linux command: args[0]=%u\n", SHARED_MSG->args[0]);
            // Optionally respond
            SHARED_MSG->result = SHARED_MSG->args[0] + 100; 
            SHARED_MSG->status = 2; // RESPONSE
        }

        // 3️⃣ Clear acknowledged sensor buffer
        if (SHARED_MSG->status == 2 && SHARED_MSG->cmd_id == CMD_SENSOR_DATA) {
            SHARED_MSG->status = 0; // ready for next sensor data
        }

        k_sleep(K_MSEC(500));
    }
}



#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_ADDR 0x00A2000000ULL

#define CMD_SENSOR_DATA 1

typedef struct {
    volatile uint32_t status;
    volatile uint32_t cmd_id;
    volatile uint32_t args[4];
    volatile uint32_t result;
} ipc_msg_t;

#define SHARED_MSG ((volatile ipc_msg_t *)SHARED_ADDR)

void main(void) {
    printk("R5F sending sensor data to A53\n");

    while (1) {
        // Wait until buffer is EMPTY
        if (SHARED_MSG->status == 0) {
            SHARED_MSG->cmd_id = CMD_SENSOR_DATA;
            
            // Example sensor read
            SHARED_MSG->args[0] = 1234;      // sensor value
            SHARED_MSG->args[1] = 5678;      // optional additional data

            SHARED_MSG->status = 1;           // mark as REQUEST
            printk("R5F: Sensor data sent: %u, %u\n",
                   SHARED_MSG->args[0], SHARED_MSG->args[1]);
        }

        // Wait for Linux to acknowledge (status=2)
        if (SHARED_MSG->status == 2) {
            SHARED_MSG->status = 0;           // clear buffer for next data
        }

        k_sleep(K_MSEC(500)); // send every 500ms
    }
}
#endif
