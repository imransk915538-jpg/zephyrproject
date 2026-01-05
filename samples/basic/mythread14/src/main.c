#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
struct k_thread my_thread2;
#define my_stack_size 100

K_THREAD_STACK_DEFINE(my_area1,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area2,my_stack_size);// allocate my_area get size of 100
//struct k_mutex my_mutex;
//k_mutex_init(&my_mutex); do in inside main before theard creation
K_MUTEX_DEFINE(my_mutex);
void my_fun(void *p1,void *,void *)
{
    const int my_id =(int )p1;
    int i=0;
    //if(k_mutex_lock(&my_mutex,K_FOREVER) != 0)
    //if(k_mutex_lock(&my_mutex,K_SECONDS(2)) != 0)  //not getting locak
    if(k_mutex_lock(&my_mutex,K_SECONDS(5)) != 0)
       printk("didnt get lock with in timeout\n");
   else    
    {
	printk("number of lock times %d\n",my_mutex.lock_count);
    while(1)
    {

	if(i++ == 5)
	{
	    k_mutex_unlock(&my_mutex);
	    return;
	}
	else
	    printk("thread %d executing %d times \n",my_id,i);
	k_sleep(K_MSEC(1000));  // adding sleep for every one while iteration
    }
    }
}
int main(void)
{
//    k_mutex_init(&my_mutex);   //no need for macro

    k_tid_t my_id1=k_thread_create(&my_thread1,my_area1,K_THREAD_STACK_SIZEOF(my_area1),my_fun,INT_TO_POINTER(1),NULL,NULL,2,0,K_NO_WAIT);
    k_tid_t my_id2=k_thread_create(&my_thread2,my_area2,K_THREAD_STACK_SIZEOF(my_area2),my_fun,INT_TO_POINTER(2),NULL,NULL,2,0,K_SECONDS(1));
    printk("in main function\n");
    printk("Thread created with ID: %p\n", my_id1);
    printk("Thread created with ID: %p\n", my_id2);
/*    printk("thread is suspending\n");
    k_thread_suspend(my_id1);
    k_sleep(K_SECONDS(1));
    printk("thread is resume\n");
    k_thread_resume(my_id1);
    k_sleep(K_SECONDS(1));
    printk("thread is abort\n");
    k_thread_abort(my_id1);
    k_sleep(K_SECONDS(1));*/
    k_thread_join(my_id1,K_FOREVER);
    k_thread_join(my_id2,K_FOREVER);
    printk("Thread terminated\n");
    return 0;
}
