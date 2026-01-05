#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
struct k_thread my_thread2;

#define MY_STACK_SIZE 100
K_MUTEX_DEFINE(my_mutex);
K_CONDVAR_DEFINE(my_condvar);

K_THREAD_STACK_DEFINE(my_area1, MY_STACK_SIZE);
K_THREAD_STACK_DEFINE(my_area2, MY_STACK_SIZE);

void my_fun(void *p1, void *, void *) {
    int x = (int)p1;
    int i = 0;

    k_mutex_lock(&my_mutex, K_FOREVER);  // Lock before entering loop

    while (i <= 5) {
        printk("in my fun, thread %d and value of i %d\n", x, i++);
        
        if (i == 3) {
            printk("waiting for signal\n");
            k_condvar_wait(&my_condvar, &my_mutex, K_FOREVER);
            printk("Signal received, resuming execution\n");
        }
//	k_sleep(K_SECONDS(1));
    }

    k_mutex_unlock(&my_mutex);  // Unlock after completing work
}

void my_fun1(void *p1, void *, void *) {
    int x = (int)p1;
    int i = 0;

    k_sleep(K_SECONDS(1));  // Ensure Thread 1 starts first

    k_mutex_lock(&my_mutex, K_FOREVER);  // Lock before signaling

    while (i <= 5) {
        printk("in my fun1, thread %d and value of i %d\n", x, i++);

       if (i == 4) 
	{
            printk("giving signal\n");
            k_condvar_signal(&my_condvar);  // Signal Thread 1
	    break; //other wise thread2 will still running till i equal to 5 then thread1 start
        }
	
	k_sleep(K_SECONDS(1));
    }

    k_mutex_unlock(&my_mutex);  // Unlock after completing work
}

int main(void) {
    k_tid_t my_id1 = k_thread_create(&my_thread1, my_area1, K_THREAD_STACK_SIZEOF(my_area1),
                                     my_fun, INT_TO_POINTER(1), NULL, NULL, 3, 0, K_NO_WAIT);
    k_tid_t my_id2 = k_thread_create(&my_thread2, my_area2, K_THREAD_STACK_SIZEOF(my_area2),
                                     my_fun1, INT_TO_POINTER(2), NULL, NULL, 5, 0, K_SECONDS(1));

    printk("in main function\n");

//    k_thread_join(my_id1, K_FOREVER);
    k_thread_join(my_id1, K_NO_WAIT);
   k_thread_join(my_id2, K_FOREVER);
  //  k_thread_join(my_id2, K_NO_WAIT);

    printk("all threads terminated\n");

    return 0;
}

