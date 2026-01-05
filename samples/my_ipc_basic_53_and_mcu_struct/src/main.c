#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SHARED_ADDR 0x00A1000000ULL

#define CMD_ECHO      1
#define CMD_ADD_NUMS  2

typedef struct {
    volatile uint32_t status;   // 0=EMPTY, 1=REQUEST, 2=RESPONSE
    volatile uint32_t cmd_id;   // command ID
    volatile uint32_t args[4];  // arguments
    volatile uint32_t result;   // return value
} ipc_msg_t;

#define SHARED_MSG ((volatile ipc_msg_t *)SHARED_ADDR)

void main(void) {
    printk("R5F structured IPC ready\n");

    while (1) {
        if (SHARED_MSG->status == 1) {  // REQUEST
            switch (SHARED_MSG->cmd_id) {
            case CMD_ECHO:
                printk("R5F: ECHO request arg0=%u\n", SHARED_MSG->args[0]);
                SHARED_MSG->result = SHARED_MSG->args[0];
                break;

            case CMD_ADD_NUMS:
                printk("R5F: ADD_NUMS request %u + %u\n",
                       SHARED_MSG->args[0], SHARED_MSG->args[1]);
                SHARED_MSG->result =
                    SHARED_MSG->args[0] + SHARED_MSG->args[1];
                break;

            default:
                printk("R5F: Unknown cmd_id=%u\n", SHARED_MSG->cmd_id);
                SHARED_MSG->result = 0xDEAD;
                break;
            }

            SHARED_MSG->status = 2; // RESPONSE
        }

      //  k_sleep(K_MSEC(1)); // avoid busy loop
 k_busy_wait(1000);
    }
}

