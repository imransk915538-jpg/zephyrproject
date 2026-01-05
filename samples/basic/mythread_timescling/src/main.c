#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define STACK_SIZE 1024

K_THREAD_STACK_DEFINE(stack1, STACK_SIZE);
K_THREAD_STACK_DEFINE(stack2, STACK_SIZE);

struct k_thread thread1;
struct k_thread thread2;

void thread_func1(void *a, void *b, void *c)
{
    int i = 0;
        printk("THREAD 1   i=%d\n", i++);
    while (1) 
    {
	if(i==500)
	    break;
       printk("THREAD 1   i=%d\n", i++);
//        k_busy_wait(5000); // 5 ms busy
//k_msleep(1);
//k_usleep(1);
    }
}

void thread_func2(void *a, void *b, void *c)
{
    int j = 0;
        printk("  THREAD 2   j=%d\n", j++);
    while (1) 
    {
	if(j==500)
	    break;
        printk("  THREAD 2   j=%d\n", j++);
//        k_busy_wait(5000); // 5 ms busy
//k_msleep(1);
//k_usleep(1);
    }
}

int main(void)
{
    printk("Starting two-thread time slicing test...\n");

    k_thread_create(
        &thread1, stack1, STACK_SIZE,
        thread_func1, NULL, NULL, NULL,
        0, 0, K_NO_WAIT        // priority 0
    );

    k_thread_create(
        &thread2, stack2, STACK_SIZE,
        thread_func2, NULL, NULL, NULL,
        0, 0, K_NO_WAIT        // same priority
    );

    // Main does nothing, stays out of the way
    while (1) {
        k_sleep(K_FOREVER);
    }
    return 0;
}

