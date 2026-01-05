#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define MY_STACK_SIZE 500
#define MY_PRIORITY 5

K_THREAD_STACK_DEFINE(my_stack_area, MY_STACK_SIZE);
struct k_thread my_thread_data;

void my_entry_point(void *unused1, void *unused2, void *unused3)
{
    int i = 0;
    while (1)
    {
        if (i++ == 5)
        {
            return; /* Thread terminates when i reaches 5 */
        }
        else
        {
            printk("I'm in entry function, iteration: %d\n", i);
            k_sleep(K_MSEC(500)); // Allow CPU to switch tasks
        }
    }
}

int main()
{
    k_tid_t my_tid = k_thread_create(&my_thread_data, my_stack_area,
                                     K_THREAD_STACK_SIZEOF(my_stack_area),
                                     my_entry_point,
                                     NULL, NULL, NULL,
                                     MY_PRIORITY, 0, K_NO_WAIT);

    k_thread_join(my_tid, K_FOREVER); // Wait for the thread to finish
    printk("Thread execution finished\n");

    return 0;
}

