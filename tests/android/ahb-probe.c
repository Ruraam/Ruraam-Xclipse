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
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <stddef.h>
#define P(...) do{printf(__VA_ARGS__);puts("");fflush(stdout);}while(0)
static uint64_t ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000ull+t.tv_nsec;}
static int waitfd(int fd,uint64_t *dt,int *ev){struct pollfd p={fd,POLLIN,0};uint64_t a=ns();int r;do{r=poll(&p,1,5000);}while(r<0&&errno==EINTR);*dt=ns()-a;*ev=p.revents;return r;}
static void fill_rows(uint8_t*p,uint32_t stride,uint32_t width,uint32_t height){for(uint32_t y=0;y<height;y++)for(uint32_t x=0;x<width*4;x++){size_t i=(size_t)y*width*4+x;p[(size_t)y*stride*4+x]=(uint8_t)(0x31+i*37u+(i>>7));}}
static int check(const uint8_t*p,size_t n){for(size_t i=0;i<n;i++)if(p[i]!=(uint8_t)(0x31+i*37u+(i>>7)))return (int)i;return -1;}
#define VK(label,call) do{VkResult z=(call);P("VK %s=%d",label,z);if(z!=VK_SUCCESS){rc=20;goto out;}}while(0)

struct m0_packet { uint32_t magic, version; uint64_t dev, ino, size, offset, length; };
struct m0_ack { uint32_t magic, status; int32_t error; char operation[64]; };
#define M0_ACK_MAGIC 0x30414d44u

static int send_to_m0(int fd, const char *path, char *ack_operation, size_t ack_capacity) {
 struct stat st; if(fstat(fd,&st)<0)return -1;
 if(st.st_size<=0){errno=EINVAL;return -1;}
 if(path[0]!='@'||path[1]=='\0'){errno=EINVAL;return -1;}
 size_t name_len=strlen(path+1);
 if(name_len>sizeof(((struct sockaddr_un*)0)->sun_path)-1){errno=ENAMETOOLONG;return -1;}
 int sock=socket(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0);if(sock<0)return -1;
 struct sockaddr_un a;memset(&a,0,sizeof(a));a.sun_family=AF_UNIX;a.sun_path[0]='\0';memcpy(a.sun_path+1,path+1,name_len);
 socklen_t addr_len=(socklen_t)(offsetof(struct sockaddr_un,sun_path)+1+name_len);
 if(connect(sock,(struct sockaddr*)&a,addr_len)<0){int e=errno;close(sock);errno=e;return -1;}
 struct m0_packet p={.magic=0x304d4244u,.version=1,.dev=(uint64_t)st.st_dev,.ino=(uint64_t)st.st_ino,.size=(uint64_t)st.st_size,.offset=0,.length=(uint64_t)st.st_size};
 struct iovec iov={.iov_base=&p,.iov_len=sizeof(p)};
 char control[CMSG_SPACE(sizeof(int))];memset(control,0,sizeof(control));
 struct msghdr m={0};m.msg_iov=&iov;m.msg_iovlen=1;m.msg_control=control;m.msg_controllen=sizeof(control);
 struct cmsghdr *c=CMSG_FIRSTHDR(&m);c->cmsg_level=SOL_SOCKET;c->cmsg_type=SCM_RIGHTS;c->cmsg_len=CMSG_LEN(sizeof(int));memcpy(CMSG_DATA(c),&fd,sizeof(fd));
 ssize_t n=sendmsg(sock,&m,MSG_NOSIGNAL);
 if(n!=(ssize_t)sizeof(p)){int e=n<0?errno:EIO;close(sock);errno=e;return -1;}
 struct m0_ack ack;ssize_t an=recv(sock,&ack,sizeof(ack),MSG_WAITALL);int e=errno;close(sock);
 if(an!=(ssize_t)sizeof(ack)){errno=an<0?e:EPROTO;snprintf(ack_operation,ack_capacity,"ack_receive");return -1;}
 if(ack.magic!=M0_ACK_MAGIC){errno=EPROTO;snprintf(ack_operation,ack_capacity,"ack_validation");return -1;}
 if(ack.status!=1){errno=ack.error?ack.error:EIO;snprintf(ack_operation,ack_capacity,"%s",ack.operation);return -1;}
 snprintf(ack_operation,ack_capacity,"complete");return 0;
}
static int scm_rights_same_object(int source_fd, struct stat *source_st, struct stat *received_st) {
 int sv[2]={-1,-1}, received=-1, ok=0;
 char byte='A', got=0;
 struct iovec siov={.iov_base=&byte,.iov_len=1}, riov={.iov_base=&got,.iov_len=1};
 char scmsg[CMSG_SPACE(sizeof(int))], rcmsg[CMSG_SPACE(sizeof(int))];
 struct msghdr sm={0}, rm={0};
 if(fstat(source_fd,source_st)<0)return 0;
 if(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,sv)<0)return 0;
 sm.msg_iov=&siov;sm.msg_iovlen=1;sm.msg_control=scmsg;sm.msg_controllen=sizeof(scmsg);
 struct cmsghdr *sc=CMSG_FIRSTHDR(&sm);sc->cmsg_level=SOL_SOCKET;sc->cmsg_type=SCM_RIGHTS;sc->cmsg_len=CMSG_LEN(sizeof(int));memcpy(CMSG_DATA(sc),&source_fd,sizeof(source_fd));
 if(sendmsg(sv[0],&sm,0)!=1)goto done;
 rm.msg_iov=&riov;rm.msg_iovlen=1;rm.msg_control=rcmsg;rm.msg_controllen=sizeof(rcmsg);
 if(recvmsg(sv[1],&rm,0)!=1 || (rm.msg_flags&(MSG_CTRUNC|MSG_TRUNC)))goto done;
 struct cmsghdr *rc=CMSG_FIRSTHDR(&rm);
 if(!rc || rc->cmsg_level!=SOL_SOCKET || rc->cmsg_type!=SCM_RIGHTS || rc->cmsg_len!=CMSG_LEN(sizeof(int)))goto done;
 memcpy(&received,CMSG_DATA(rc),sizeof(received));
 if(received<0 || fstat(received,received_st)<0)goto done;
 ok=(source_st->st_dev==received_st->st_dev &&
     source_st->st_ino==received_st->st_ino &&
     source_st->st_size==received_st->st_size && got==byte);
