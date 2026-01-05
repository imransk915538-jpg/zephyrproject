#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <stdint.h>

// ---------------- Shared Memory IPC ----------------
#define SHARED_ADDR 0x00A1000000ULL

#define CMD_LINUX_ON   3
#define CMD_LINUX_OFF  4

typedef struct {
    volatile uint32_t status;
    volatile uint32_t cmd_id;
    volatile uint32_t args[4];
    volatile uint32_t result;
} ipc_msg_t;

#define SHARED_MSG ((volatile ipc_msg_t *)SHARED_ADDR)

// ---------------- GPIO Configuration ----------------
#define LED_PIN 2   // Pick one GPIO pin for LED (change to match your board)

const struct device *gpio_dev;

// ----------------------------------------------------
void main(void)
{
    printk("R5F: IPC + single LED control example booting...\n");

    // Initialize GPIO controller
    gpio_dev = DEVICE_DT_GET(DT_NODELABEL(mcu_gpio0));  // Change gpio1 → gpio0 if needed
    if (!device_is_ready(gpio_dev)) {
        printk("R5F: GPIO device not ready!\n");
        return;
    }

    if (gpio_pin_configure(gpio_dev, LED_PIN, GPIO_OUTPUT) < 0) {
        printk("R5F: Failed to configure LED pin\n");
        return;
    }

    // Turn LED off initially
    gpio_pin_set(gpio_dev, LED_PIN, 0);
    printk("R5F: Waiting for ON/OFF commands from Linux...\n");

    while (1) {
        if (SHARED_MSG->status == 1) { // new command from Linux
            if (SHARED_MSG->cmd_id == CMD_LINUX_ON) {
                printk("R5F: Received ON command from Linux\n");
                gpio_pin_set(gpio_dev, LED_PIN, 1);
                SHARED_MSG->result = 1;
                SHARED_MSG->status = 2;
            } 
            else if (SHARED_MSG->cmd_id == CMD_LINUX_OFF) {
                printk("R5F: Received OFF command from Linux\n");
                gpio_pin_set(gpio_dev, LED_PIN, 0);
                SHARED_MSG->result = 0;
                SHARED_MSG->status = 2;
            } 
            else {
                printk("R5F: Unknown command %u\n", SHARED_MSG->cmd_id);
                SHARED_MSG->result = 0xDEAD;
                SHARED_MSG->status = 2;
            }
        }

       // k_sleep(K_MSEC(50)); // small delay
	k_busy_wait(1000);
    }
}

