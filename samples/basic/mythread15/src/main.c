#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
struct k_thread my_thread2;
#define my_stack_size 100

K_THREAD_STACK_DEFINE(my_area1,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area2,my_stack_size);// allocate my_area get size of 100
void my_fun(void *p1,void *,void *)
{
    const int my_id =(int )p1;
    int i=0;
    while(1)
    {
	if(i++ == 5)
	{
	    return;
	}
	else
	    printk("thread %d executing %d times \n",my_id,i);
/*	if(i==3)
	{
	    printk("give cpu to next thread\n");
//	    k_yield();
	}*/
	k_sleep(K_MSEC(1000));  // adding sleep for every one while iteration
    }
    }
void my_fun1(void *p1,void *,void *)
{
    const int my_id =(int )p1;
    int i=0;
    while(1)
    {
	if(i++ == 5)
	{
	    return;
	}
	else
	    printk("thread %d executing %d times \n",my_id,i);
/*	if(i==3)
	{
	    printk("give cpu to next thread\n");
	    k_yield();
	}*/
	k_sleep(K_MSEC(1000));  // adding sleep for every one while iteration
    }
    }
int main(void)
{

    k_tid_t my_id1=k_thread_create(&my_thread1,my_area1,K_THREAD_STACK_SIZEOF(my_area1),my_fun,INT_TO_POINTER(1),NULL,NULL,2,0,K_NO_WAIT);
    k_tid_t my_id2=k_thread_create(&my_thread2,my_area2,K_THREAD_STACK_SIZEOF(my_area2),my_fun,INT_TO_POINTER(2),NULL,NULL,2,0,K_SECONDS(1));
    printk("in main function\n");
    printk("Thread created with ID: %p\n", my_id1);
    printk("Thread created with ID: %p\n", my_id2);
    printk("yhread1\n");
    k_thread_join(my_id1,K_FOREVER);
    printk("thread2\n");
    k_thread_join(my_id2,K_FOREVER);
    printk("Thread terminated\n");
    return 0;
}
