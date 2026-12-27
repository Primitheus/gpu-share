#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define C(x) do{VkResult r_=(x);if(r_){fprintf(stderr,"%s -> %d\n",#x,r_);exit(1);}}while(0)
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
static VkDevice d;static VkPhysicalDevice pd;
static VkShaderModule sm(const char*f){FILE*h=fopen(f,"rb");static uint32_t b[65536];size_t n=fread(b,1,sizeof b,h);fclose(h);VkShaderModuleCreateInfo i={VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=n,.pCode=b};VkShaderModule m;C(vkCreateShaderModule(d,&i,0,&m));return m;}
static VkDeviceMemory al(VkMemoryRequirements r,VkFlags want){VkPhysicalDeviceMemoryProperties p;vkGetPhysicalDeviceMemoryProperties(pd,&p);for(uint32_t i=0;i<p.memoryTypeCount;i++)if((r.memoryTypeBits>>i&1)&&(p.memoryTypes[i].propertyFlags&want)==want){VkMemoryAllocateInfo a={VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=r.size,.memoryTypeIndex=i};VkDeviceMemory m;C(vkAllocateMemory(d,&a,0,&m));return m;}exit(2);}
static VkPipeline pipe(VkPipelineLayout l,VkShaderModule v,VkShaderModule f,int N){
 VkSpecializationMapEntry me={0,0,4};VkSpecializationInfo si={1,&me,4,&N};
 VkPipelineShaderStageCreateInfo s[2]={{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=v,.pName="main"},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=f,.pName="main",.pSpecializationInfo=&si}};
 VkPipelineVertexInputStateCreateInfo vi={VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
 VkPipelineInputAssemblyStateCreateInfo ia={VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP};
 VkViewport vp={0,0,2560,1440,0,1};VkRect2D sc={{0,0},{2560,1440}};
 VkPipelineViewportStateCreateInfo vs={VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,.viewportCount=1,.pViewports=&vp,.scissorCount=1,.pScissors=&sc};
 VkPipelineRasterizationStateCreateInfo rs={VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,.lineWidth=1};
 VkPipelineMultisampleStateCreateInfo ms={VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,.rasterizationSamples=1};
 VkPipelineColorBlendAttachmentState ba={.colorWriteMask=15};VkPipelineColorBlendStateCreateInfo cb={VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,.attachmentCount=1,.pAttachments=&ba};
 VkFormat fm=VK_FORMAT_R8G8B8A8_UNORM;VkPipelineRenderingCreateInfo ri={VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,.colorAttachmentCount=1,.pColorAttachmentFormats=&fm};
 VkGraphicsPipelineCreateInfo g={VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,&ri,.stageCount=2,.pStages=s,.pVertexInputState=&vi,.pInputAssemblyState=&ia,.pViewportState=&vs,.pRasterizationState=&rs,.pMultisampleState=&ms,.pColorBlendState=&cb,.layout=l};
 VkPipeline p;C(vkCreateGraphicsPipelines(d,0,1,&g,0,&p));return p;}
