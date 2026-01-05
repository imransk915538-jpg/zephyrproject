#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
struct k_thread my_thread2;
#define my_stack_size 100

K_THREAD_STACK_DEFINE(my_area1,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area2,my_stack_size);// allocate my_area get size of 100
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
int main(void)
{
    //k_tid_t id=k_thread_create(&my_thread,&my_area,my_stack_size,my_fun,NULL,NULL,NULL,5,0,K_NO_WAIT);
    // my_area is array of stature so send my_area
  //  k_tid_t my_id=k_thread_create(&my_thread,my_area,my_stack_size,my_fun,NULL,NULL,NULL,5,0,K_NO_WAIT);
    //use k_thread_stack_sizeof(my_area)  comapre to hardcode value
    //k_tid_t my_id=k_thread_create(&my_thread,my_area,K_THREAD_STACK_SIZEOF(my_area),my_fun,NULL,NULL,NULL,5,0,K_NO_WAIT);
    k_tid_t my_id1=k_thread_create(&my_thread1,my_area1,K_THREAD_STACK_SIZEOF(my_area1),my_fun,NULL,NULL,NULL,2,0,K_SECONDS(5));
    k_tid_t my_id2=k_thread_create(&my_thread2,my_area2,K_THREAD_STACK_SIZEOF(my_area2),my_fun,NULL,NULL,NULL,5,0,K_SECONDS(5));
    printk("in main function\n");
    printk("Thread created with ID: %p\n", my_id1);
    printk("Thread created with ID: %p\n", my_id2);
    k_thread_join(my_id1,K_FOREVER);   //corect
//    k_thread_join(&my_thread1,K_FOREVER);
    k_thread_join(&my_thread2,K_FOREVER);
    printk("Thread terminated\n");


    return 0;
}
