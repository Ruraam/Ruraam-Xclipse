#define VK_USE_PLATFORM_ANDROID_KHR
#include <android/hardware_buffer.h>
#include <vulkan/vulkan.h>
#include <inttypes.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#define P(...) do{printf(__VA_ARGS__);puts("");fflush(stdout);}while(0)
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000ull+t.tv_nsec;}
static int waitfd(int fd,uint64_t *dt,int *ev){struct pollfd p={fd,POLLIN,0};uint64_t a=ns();int r;do{r=poll(&p,1,5000);}while(r<0&&errno==EINTR);*dt=ns()-a;*ev=p.revents;return r;}
static void fill(uint8_t*p,size_t n){for(size_t i=0;i<n;i++)p[i]=(uint8_t)(0x31+i*37u+(i>>7));}
static int check(const uint8_t*p,size_t n){for(size_t i=0;i<n;i++)if(p[i]!=(uint8_t)(0x31+i*37u+(i>>7)))return (int)i;return -1;}
#define VK(label,call) do{VkResult z=(call);P("VK %s=%d",label,z);if(z!=VK_SUCCESS){rc=20;goto out;}}while(0)
int main(void){
 int rc=0,fd=-1,ev=0;uint64_t t,alloc=0,props_t=0,import_t=0,bind_t=0,wait_t=0;
 const uint32_t W=1920,H=1080;const VkDeviceSize bytes=(VkDeviceSize)W*H*4;
 AHardwareBuffer *ahb=NULL;VkInstance in=VK_NULL_HANDLE;VkPhysicalDevice ph=VK_NULL_HANDLE;VkDevice d=VK_NULL_HANDLE;
 VkImage im=VK_NULL_HANDLE;VkDeviceMemory mem=VK_NULL_HANDLE;VkBuffer buf=VK_NULL_HANDLE;VkDeviceMemory bm=VK_NULL_HANDLE;
 VkCommandPool cp=VK_NULL_HANDLE;VkCommandBuffer cb=VK_NULL_HANDLE;VkQueue q=VK_NULL_HANDLE;VkSemaphore sem=VK_NULL_HANDLE;void *mapped=NULL;
 P("AHB_PROBE version=1 abi=arm64-v8a api=29 size=%ux%u",W,H);
 AHardwareBuffer_Desc ad={.width=W,.height=H,.layers=1,.format=AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,.usage=AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE|AHARDWAREBUFFER_USAGE_GPU_COLOR_OUTPUT|AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN|AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN};
 P("AHB_IS_SUPPORTED=%d android_format=R8G8B8A8_UNORM",AHardwareBuffer_isSupported(&ad));
 if(!AHardwareBuffer_isSupported(&ad))return 10;
 t=ns();int ar=AHardwareBuffer_allocate(&ad,&ahb);alloc=ns()-t;P("AHB_ALLOC=%d elapsed_ns=%"PRIu64,ar,alloc);if(ar)return 11;
 AHardwareBuffer_Desc actual={0};AHardwareBuffer_describe(ahb,&actual);P("AHB_DESC %ux%u layers=%u format=%u stride=%u usage=0x%"PRIx64,actual.width,actual.height,actual.layers,actual.format,actual.stride,actual.usage);
 VkApplicationInfo ai={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="Ruraam disposable AHB probe",.apiVersion=VK_API_VERSION_1_1};
 VkInstanceCreateInfo ii={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};VK("vkCreateInstance",vkCreateInstance(&ii,NULL,&in));
 uint32_t n=0;VK("vkEnumeratePhysicalDevices/count",vkEnumeratePhysicalDevices(in,&n,NULL));if(!n){rc=12;goto out;}
 VkPhysicalDevice *ps=calloc(n,sizeof(*ps));if(!ps){rc=13;goto out;}VK("vkEnumeratePhysicalDevices/list",vkEnumeratePhysicalDevices(in,&n,ps));ph=ps[0];free(ps);
 VkPhysicalDeviceProperties dp;vkGetPhysicalDeviceProperties(ph,&dp);P("DEVICE name=%s vendor=%04x device=%04x api=%u.%u.%u",dp.deviceName,dp.vendorID,dp.deviceID,VK_VERSION_MAJOR(dp.apiVersion),VK_VERSION_MINOR(dp.apiVersion),VK_VERSION_PATCH(dp.apiVersion));
 uint32_t ec=0;VK("vkEnumerateDeviceExtensionProperties/count",vkEnumerateDeviceExtensionProperties(ph,NULL,&ec,NULL));VkExtensionProperties *ep=calloc(ec,sizeof(*ep));if(!ep){rc=13;goto out;}VK("vkEnumerateDeviceExtensionProperties/list",vkEnumerateDeviceExtensionProperties(ph,NULL,&ec,ep));
 int ahb_ext=0,sync_ext=0;for(uint32_t i=0;i<ec;i++){if(!strcmp(ep[i].extensionName,VK_ANDROID_EXTERNAL_MEMORY_ANDROID_HARDWARE_BUFFER_EXTENSION_NAME))ahb_ext=1;if(!strcmp(ep[i].extensionName,VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME))sync_ext=1;}free(ep);
 P("EXT AHB=%d EXTERNAL_SEMAPHORE_FD=%d",ahb_ext,sync_ext);if(!ahb_ext){rc=14;goto out;}
 uint32_t qn=0;vkGetPhysicalDeviceQueueFamilyProperties(ph,&qn,NULL);VkQueueFamilyProperties *qp=calloc(qn,sizeof(*qp));vkGetPhysicalDeviceQueueFamilyProperties(ph,&qn,qp);uint32_t family=UINT32_MAX;for(uint32_t i=0;i<qn;i++)if(qp[i].queueCount&&(qp[i].queueFlags&VK_QUEUE_TRANSFER_BIT)){family=i;break;}free(qp);if(family==UINT32_MAX){rc=15;goto out;}
 float priority=1;VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
 const char *exts[]={VK_ANDROID_EXTERNAL_MEMORY_ANDROID_HARDWARE_BUFFER_EXTENSION_NAME};VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.enabledExtensionCount=1,.ppEnabledExtensionNames=exts};VK("vkCreateDevice",vkCreateDevice(ph,&di,NULL,&d));vkGetDeviceQueue(d,family,0,&q);
 PFN_vkGetAndroidHardwareBufferPropertiesANDROID getp=(PFN_vkGetAndroidHardwareBufferPropertiesANDROID)vkGetDeviceProcAddr(d,"vkGetAndroidHardwareBufferPropertiesANDROID");
 PFN_vkGetSemaphoreFdKHR getfd=(PFN_vkGetSemaphoreFdKHR)vkGetDeviceProcAddr(d,"vkGetSemaphoreFdKHR");
 if(!getp){P("STOP missing_AHB_properties_function");rc=16;goto out;}
 VkAndroidHardwareBufferFormatPropertiesANDROID fmt={.sType=VK_STRUCTURE_TYPE_ANDROID_HARDWARE_BUFFER_FORMAT_PROPERTIES_ANDROID};
 VkAndroidHardwareBufferPropertiesANDROID hp={.sType=VK_STRUCTURE_TYPE_ANDROID_HARDWARE_BUFFER_PROPERTIES_ANDROID,.pNext=&fmt};
 t=ns();VK("vkGetAndroidHardwareBufferPropertiesANDROID",getp(d,ahb,&hp));props_t=ns()-t;
 P("AHB_VK_PROPERTIES elapsed_ns=%"PRIu64" allocationSize=%"PRIu64" memoryTypeBits=0x%x format=%d externalFormat=%"PRIu64" features=0x%"PRIx64,props_t,hp.allocationSize,hp.memoryTypeBits,fmt.format,fmt.externalFormat,fmt.formatFeatures);
 int format_match=fmt.format==VK_FORMAT_B8G8R8A8_UNORM;P("FORMAT_CHECK requested=VK_FORMAT_B8G8R8A8_UNORM returned=%d compatible=%d",fmt.format,format_match);
 if(fmt.format==VK_FORMAT_UNDEFINED||fmt.externalFormat){P("STOP external_format_not_supported_by_probe");rc=17;goto out;}
 VkPhysicalDeviceExternalImageFormatInfo exq={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO,.handleType=VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID};
 VkPhysicalDeviceImageFormatInfo2 iq={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2,.pNext=&exq,.format=fmt.format,.type=VK_IMAGE_TYPE_2D,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT};
 VkExternalImageFormatProperties exo={.sType=VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES};VkImageFormatProperties2 iqo={.sType=VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2,.pNext=&exo};VkResult qr=vkGetPhysicalDeviceImageFormatProperties2(ph,&iq,&iqo);P("VK vkGetPhysicalDeviceImageFormatProperties2=%d external_features=0x%x",qr,exo.externalMemoryProperties.externalMemoryFeatures);if(qr){rc=18;goto out;}
 VkExternalMemoryImageCreateInfo em={.sType=VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,.handleTypes=VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID};
 VkImageCreateInfo ici={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.pNext=&em,.imageType=VK_IMAGE_TYPE_2D,.format=fmt.format,.extent={W,H,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
 VK("vkCreateImage",vkCreateImage(d,&ici,NULL,&im));VkMemoryRequirements mr;vkGetImageMemoryRequirements(d,im,&mr);uint32_t mt=UINT32_MAX;for(uint32_t i=0;i<32;i++)if((hp.memoryTypeBits&(1u<<i))&&(mr.memoryTypeBits&(1u<<i))){mt=i;break;}if(mt==UINT32_MAX){P("STOP no_common_memory_type image=0x%x ahb=0x%x",mr.memoryTypeBits,hp.memoryTypeBits);rc=19;goto out;}
 VkMemoryDedicatedAllocateInfo dai={.sType=VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,.image=im};VkImportAndroidHardwareBufferInfoANDROID imp={.sType=VK_STRUCTURE_TYPE_IMPORT_ANDROID_HARDWARE_BUFFER_INFO_ANDROID,.pNext=&dai,.buffer=ahb};
 VkMemoryAllocateInfo mai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.pNext=&imp,.allocationSize=hp.allocationSize,.memoryTypeIndex=mt};t=ns();VK("vkAllocateMemory_import_AHB",vkAllocateMemory(d,&mai,NULL,&mem));import_t=ns()-t;t=ns();VK("vkBindImageMemory",vkBindImageMemory(d,im,mem,0));bind_t=ns()-t;P("IMPORT_BIND format=%d memory_type=%u import_ns=%"PRIu64" bind_ns=%"PRIu64,fmt.format,mt,import_t,bind_t);
 VkCommandPoolCreateInfo pci={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};VK("vkCreateCommandPool",vkCreateCommandPool(d,&pci,NULL,&cp));VkCommandBufferAllocateInfo cai={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};VK("vkAllocateCommandBuffers",vkAllocateCommandBuffers(d,&cai,&cb));
 VkBufferCreateInfo bci={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=bytes,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};VK("vkCreateBuffer",vkCreateBuffer(d,&bci,NULL,&buf));VkMemoryRequirements br;vkGetBufferMemoryRequirements(d,buf,&br);VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(ph,&mp);uint32_t bmt=UINT32_MAX;for(uint32_t i=0;i<mp.memoryTypeCount;i++)if((br.memoryTypeBits&(1u<<i))&&(mp.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)){bmt=i;if(mp.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)break;}if(bmt==UINT32_MAX){rc=21;goto out;}
 VkMemoryAllocateInfo bma={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=br.size,.memoryTypeIndex=bmt};VK("vkAllocateMemory_staging",vkAllocateMemory(d,&bma,NULL,&bm));VK("vkBindBufferMemory",vkBindBufferMemory(d,buf,bm,0));VK("vkMapMemory",vkMapMemory(d,bm,0,bytes,0,&mapped));
 VkExportSemaphoreCreateInfo es={.sType=VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO,.handleTypes=VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT};VkSemaphoreCreateInfo sci={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,.pNext=&es};
 if(sync_ext&&getfd){VK("vkCreateSemaphore",vkCreateSemaphore(d,&sci,NULL,&sem));}else P("SYNC_FD export unavailable");
 void *cpu=NULL;t=ns();int lr=AHardwareBuffer_lock(ahb,AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN,-1,NULL,&cpu);uint64_t lock_ns=ns()-t;P("CPU_LOCK_WRITE=%d elapsed_ns=%"PRIu64,lr,lock_ns);if(lr||!cpu){rc=22;goto out;}fill((uint8_t*)cpu,(size_t)bytes);int af=-1;t=ns();int ur=AHardwareBuffer_unlock(ahb,&af);P("CPU_UNLOCK_WRITE=%d elapsed_ns=%"PRIu64" fence_fd=%d",ur,ns()-t,af);if(ur){rc=23;goto out;}
 if(af>=0){uint64_t elapsed;int events;int p=waitfd(af,&elapsed,&events);P("AHB_UNLOCK_FENCE poll=%d events=0x%x wait_ns=%"PRIu64,p,events,elapsed);close(af);if(p<=0){rc=24;goto out;}}
 VkImageMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT,.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=im,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
 VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};VK("vkBeginCommandBuffer",vkBeginCommandBuffer(cb,&begin));vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&barrier);VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={W,H,1}};vkCmdCopyImageToBuffer(cb,im,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buf,1,&copy);VK("vkEndCommandBuffer",vkEndCommandBuffer(cb));VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cb};VK("vkQueueSubmit_cpu_to_gpu",vkQueueSubmit(q,1,&si,VK_NULL_HANDLE));VK("vkQueueWaitIdle_cpu_to_gpu",vkQueueWaitIdle(q));
 VkMemoryPropertyFlags bf=mp.memoryTypes[bmt].propertyFlags;if(!(bf&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)){VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=bm,.offset=0,.size=VK_WHOLE_SIZE};VK("vkInvalidateMappedMemoryRanges",vkInvalidateMappedMemoryRanges(d,1,&range));}
 int bad=check((uint8_t*)mapped,(size_t)bytes);P("GPU_READBACK_CPU_PATTERN verified=%d first_bad=%d",bad<0,bad);if(bad>=0){rc=25;goto out;}
 VK("vkResetCommandBuffer",vkResetCommandBuffer(cb,0));VkImageMemoryBarrier b2={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=im,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
 VK("vkBeginCommandBuffer_gpu_write",vkBeginCommandBuffer(cb,&begin));vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&b2);VkClearColorValue color={{106.0f/255.0f,43.0f/255.0f,124.0f/255.0f,1.0f}};VkImageSubresourceRange sub={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};vkCmdClearColorImage(cb,im,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,&color,1,&sub);VK("vkEndCommandBuffer_gpu_write",vkEndCommandBuffer(cb));
 VkSubmitInfo si2={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cb,.signalSemaphoreCount=sem?1u:0u,.pSignalSemaphores=sem?&sem:NULL};VK("vkQueueSubmit_gpu_write",vkQueueSubmit(q,1,&si2,VK_NULL_HANDLE));
 if(sem){VkSemaphoreGetFdInfoKHR gi={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR,.semaphore=sem,.handleType=VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT};VK("vkGetSemaphoreFdKHR",getfd(d,&gi,&fd));uint64_t elapsed;int events;int p=waitfd(fd,&elapsed,&events);wait_t=elapsed;P("SYNC_FD_RELEASE poll=%d events=0x%x wait_ns=%"PRIu64,p,events,elapsed);close(fd);fd=-1;if(p<=0){rc=26;goto out;}}else VK("vkQueueWaitIdle_gpu_write",vkQueueWaitIdle(q));
 void *readback=NULL;t=ns();lr=AHardwareBuffer_lock(ahb,AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN,-1,NULL,&readback);P("CPU_LOCK_READ=%d elapsed_ns=%"PRIu64,lr,ns()-t);if(lr||!readback){rc=27;goto out;}uint8_t *px=readback;int ok=px[0]==106&&px[1]==43&&px[2]==124&&px[3]==255;P("GPU_WRITE_CPU_READ verified=%d pixel0=%02x,%02x,%02x,%02x",ok,px[0],px[1],px[2],px[3]);AHardwareBuffer_unlock(ahb,NULL);if(!ok){rc=28;goto out;}
 P("CACHE cpu_lock_unlock_gpu_copy_gpu_clear_cpu_lock=PASS AHB_explicit_flush_invalidate=not_exposed_by_NDK_lock staging_host_coherent=%d",!!(bf&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT));
 P("TIMING alloc_ns=%"PRIu64" properties_ns=%"PRIu64" import_ns=%"PRIu64" bind_ns=%"PRIu64" sync_wait_ns=%"PRIu64,alloc,props_t,import_t,bind_t,wait_t);
 P("AHB_PROBE_RESULT=PASS B8G8R8A8_match=%d",format_match);
out:
 if(fd>=0)close(fd);if(mapped&&d&&bm)vkUnmapMemory(d,bm);if(d){if(sem)vkDestroySemaphore(d,sem,NULL);if(cb&&cp)vkFreeCommandBuffers(d,cp,1,&cb);if(cp)vkDestroyCommandPool(d,cp,NULL);if(buf)vkDestroyBuffer(d,buf,NULL);if(bm)vkFreeMemory(d,bm,NULL);if(im)vkDestroyImage(d,im,NULL);if(mem)vkFreeMemory(d,mem,NULL);vkDestroyDevice(d,NULL);}if(in)vkDestroyInstance(in,NULL);if(ahb)AHardwareBuffer_release(ahb);P("EXIT status=%d",rc);return rc;
}