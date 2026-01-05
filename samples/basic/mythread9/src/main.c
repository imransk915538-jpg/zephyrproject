#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
struct k_thread my_thread2;
#define my_stack_size 100

K_THREAD_STACK_DEFINE(my_area1,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area2,my_stack_size);// allocate my_area get size of 100
//my_area is array of strature so send my_area
struct k_sem my_sem;
//k_sem_init(&my_sem,1,2);
void my_fun(void *p1,void *,void *)
{
    int i=0;
    int num=(int)p1;
//    k_sem_take(&my_sem,K_NO_WAIT);
    k_sem_take(&my_sem,K_FOREVER);
    while(1)
    {
	if(i++ == 5)
	{
	    k_sem_give(&my_sem);
	    return;
	}
	else
	    printk("im in my function using thread %d -i- %d\n",num,i);
	k_sleep(K_MSEC(1000));  // adding sleep for every one while iteration
    }
}
int main(void)
{

//    k_sem_init(&my_sem,1,1);
    k_sem_init(&my_sem,0,1);
    k_tid_t my_id1=k_thread_create(&my_thread1,my_area1,K_THREAD_STACK_SIZEOF(my_area1),my_fun,INT_TO_POINTER(1),NULL,NULL,2,0,K_NO_WAIT);
    k_tid_t my_id2=k_thread_create(&my_thread2,my_area2,K_THREAD_STACK_SIZEOF(my_area2),my_fun,INT_TO_POINTER(2),NULL,NULL,5,0,K_NO_WAIT);
   k_sem_give(&my_sem); // when count value 0 give na then give this line in main so that thread will get lock
    printk("in main function\n");
    printk("Thread created with ID: %p\n", my_id1);
    printk("Thread created with ID: %p\n", my_id2);
    k_thread_join(my_id1,K_FOREVER);   //corect
//    k_thread_join(&my_thread1,K_FOREVER);
    k_thread_join(&my_thread2,K_FOREVER);
    printk("Thread terminated\n");


    return 0;
}
