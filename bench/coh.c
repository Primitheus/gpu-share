// two threads on one device: write through mapped memory, copy or fill on the GPU, verify. argv[2] picks the memory type (0 cached, 1 uncached, 2 VRAM).
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#define C(x) do{VkResult r_=(x);if(r_){fprintf(stderr,"%s -> %d\n",#x,r_);exit(1);}}while(0)
static VkDevice d;static VkPhysicalDevice pd;static double end;static unsigned long iters[4],bad;
static int unc;static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
static void*run(void*a){int id=(int)(long)a;VkQueue q;vkGetDeviceQueue(d,0,id,&q);VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(pd,&mp);
 VkCommandPoolCreateInfo ci={VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
 for(uint32_t k=1;now()<end;k++){VkCommandPool P;C(vkCreateCommandPool(d,&ci,0,&P));VkCommandBufferAllocateInfo ca={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=P,.commandBufferCount=1};VkCommandBuffer cb;C(vkAllocateCommandBuffers(d,&ca,&cb));
  enum{N=24};VkBuffer B[N];VkDeviceMemory M;VkMemoryRequirements mr;VkBufferCreateInfo bi={VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=4096,.usage=3};
  for(int i=0;i<N;i++)C(vkCreateBuffer(d,&bi,0,&B[i]));vkGetBufferMemoryRequirements(d,B[0],&mr);uint32_t t=0;while(!((mr.memoryTypeBits>>t&1)&&(unc==2?(mp.memoryTypes[t].propertyFlags&15)==7:unc?(mp.memoryTypes[t].propertyFlags&15)==6:(mp.memoryTypes[t].propertyFlags&14)==14)))if(++t>=mp.memoryTypeCount){printf("no such memory type\n");exit(3);}
  VkMemoryAllocateInfo ma={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=mr.size*N,.memoryTypeIndex=t};C(vkAllocateMemory(d,&ma,0,&M));for(int i=0;i<N;i++)C(vkBindBufferMemory(d,B[i],M,i*mr.size));
  char*p;C(vkMapMemory(d,M,0,VK_WHOLE_SIZE,0,(void**)&p));for(int i=0;i<N;i++)for(int w=0;w<1024;w++)((volatile uint32_t*)(p+i*mr.size))[w]=0xdead0000+w;for(int i=0;i<N;i++)(void)((volatile uint32_t*)(p+i*mr.size))[7];VkCommandBufferBeginInfo b={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};C(vkBeginCommandBuffer(cb,&b));for(int i=0;i<N;i++)vkCmdFillBuffer(cb,B[i],0,4096,k*100+i+id*7777777);C(vkEndCommandBuffer(cb));
  VkFence F;VkFenceCreateInfo fi={VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};C(vkCreateFence(d,&fi,0,&F));VkSubmitInfo su={VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cb};C(vkQueueSubmit(q,1,&su,F));C(vkWaitForFences(d,1,&F,1,~0ull));
  for(int i=0;i<N;i++)for(int w=0;w<1024;w++)if(((volatile uint32_t*)(p+i*mr.size))[w]!=k*100+i+id*7777777)__atomic_fetch_add(&bad,1,0);
  vkDestroyFence(d,F,0);for(int i=0;i<N;i++)vkDestroyBuffer(d,B[i],0);vkFreeMemory(d,M,0);vkDestroyCommandPool(d,P,0);iters[id]++;}return 0;}
int main(int c,char**v){unc=c>2?atoi(v[2]):0;end=now()+atof(v[1]);VkApplicationInfo ai={VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_3};VkInstanceCreateInfo ii={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};VkInstance in;C(vkCreateInstance(&ii,0,&in));uint32_t n=1;vkEnumeratePhysicalDevices(in,&n,&pd);float pr[2]={1,1};VkDeviceQueueCreateInfo qi={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueCount=2,.pQueuePriorities=pr};VkDeviceCreateInfo di={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi};C(vkCreateDevice(pd,&di,0,&d));
 pthread_t T[2];for(long i=0;i<2;i++)pthread_create(&T[i],0,run,(void*)i);for(int i=0;i<2;i++)pthread_join(T[i],0);printf("iters %lu %lu, wrong values %lu\n",iters[0],iters[1],bad);return bad!=0;}