done:
 if(received>=0)close(received);
 if(sv[0]>=0)close(sv[0]);if(sv[1]>=0)close(sv[1]);
 return ok;
}

int main(void){
 int rc=0,fd=-1,m0_fd=-1;uint64_t t,alloc=0,props_t=0,import_t=0,bind_t=0,wait_t=0;
 const uint32_t W=1920,H=1080;const VkDeviceSize bytes=(VkDeviceSize)W*H*4;
 AHardwareBuffer *ahb=NULL;VkInstance in=VK_NULL_HANDLE;VkPhysicalDevice ph=VK_NULL_HANDLE;VkDevice d=VK_NULL_HANDLE;
 VkImage im=VK_NULL_HANDLE;VkDeviceMemory mem=VK_NULL_HANDLE;VkBuffer buf=VK_NULL_HANDLE;VkDeviceMemory bm=VK_NULL_HANDLE;
 VkCommandPool cp=VK_NULL_HANDLE;VkCommandBuffer cb=VK_NULL_HANDLE;VkQueue q=VK_NULL_HANDLE;VkSemaphore sem=VK_NULL_HANDLE,acquire=VK_NULL_HANDLE;void *mapped=NULL;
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
 int ahb_ext=0,sync_ext=0,foreign_ext=0,dma_buf_ext=0,memory_fd_ext=0;for(uint32_t i=0;i<ec;i++){if(!strcmp(ep[i].extensionName,VK_ANDROID_EXTERNAL_MEMORY_ANDROID_HARDWARE_BUFFER_EXTENSION_NAME))ahb_ext=1;if(!strcmp(ep[i].extensionName,VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME))sync_ext=1;if(!strcmp(ep[i].extensionName,VK_EXT_QUEUE_FAMILY_FOREIGN_EXTENSION_NAME))foreign_ext=1;if(!strcmp(ep[i].extensionName,VK_EXT_EXTERNAL_MEMORY_DMA_BUF_EXTENSION_NAME))dma_buf_ext=1;if(!strcmp(ep[i].extensionName,VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME))memory_fd_ext=1;}free(ep);
 P("EXT AHB=%d EXTERNAL_SEMAPHORE_FD=%d QUEUE_FAMILY_FOREIGN=%d EXTERNAL_MEMORY_DMA_BUF=%d KHR_EXTERNAL_MEMORY_FD=%d",ahb_ext,sync_ext,foreign_ext,dma_buf_ext,memory_fd_ext);if(!ahb_ext||!foreign_ext){rc=14;goto out;}
 uint32_t qn=0;vkGetPhysicalDeviceQueueFamilyProperties(ph,&qn,NULL);VkQueueFamilyProperties *qp=calloc(qn,sizeof(*qp));vkGetPhysicalDeviceQueueFamilyProperties(ph,&qn,qp);uint32_t family=UINT32_MAX;for(uint32_t i=0;i<qn;i++)if(qp[i].queueCount&&(qp[i].queueFlags&VK_QUEUE_TRANSFER_BIT)){family=i;break;}free(qp);if(family==UINT32_MAX){rc=15;goto out;}
 float priority=1;VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
 const char *exts[5]={VK_ANDROID_EXTERNAL_MEMORY_ANDROID_HARDWARE_BUFFER_EXTENSION_NAME};uint32_t ext_count=1;if(sync_ext)exts[ext_count++]=VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME;exts[ext_count++]=VK_EXT_QUEUE_FAMILY_FOREIGN_EXTENSION_NAME;if(dma_buf_ext)exts[ext_count++]=VK_EXT_EXTERNAL_MEMORY_DMA_BUF_EXTENSION_NAME;if(memory_fd_ext)exts[ext_count++]=VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME;VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.enabledExtensionCount=ext_count,.ppEnabledExtensionNames=exts};VK("vkCreateDevice",vkCreateDevice(ph,&di,NULL,&d));vkGetDeviceQueue(d,family,0,&q);
 PFN_vkGetAndroidHardwareBufferPropertiesANDROID getp=(PFN_vkGetAndroidHardwareBufferPropertiesANDROID)vkGetDeviceProcAddr(d,"vkGetAndroidHardwareBufferPropertiesANDROID");
 PFN_vkGetMemoryFdKHR get_memory_fd=(PFN_vkGetMemoryFdKHR)vkGetDeviceProcAddr(d,"vkGetMemoryFdKHR");
 PFN_vkGetSemaphoreFdKHR getfd=(PFN_vkGetSemaphoreFdKHR)vkGetDeviceProcAddr(d,"vkGetSemaphoreFdKHR");PFN_vkImportSemaphoreFdKHR importfd=(PFN_vkImportSemaphoreFdKHR)vkGetDeviceProcAddr(d,"vkImportSemaphoreFdKHR");
 if(!getp){P("STOP missing_AHB_properties_function");rc=16;goto out;}
 VkAndroidHardwareBufferFormatPropertiesANDROID fmt={.sType=VK_STRUCTURE_TYPE_ANDROID_HARDWARE_BUFFER_FORMAT_PROPERTIES_ANDROID};
 VkAndroidHardwareBufferPropertiesANDROID hp={.sType=VK_STRUCTURE_TYPE_ANDROID_HARDWARE_BUFFER_PROPERTIES_ANDROID,.pNext=&fmt};
 t=ns();VK("vkGetAndroidHardwareBufferPropertiesANDROID",getp(d,ahb,&hp));props_t=ns()-t;
 P("AHB_VK_PROPERTIES elapsed_ns=%"PRIu64" allocationSize=%"PRIu64" memoryTypeBits=0x%x format=%d externalFormat=%"PRIu64" features=0x%x",props_t,hp.allocationSize,hp.memoryTypeBits,fmt.format,fmt.externalFormat,fmt.formatFeatures);
 int format_match=fmt.format==VK_FORMAT_B8G8R8A8_UNORM;P("FORMAT_CHECK requested=VK_FORMAT_B8G8R8A8_UNORM returned=%d compatible=%d policy=use_returned_concrete_format",fmt.format,format_match);
 if(fmt.format==VK_FORMAT_UNDEFINED){P("STOP no_concrete_VkFormat externalFormat=%"PRIu64,fmt.externalFormat);rc=17;goto out;}if(fmt.externalFormat)P("FORMAT_NOTE concrete_VkFormat=%d externalFormat=%"PRIu64" continuing_with_returned_format",fmt.format,fmt.externalFormat);
 VkPhysicalDeviceExternalImageFormatInfo exq={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO,.handleType=VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID};
 VkPhysicalDeviceImageFormatInfo2 iq={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2,.pNext=&exq,.format=fmt.format,.type=VK_IMAGE_TYPE_2D,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT};
 VkExternalImageFormatProperties exo={.sType=VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES};VkImageFormatProperties2 iqo={.sType=VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2,.pNext=&exo};VkResult qr=vkGetPhysicalDeviceImageFormatProperties2(ph,&iq,&iqo);P("VK vkGetPhysicalDeviceImageFormatProperties2=%d external_features=0x%x",qr,exo.externalMemoryProperties.externalMemoryFeatures);if(qr){rc=18;goto out;}
 int dmabuf_exportable=0;
 if(dma_buf_ext&&memory_fd_ext&&get_memory_fd){
  VkPhysicalDeviceExternalImageFormatInfo dx={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO,.handleType=VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT};
  VkPhysicalDeviceImageFormatInfo2 dix={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2,.pNext=&dx,.format=fmt.format,.type=VK_IMAGE_TYPE_2D,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT};
  VkExternalImageFormatProperties deo={.sType=VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES};
  VkImageFormatProperties2 dio={.sType=VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2,.pNext=&deo};
  VkResult dr=vkGetPhysicalDeviceImageFormatProperties2(ph,&dix,&dio);
  VkExternalMemoryProperties *dmp=&deo.externalMemoryProperties;
  dmabuf_exportable=(dr==VK_SUCCESS)&&((dmp->externalMemoryFeatures&VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT)!=0)&&((dmp->compatibleHandleTypes&VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT)!=0);
  P("DMABUF_IMAGE_QUERY result=%d features=0x%x compatible=0x%x exportable=%d",dr,dmp->externalMemoryFeatures,dmp->compatibleHandleTypes,dmabuf_exportable);
 }else P("DMABUF_IMAGE_QUERY=UNKNOWN missing_extension_or_function");

 VkExternalMemoryImageCreateInfo em={.sType=VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,.handleTypes=VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID};
 VkImageCreateInfo ici={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.pNext=&em,.imageType=VK_IMAGE_TYPE_2D,.format=fmt.format,.extent={W,H,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
 VkResult image_create_result=vkCreateImage(d,&ici,NULL,&im);
 if(image_create_result!=VK_SUCCESS&&dmabuf_exportable){
  P("AHB_DMABUF_EXPORT=UNKNOWN reason=dual_handle_image_create_failed vkResult=%d",image_create_result);
  dmabuf_exportable=0;em.handleTypes=VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID;
  VK("vkCreateImage_AHB_only_fallback",vkCreateImage(d,&ici,NULL,&im));
 }else if(image_create_result!=VK_SUCCESS){P("VK vkCreateImage=%d",image_create_result);rc=20;goto out;}
 else P("VK vkCreateImage=%d",image_create_result);
 VkMemoryRequirements mr;vkGetImageMemoryRequirements(d,im,&mr);uint32_t mt=UINT32_MAX;for(uint32_t i=0;i<32;i++)if((hp.memoryTypeBits&(1u<<i))&&(mr.memoryTypeBits&(1u<<i))){mt=i;break;}if(mt==UINT32_MAX){P("STOP no_common_memory_type image=0x%x ahb=0x%x",mr.memoryTypeBits,hp.memoryTypeBits);rc=19;goto out;}
 VkExportMemoryAllocateInfo export_info={.sType=VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO,.handleTypes=VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT};VkMemoryDedicatedAllocateInfo dai={.sType=VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,.image=im,.pNext=dmabuf_exportable?&export_info:NULL};VkImportAndroidHardwareBufferInfoANDROID imp={.sType=VK_STRUCTURE_TYPE_IMPORT_ANDROID_HARDWARE_BUFFER_INFO_ANDROID,.pNext=&dai,.buffer=ahb};
 VkMemoryAllocateInfo mai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.pNext=&imp,.allocationSize=hp.allocationSize,.memoryTypeIndex=mt};t=ns();
 VkResult ahb_alloc_result=vkAllocateMemory(d,&mai,NULL,&mem);
 if(ahb_alloc_result!=VK_SUCCESS&&dmabuf_exportable){
  P("AHB_DMABUF_EXPORT=UNKNOWN reason=AHB_import_dma_buf_export_allocation_failed vkResult=%d",ahb_alloc_result);
  dmabuf_exportable=0;dai.pNext=NULL;
  VK("vkAllocateMemory_import_AHB_fallback",vkAllocateMemory(d,&mai,NULL,&mem));
 }else if(ahb_alloc_result!=VK_SUCCESS){P("VK vkAllocateMemory_import_AHB=%d",ahb_alloc_result);rc=20;goto out;}
 else P("VK vkAllocateMemory_import_AHB=%d",ahb_alloc_result);
 import_t=ns()-t;t=ns();
 VkResult ahb_bind_result=vkBindImageMemory(d,im,mem,0);
 P("VK vkBindImageMemory_AHB_import=%d",ahb_bind_result);
 if(ahb_bind_result!=VK_SUCCESS&&dmabuf_exportable){
  P("AHB_DMABUF_EXPORT=UNKNOWN reason=exportable_AHB_import_bind_failed vkResult=%d",ahb_bind_result);
  vkFreeMemory(d,mem,NULL);mem=VK_NULL_HANDLE;dmabuf_exportable=0;dai.pNext=NULL;
  VK("vkAllocateMemory_import_AHB_bind_preserving_fallback",vkAllocateMemory(d,&mai,NULL,&mem));
  t=ns();VK("vkBindImageMemory_AHB_only_fallback",vkBindImageMemory(d,im,mem,0));bind_t=ns()-t;
 }else if(ahb_bind_result!=VK_SUCCESS){rc=20;goto out;}
 else bind_t=ns()-t;
 P("IMPORT_BIND format=%d memory_type=%u import_ns=%"PRIu64" bind_ns=%"PRIu64" image_handleTypes=AHB_ONLY allocation_export=%d",fmt.format,mt,import_t,bind_t,dmabuf_exportable);
 int dmabuf_result=0;
 if(!dmabuf_exportable){
  P("AHB_DMABUF_EXPORT=UNKNOWN reason=DMA_BUF_not_advertised_exportable");
 }else{
  VkMemoryGetFdInfoKHR gi={.sType=VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR,.memory=mem,.handleType=VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT};
  int ahb_dmabuf_fd=-1;VkResult gr=get_memory_fd(d,&gi,&ahb_dmabuf_fd);
  P("VK vkGetMemoryFdKHR_AHB_import=%d fd=%d",gr,ahb_dmabuf_fd);
  if(gr!=VK_SUCCESS||ahb_dmabuf_fd<0){
   P("AHB_DMABUF_EXPORT=UNKNOWN reason=vkGetMemoryFdKHR_failed");
  }else{
   struct stat source_st={0},received_st={0};
   int same=scm_rights_same_object(ahb_dmabuf_fd,&source_st,&received_st);
   P("SCM_RIGHTS_AHB_DMABUF same_object=%d source_dev=%ju source_ino=%ju source_size=%jd received_dev=%ju received_ino=%ju received_size=%jd",
     same,(uintmax_t)source_st.st_dev,(uintmax_t)source_st.st_ino,(intmax_t)source_st.st_size,
     (uintmax_t)received_st.st_dev,(uintmax_t)received_st.st_ino,(intmax_t)received_st.st_size);
   if(same){
    dmabuf_result=1;P("AHB_DMABUF_EXPORT=PASS provenance=vkGetMemoryFdKHR(VkDeviceMemory_imported_AHB) scm_rights_identity=verified staging_fd=not_used");
    m0_fd=ahb_dmabuf_fd; /* Keep exported FD, AHB and VkDeviceMemory alive through M0 transfer. */
   } else { P("AHB_DMABUF_EXPORT=UNKNOWN reason=SCM_RIGHTS_identity_not_proven"); close(ahb_dmabuf_fd); }
  }
 }

 VkCommandPoolCreateInfo pci={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};VK("vkCreateCommandPool",vkCreateCommandPool(d,&pci,NULL,&cp));VkCommandBufferAllocateInfo cai={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};VK("vkAllocateCommandBuffers",vkAllocateCommandBuffers(d,&cai,&cb));
 VkBufferCreateInfo bci={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=bytes,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};VK("vkCreateBuffer",vkCreateBuffer(d,&bci,NULL,&buf));VkMemoryRequirements br;vkGetBufferMemoryRequirements(d,buf,&br);VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(ph,&mp);uint32_t bmt=UINT32_MAX;for(uint32_t i=0;i<mp.memoryTypeCount;i++)if((br.memoryTypeBits&(1u<<i))&&(mp.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)){bmt=i;if(mp.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)break;}if(bmt==UINT32_MAX){rc=21;goto out;}
 VkMemoryAllocateInfo bma={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=br.size,.memoryTypeIndex=bmt};VK("vkAllocateMemory_staging",vkAllocateMemory(d,&bma,NULL,&bm));VK("vkBindBufferMemory",vkBindBufferMemory(d,buf,bm,0));VK("vkMapMemory",vkMapMemory(d,bm,0,bytes,0,&mapped));
 VkExportSemaphoreCreateInfo es={.sType=VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO,.handleTypes=VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT};VkSemaphoreCreateInfo sci={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,.pNext=&es};
 if(sync_ext&&getfd&&importfd){VK("vkCreateSemaphore_release",vkCreateSemaphore(d,&sci,NULL,&sem));}else P("SYNC_FD import/export unavailable");
 void *cpu=NULL;t=ns();int lr=AHardwareBuffer_lock(ahb,AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN,-1,NULL,&cpu);uint64_t lock_ns=ns()-t;P("CPU_LOCK_WRITE=%d elapsed_ns=%"PRIu64,lr,lock_ns);if(lr||!cpu){rc=22;goto out;}fill_rows((uint8_t*)cpu,actual.stride,W,H);int af=-1;t=ns();int ur=AHardwareBuffer_unlock(ahb,&af);P("CPU_UNLOCK_WRITE=%d elapsed_ns=%"PRIu64" fence_fd=%d",ur,ns()-t,af);if(ur){rc=23;goto out;}
 if(af>=0){uint64_t elapsed;int events;int p=waitfd(af,&elapsed,&events);P("AHB_UNLOCK_FENCE poll=%d events=0x%x wait_ns=%"PRIu64,p,events,elapsed);if(p<=0){close(af);rc=24;goto out;}if(sync_ext&&importfd){VK("vkCreateSemaphore_acquire",vkCreateSemaphore(d,&sci,NULL,&acquire));VkImportSemaphoreFdInfoKHR fi={.sType=VK_STRUCTURE_TYPE_IMPORT_SEMAPHORE_FD_INFO_KHR,.semaphore=acquire,.flags=VK_SEMAPHORE_IMPORT_TEMPORARY_BIT,.handleType=VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT,.fd=af};VK("vkImportSemaphoreFdKHR_acquire",importfd(d,&fi));af=-1;}else close(af);}
 VkImageMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT,.oldLayout=VK_IMAGE_LAYOUT_GENERAL,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_FOREIGN_EXT,.dstQueueFamilyIndex=family,.image=im,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
 VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};VK("vkBeginCommandBuffer",vkBeginCommandBuffer(cb,&begin));vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&barrier);VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={W,H,1}};vkCmdCopyImageToBuffer(cb,im,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buf,1,&copy);VK("vkEndCommandBuffer",vkEndCommandBuffer(cb));VkPipelineStageFlags wait_stage=VK_PIPELINE_STAGE_TRANSFER_BIT;VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=acquire?1u:0u,.pWaitSemaphores=acquire?&acquire:NULL,.pWaitDstStageMask=acquire?&wait_stage:NULL,.commandBufferCount=1,.pCommandBuffers=&cb};VK("vkQueueSubmit_cpu_to_gpu",vkQueueSubmit(q,1,&si,VK_NULL_HANDLE));VK("vkQueueWaitIdle_cpu_to_gpu",vkQueueWaitIdle(q));
 VkMemoryPropertyFlags bf=mp.memoryTypes[bmt].propertyFlags;if(!(bf&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)){VkMappedMemoryRange range={.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,.memory=bm,.offset=0,.size=VK_WHOLE_SIZE};VK("vkInvalidateMappedMemoryRanges",vkInvalidateMappedMemoryRanges(d,1,&range));}
 int bad=check((uint8_t*)mapped,(size_t)bytes);P("GPU_READBACK_CPU_PATTERN verified=%d first_bad=%d",bad<0,bad);if(bad>=0){rc=25;goto out;}
 VK("vkResetCommandBuffer",vkResetCommandBuffer(cb,0));VkImageMemoryBarrier b2={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=im,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
 VK("vkBeginCommandBuffer_gpu_write",vkBeginCommandBuffer(cb,&begin));vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&b2);VkClearColorValue color={{106.0f/255.0f,43.0f/255.0f,124.0f/255.0f,1.0f}};VkImageSubresourceRange sub={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};vkCmdClearColorImage(cb,im,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,&color,1,&sub);VkImageMemoryBarrier release_barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,.newLayout=VK_IMAGE_LAYOUT_GENERAL,.srcQueueFamilyIndex=family,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_FOREIGN_EXT,.image=im,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,NULL,0,NULL,1,&release_barrier);VK("vkEndCommandBuffer_gpu_write",vkEndCommandBuffer(cb));
 VkSubmitInfo si2={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cb,.signalSemaphoreCount=sem?1u:0u,.pSignalSemaphores=sem?&sem:NULL};VK("vkQueueSubmit_gpu_write",vkQueueSubmit(q,1,&si2,VK_NULL_HANDLE));
 if(sem){VkSemaphoreGetFdInfoKHR gi={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR,.semaphore=sem,.handleType=VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT};VK("vkGetSemaphoreFdKHR",getfd(d,&gi,&fd));uint64_t elapsed;int events;int p=waitfd(fd,&elapsed,&events);wait_t=elapsed;P("SYNC_FD_RELEASE poll=%d events=0x%x wait_ns=%"PRIu64,p,events,elapsed);close(fd);fd=-1;if(p<=0){rc=26;goto out;}}else VK("vkQueueWaitIdle_gpu_write",vkQueueWaitIdle(q));
 void *readback=NULL;t=ns();lr=AHardwareBuffer_lock(ahb,AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN,-1,NULL,&readback);P("CPU_LOCK_READ=%d elapsed_ns=%"PRIu64,lr,ns()-t);if(lr||!readback){rc=27;goto out;}uint8_t *px=readback;int ok=px[0]==106&&px[1]==43&&px[2]==124&&px[3]==255;P("GPU_WRITE_CPU_READ verified=%d pixel0=%02x,%02x,%02x,%02x",ok,px[0],px[1],px[2],px[3]);AHardwareBuffer_unlock(ahb,NULL);if(!ok){rc=28;goto out;}
 if(m0_fd>=0){
  const char *m0_socket=getenv("APKARCHY_M0_SOCKET");
  if(!m0_socket||!*m0_socket)P("M0_RESULT=UNKNOWN operation=connect errno=%d detail=APKARCHY_M0_SOCKET_unset",EINVAL);
  else {char ack_operation[64]={0};int sr=send_to_m0(m0_fd,m0_socket,ack_operation,sizeof(ack_operation));if(sr==0)P("M0_RESULT=PASS receiver_ack=verified checks=fstat_identity,mmap_shared,dma_buf_sync_start_end");else P("M0_RESULT=UNKNOWN operation=%s errno=%d detail=%s",ack_operation[0]?ack_operation:"SCM_RIGHTS_send",errno,strerror(errno));}
 } else P("M0_RESULT=UNKNOWN operation=export errno=%d detail=AHB_dma_buf_fd_unavailable",ENOTSUP);
 P("CACHE cpu_lock_unlock_gpu_copy_gpu_clear_cpu_lock=PASS AHB_explicit_flush_invalidate=not_exposed_by_NDK_lock staging_host_coherent=%d",!!(bf&VK_MEMORY_PROPERTY_HOST_COHERENT_BIT));
 P("TIMING alloc_ns=%"PRIu64" properties_ns=%"PRIu64" import_ns=%"PRIu64" bind_ns=%"PRIu64" sync_wait_ns=%"PRIu64,alloc,props_t,import_t,bind_t,wait_t);
 P("AHB_PROBE_RESULT=PASS returned_VkFormat=%d B8G8R8A8_match=%d",fmt.format,format_match);P("AHB_DMABUF_RESULT=%s",dmabuf_result?"PASS":"UNKNOWN");
out:
 if(m0_fd>=0)close(m0_fd);if(fd>=0)close(fd);if(mapped&&d&&bm)vkUnmapMemory(d,bm);if(d){if(acquire)vkDestroySemaphore(d,acquire,NULL);if(sem)vkDestroySemaphore(d,sem,NULL);if(cb&&cp)vkFreeCommandBuffers(d,cp,1,&cb);if(cp)vkDestroyCommandPool(d,cp,NULL);if(buf)vkDestroyBuffer(d,buf,NULL);if(bm)vkFreeMemory(d,bm,NULL);if(im)vkDestroyImage(d,im,NULL);if(mem)vkFreeMemory(d,mem,NULL);vkDestroyDevice(d,NULL);}if(in)vkDestroyInstance(in,NULL);if(ahb)AHardwareBuffer_release(ahb);P("EXIT status=%d",rc);return rc;
}