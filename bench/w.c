// How long does NVIDIA take to wake a waiter? Varies: fence type, export flag, timeout, waiting thread, GPU work length.
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#define C(x) do{VkResult r_=(x);if(r_<0){fprintf(stderr,"%s -> %d\n",#x,r_);exit(1);}}while(0)
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static VkDevice d;static VkFence F;static VkSemaphore TS;static uint64_t val;static int useTL;static uint64_t tmo;static sem_t go,done;static double woke;
static void waitit(){VkResult r;do{if(useTL){VkSemaphoreWaitInfo w={VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,.semaphoreCount=1,.pSemaphores=&TS,.pValues=&val};r=vkWaitSemaphores(d,&w,tmo);}else r=vkWaitForFences(d,1,&F,1,tmo);C(r);}while(r==VK_TIMEOUT);woke=now();}
static void*th(void*a){for(;;){sem_wait(&go);waitit();sem_post(&done);}}
int main(){VkApplicationInfo ai={VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_3};VkInstanceCreateInfo ii={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};VkInstance in;C(vkCreateInstance(&ii,0,&in));uint32_t n=1;VkPhysicalDevice pd;vkEnumeratePhysicalDevices(in,&n,&pd);float pr=1;
 VkDeviceQueueCreateInfo qi={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueCount=1,.pQueuePriorities=&pr};VkPhysicalDeviceVulkan12Features f={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,.timelineSemaphore=1};const char*ex[]={"VK_KHR_external_fence_fd","VK_KHR_external_semaphore_fd"};
 VkDeviceCreateInfo di={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&f,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.enabledExtensionCount=2,.ppEnabledExtensionNames=ex};C(vkCreateDevice(pd,&di,0,&d));VkQueue q;vkGetDeviceQueue(d,0,0,&q);
 VkCommandPoolCreateInfo ci={VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};VkCommandPool P;C(vkCreateCommandPool(d,&ci,0,&P));VkCommandBufferAllocateInfo ca={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=P,.commandBufferCount=1};VkCommandBuffer cb;C(vkAllocateCommandBuffers(d,&ca,&cb));
 VkBufferCreateInfo bi={VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=256<<20,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT};VkBuffer B;C(vkCreateBuffer(d,&bi,0,&B));VkMemoryRequirements mr;vkGetBufferMemoryRequirements(d,B,&mr);VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(pd,&mp);uint32_t mt=0;while(!((mr.memoryTypeBits>>mt&1)&&(mp.memoryTypes[mt].propertyFlags&1)))mt++;VkMemoryAllocateInfo ma={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=mr.size,.memoryTypeIndex=mt};VkDeviceMemory M;C(vkAllocateMemory(d,&ma,0,&M));C(vkBindBufferMemory(d,B,M,0));
 VkCommandBufferBeginInfo b={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=4};vkBeginCommandBuffer(cb,&b);int K=getenv("FILLS")?atoi(getenv("FILLS")):0;for(int i=0;i<K;i++)vkCmdFillBuffer(cb,B,0,VK_WHOLE_SIZE,i);vkEndCommandBuffer(cb);
 VkSemaphoreTypeCreateInfo st={VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,.semaphoreType=VK_SEMAPHORE_TYPE_TIMELINE};VkSemaphoreCreateInfo sc={VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,&st};C(vkCreateSemaphore(d,&sc,0,&TS));
 sem_init(&go,0,0);sem_init(&done,0,0);pthread_t T;pthread_create(&T,0,th,0);
 printf("%-10s %-8s %-9s %-14s  avg ms   max ms\n","sync","export","timeout","waits on");
 for(int kind=0;kind<3;kind++)for(int t=0;t<2;t++)for(int thr=0;thr<3;thr++){useTL=kind==2;tmo=t?3000000000ull:~0ull;
  VkExportFenceCreateInfo ef={VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO,.handleTypes=VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT};VkFenceCreateInfo fi={VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,kind==1?&ef:0};if(!useTL)C(vkCreateFence(d,&fi,0,&F));
  double sum=0,mx=0;int N=60;for(int k=0;k<N;k++){val++;VkTimelineSemaphoreSubmitInfo ts={VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO,.signalSemaphoreValueCount=1,.pSignalSemaphoreValues=&val};VkSubmitInfo su={VK_STRUCTURE_TYPE_SUBMIT_INFO,useTL?&ts:0,.commandBufferCount=1,.pCommandBuffers=&cb,.signalSemaphoreCount=useTL,.pSignalSemaphores=&TS};
   double s=now();C(vkQueueSubmit(q,1,&su,useTL?0:F));if(thr==0)waitit();else{if(thr==2){/* submitter also busy polls status, like a client */}sem_post(&go);sem_wait(&done);}double e=woke-s;sum+=e;if(e>mx)mx=e;if(!useTL)C(vkResetFences(d,1,&F));if(thr==2){struct timespec z={0,3000000};nanosleep(&z,0);}}
  printf("%-10s %-8s %-9s %-14s %7.3f  %7.3f\n",useTL?"timeline":"fence",kind==1?"sync_fd":"no",t?"3s":"infinite",thr==0?"same thread":thr==1?"other thread":"other, 3ms gap",sum/N,mx);if(!useTL)vkDestroyFence(d,F,0);}
}
