#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
//struct k_thread my_thread2;
//struct k_thread my_thread3;
#define my_stack_size 100

K_THREAD_STACK_DEFINE(my_area1,my_stack_size);// allocate my_area get size of 100
//K_THREAD_STACK_DEFINE(my_area2,my_stack_size);// allocate my_area get size of 100
//K_THREAD_STACK_DEFINE(my_area3,my_stack_size);// allocate my_area get size of 100
//my_area is array of strature so send my_area
//struct k_sem my_sem;
//k_sem_init(&my_sem,1,2);
//K_SEM_DEFINE(my_sem,2,5);
void my_fun(void *p1,void *,void *)
{
    const int my_id =(int )p1;
    int i=0;
//  k_sem_take(&my_sem,K_NO_WAIT);
//    k_sem_take(&my_sem,K_FOREVER);
//    if(k_sem_take(&my_sem,K_MSEC(1000))!=0)
    //if(k_sem_take(&my_sem,K_NO_WAIT)!=0)
  //  if(k_sem_take(&my_sem,K_FOREVER)!=0)
    //printk("lock not available with in the time\n");
    //else
    {
    while(1)
    {
	if(i++ == 10)
	{
//	    k_sem_give(&my_sem);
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

    //k_sem_init(&my_sem,1,10);
//    K_SEM_DEFINE(my_sem,1,10);  compile time
    k_tid_t my_id1=k_thread_create(&my_thread1,my_area1,K_THREAD_STACK_SIZEOF(my_area1),my_fun,INT_TO_POINTER(1),NULL,NULL,2,0,K_NO_WAIT);
    //k_tid_t my_id2=k_thread_create(&my_thread2,my_area2,K_THREAD_STACK_SIZEOF(my_area2),my_fun,INT_TO_POINTER(2),NULL,NULL,5,0,K_SECONDS(2));
    //k_tid_t my_id3=k_thread_create(&my_thread3,my_area3,K_THREAD_STACK_SIZEOF(my_area3),my_fun,INT_TO_POINTER(3),NULL,NULL,5,0,K_SECONDS(3));
    printk("in main function\n");
    printk("Thread created with ID: %p\n", my_id1);
    //printk("Thread created with ID: %p\n", my_id2);
    //printk("Thread created with ID: %p\n", my_id3);
//    k_thread_join(my_id1,K_FOREVER);   //corect
//    k_thread_join(&my_thread1,K_FOREVER);
    //k_thread_join(&my_thread2,K_FOREVER);
    //k_thread_join(&my_thread3,K_FOREVER);
    printk("thread is suspending\n");
    k_thread_suspend(my_id1);
    k_sleep(K_SECONDS(3));
    printk("thread is resume\n");
    //k_thread_resume(my_id1);
    k_thread_resume(&my_thread1);
    k_sleep(K_SECONDS(3));
    printk("abort the thread\n");
    k_thread_abort(my_id1);
    k_sleep(K_SECONDS(2));
 //   k_thread_start(my_id1);    after abort it cant be started
    k_thread_join(my_id1,K_FOREVER);   //corect  here we have to wait for threads to finish otherwise main thread will terminte then running threads is carry on
   // k_thread_join(&my_thread1,K_FOREVER);   //corect  here we have to wait for threads to finish otherwise main thread will terminte then running threads is carry on
    printk("Thread terminated\n");


    return 0;
}
