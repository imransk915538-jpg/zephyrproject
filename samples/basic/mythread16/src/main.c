#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

struct k_thread my_thread1;
struct k_thread my_thread2;
struct k_thread my_thread3;
struct k_thread my_thread4;
#define my_stack_size 100
struct k_sem my_sem;
K_THREAD_STACK_DEFINE(my_area1,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area2,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area3,my_stack_size);// allocate my_area get size of 100
K_THREAD_STACK_DEFINE(my_area4,my_stack_size);// allocate my_area get size of 100
void my_fun(void *p1,void *,void *)
{
    int x=(int)p1;
    int i=0;
    while(1)
    {
	if((k_sem_take(&my_sem,K_FOREVER)) != 0)
	    printk("resouce is not recived\n");
	else
	{
		if(i++ == 5 )
		{
		    k_sem_give(&my_sem);
		    return;
		}
	    printk("im in thread %d\n",x);
	    printk("giving lock to next thread \n");
	    k_sleep(K_SECONDS(1));
	    k_sem_give(&my_sem);
	}
    }
}
int main(void)
{
//struct k_sem my_sem;  dont do here
    k_sem_init(&my_sem,1,4);
    k_tid_t my_id1=k_thread_create(&my_thread1,my_area1,K_THREAD_STACK_SIZEOF(my_area1),my_fun,INT_TO_POINTER(1),NULL,NULL,2,0,K_NO_WAIT);
    k_tid_t my_id2=k_thread_create(&my_thread2,my_area2,K_THREAD_STACK_SIZEOF(my_area2),my_fun,INT_TO_POINTER(2),NULL,NULL,2,0,K_SECONDS(1));
    k_tid_t my_id3=k_thread_create(&my_thread3,my_area3,K_THREAD_STACK_SIZEOF(my_area3),my_fun,INT_TO_POINTER(3),NULL,NULL,2,0,K_SECONDS(2));
    k_tid_t my_id4=k_thread_create(&my_thread4,my_area4,K_THREAD_STACK_SIZEOF(my_area4),my_fun,INT_TO_POINTER(4),NULL,NULL,2,0,K_SECONDS(3));
    printk("in main function\n");
    k_thread_join(my_id4,K_FOREVER);
    printk("all thread is terminated\n");
   
    return 0;
}
