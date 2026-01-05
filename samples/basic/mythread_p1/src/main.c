#include <zephyr.h>
#include <sys/printk.h>

#define STACK_SIZE 512
#define PRIORITY_A 1
#define PRIORITY_B 2
#define PRIORITY_C 0  // Highest priority

K_THREAD_STACK_DEFINE(stack_A, STACK_SIZE);
K_THREAD_STACK_DEFINE(stack_B, STACK_SIZE);
K_THREAD_STACK_DEFINE(stack_C, STACK_SIZE);

struct k_thread thread_A_data;
struct k_thread thread_B_data;
struct k_thread thread_C_data;

void thread_A(void *arg1, void *arg2, void *arg3)
{
    while (1) {
        printk("Thread A running\n");
        k_sleep(K_MSEC(1000));  // Sleep to allow others to run
    }
}

void thread_B(void *arg1, void *arg2, void *arg3)
{
    while (1) {
        printk("Thread B running\n");
        k_sleep(K_MSEC(1000));
    }
}

void thread_C(void *arg1, void *arg2, void *arg3)
{
    printk("Thread C running (high priority, one-time)\n");
}

void main(void)
{
    printk("Main thread starting\n");

    // Create threads
    k_thread_create(&thread_A_data, stack_A, STACK_SIZE,
                    thread_A, NULL, NULL, NULL,
                    PRIORITY_A, 0, K_NO_WAIT);

    k_thread_create(&thread_B_data, stack_B, STACK_SIZE,
                    thread_B, NULL, NULL, NULL,
                    PRIORITY_B, 0, K_NO_WAIT);

    k_thread_create(&thread_C_data, stack_C, STACK_SIZE,
                    thread_C, NULL, NULL, NULL,
                    PRIORITY_C, 0, K_NO_WAIT);
}