int main(int ac,char**av){int only=ac>1?atoi(av[1]):-1;double secs=ac>2?atof(av[2]):1.5;int nt=6;
 VkApplicationInfo ai={VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_3};VkInstanceCreateInfo ii={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};VkInstance in;C(vkCreateInstance(&ii,0,&in));
 uint32_t n=1;vkEnumeratePhysicalDevices(in,&n,&pd);VkPhysicalDeviceProperties pp;vkGetPhysicalDeviceProperties(pd,&pp);printf("device: %s\n",pp.deviceName);
 float pr=1;VkDeviceQueueCreateInfo qi={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=0,.queueCount=1,.pQueuePriorities=&pr};
 VkPhysicalDeviceVulkan13Features f13={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,.dynamicRendering=1,.synchronization2=1};
 VkDeviceCreateInfo di={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&f13,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi};C(vkCreateDevice(pd,&di,0,&d));VkQueue q;vkGetDeviceQueue(d,0,0,&q);
 VkImageCreateInfo im={VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,.format=VK_FORMAT_R8G8B8A8_UNORM,.extent={2560,1440,1},.mipLevels=1,.arrayLayers=1,.samples=1,.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT};VkImage I;C(vkCreateImage(d,&im,0,&I));
 VkMemoryRequirements mr;vkGetImageMemoryRequirements(d,I,&mr);C(vkBindImageMemory(d,I,al(mr,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),0));
 VkImageViewCreateInfo iv={VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=I,.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=im.format,.subresourceRange={1,0,1,0,1}};VkImageView V;C(vkCreateImageView(d,&iv,0,&V));
 VkPushConstantRange pc={VK_SHADER_STAGE_VERTEX_BIT,0,16};VkPipelineLayoutCreateInfo li={VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.pushConstantRangeCount=1,.pPushConstantRanges=&pc};VkPipelineLayout L;C(vkCreatePipelineLayout(d,&li,0,&L));
 VkShaderModule vs=sm("v.spv"),fs=sm("f.spv");VkPipeline light=pipe(L,vs,fs,1),heavy=pipe(L,vs,fs,400);
 VkCommandPoolCreateInfo ci={VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.flags=2};VkCommandPool P;C(vkCreateCommandPool(d,&ci,0,&P));
 #define R 2
 VkCommandBuffer cb[R];VkCommandBufferAllocateInfo ca={VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=P,.commandBufferCount=R};C(vkAllocateCommandBuffers(d,&ca,cb));
 VkFence fe[R];VkFenceCreateInfo fi={VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,.flags=1};for(int i=0;i<R;i++)C(vkCreateFence(d,&fi,0,&fe[i]));
 VkBufferCreateInfo bi={VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=2560*1440*4,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT};VkBuffer B;C(vkCreateBuffer(d,&bi,0,&B));vkGetBufferMemoryRequirements(d,B,&mr);VkDeviceMemory bm=al(mr,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_CACHED_BIT);C(vkBindBufferMemory(d,B,bm,0));void*mp;C(vkMapMemory(d,bm,0,VK_WHOLE_SIZE,0,&mp));void*dst=malloc(bi.size);memset(dst,1,bi.size);
 struct{const char*n;int draws,heavy,copy,sync;}T[]={{"empty submit + wait (round trip)",0,0,0,1},{"1,000 draws/frame",1000,0,0,0},{"10,000 draws/frame",10000,0,0,0},{"50,000 draws/frame",50000,0,0,0},{"GPU-heavy, 10 fullscreen draws",10,1,0,0},{"GPU-heavy + 1440p CPU readback",10,1,1,1}};
 for(int t=0;t<nt;t++){if(only>=0&&t!=only)continue;double s=now();int k=0;for(;now()-s<secs;k++){int i=k%R;C(vkWaitForFences(d,1,&fe[i],1,~0ull));C(vkResetFences(d,1,&fe[i]));
  VkCommandBufferBeginInfo b={VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=1};C(vkBeginCommandBuffer(cb[i],&b));
  if(T[t].draws){VkImageMemoryBarrier mb={VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,.newLayout=VK_IMAGE_LAYOUT_GENERAL,.srcQueueFamilyIndex=-1,.dstQueueFamilyIndex=-1,.image=I,.subresourceRange={1,0,1,0,1}};vkCmdPipelineBarrier(cb[i],0x10400,0x1400,0,0,0,0,0,1,&mb);
   VkRenderingAttachmentInfo ra={VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,.imageView=V,.imageLayout=VK_IMAGE_LAYOUT_GENERAL,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR};VkRenderingInfo r={VK_STRUCTURE_TYPE_RENDERING_INFO,.renderArea={{0,0},{2560,1440}},.layerCount=1,.colorAttachmentCount=1,.pColorAttachments=&ra};vkCmdBeginRendering(cb[i],&r);vkCmdBindPipeline(cb[i],0,T[t].heavy?heavy:light);
   for(int j=0;j<T[t].draws;j++){float p[4]={-1,-1,2,0};if(!T[t].heavy){p[0]=(j%200)/100.f-1;p[1]=(j/200%200)/100.f-1;p[2]=.004f;}vkCmdPushConstants(cb[i],L,1,0,16,p);vkCmdDraw(cb[i],4,1,0,0);}vkCmdEndRendering(cb[i]);}
  if(T[t].copy){VkMemoryBarrier m={VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=0x100,.dstAccessMask=0x800};vkCmdPipelineBarrier(cb[i],0x400,0x1000,0,1,&m,0,0,0,0);VkBufferImageCopy c={.imageSubresource={1,0,0,1},.imageExtent={2560,1440,1}};vkCmdCopyImageToBuffer(cb[i],I,VK_IMAGE_LAYOUT_GENERAL,B,1,&c);}
  C(vkEndCommandBuffer(cb[i]));VkSubmitInfo su={VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cb[i]};C(vkQueueSubmit(q,1,&su,fe[i]));
  if(T[t].sync){C(vkWaitForFences(d,1,&fe[i],1,~0ull));if(T[t].copy)memcpy(dst,mp,bi.size);}}
  C(vkDeviceWaitIdle(d));double e=now()-s;printf("%-34s %9.1f /s  %8.3f ms\n",T[t].n,k/e,e/k*1e3);fflush(stdout);}
}
