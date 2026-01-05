#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

//struct k_thread my_thread;  no need name automatically take
#define my_stack_size 100

//K_THREAD_STACK_DEFINE(my_area,my_stack_size);// allocate my_area get size of 100   we mention in k thread define in that stack size we define
//my_area is array of strature so send my_area
void my_fun(void *,void *,void *)
{
    int i=0;
    while(1)
    {
	if(i++ == 5)
	    return;
	else
	    printk("im in my function using thread %d\n",i);
	k_sleep(K_MSEC(1000));  // adding sleep for every one while iteration
    }
}
//K_THREAD_DEFINE(my_thread,my_stack_size,my_fun,NULL,NULL,NULL,5,0,0);
K_THREAD_DEFINE(my_thread1,my_stack_size,my_fun,NULL,NULL,NULL,5,K_USER,2000);
K_THREAD_DEFINE(my_thread2,my_stack_size,my_fun,NULL,NULL,NULL,5,K_USER,4000);
int main(void)
{
    printk("in main function\n");
    k_thread_join(my_thread1,K_FOREVER);
    k_thread_join(my_thread2,K_FOREVER);
    printk("thread id is %p\n",my_thread1);
    printk("thread id is %p\n",my_thread2);
    printk("threads execution is finished\n");
    return 0;
    //output:withjoin
    /*in main function
im in my function using thread 1
im in my function using thread 2
im in my function using thread 3
im in my function using thread 4
im in my function using thread 5
thread execution is finished*/
}
