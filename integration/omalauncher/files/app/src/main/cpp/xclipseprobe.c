#include <dlfcn.h>
#include <drm/amdgpu_drm.h>
#include <drm/drm.h>
#include <errno.h>
#include <fcntl.h>
#include <jni.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

typedef int32_t VkResult;
typedef void* VkPhysicalDevice;
typedef void* VkInstance;

typedef struct VkApplicationInfoX {
    uint32_t sType;
    const void* pNext;
    const char* pApplicationName;
    uint32_t applicationVersion;
    const char* pEngineName;
    uint32_t engineVersion;
    uint32_t apiVersion;
} VkApplicationInfoX;

typedef struct VkInstanceCreateInfoX {
    uint32_t sType;
    const void* pNext;
    uint32_t flags;
    const VkApplicationInfoX* pApplicationInfo;
    uint32_t enabledLayerCount;
    const char* const* ppEnabledLayerNames;
    uint32_t enabledExtensionCount;
    const char* const* ppEnabledExtensionNames;
} VkInstanceCreateInfoX;

typedef struct VkPhysicalDevicePropertiesX {
    uint32_t apiVersion;
    uint32_t driverVersion;
    uint32_t vendorID;
    uint32_t deviceID;
    uint32_t deviceType;
    char deviceName[256];
    uint8_t pipelineCacheUUID[16];
} VkPhysicalDevicePropertiesX;

typedef VkResult (*PFN_createInstance)(const VkInstanceCreateInfoX*, const void*, VkInstance*);
typedef VkResult (*PFN_enumerateDevices)(VkInstance, uint32_t*, VkPhysicalDevice*);
typedef void (*PFN_getProperties)(VkPhysicalDevice, VkPhysicalDevicePropertiesX*);
typedef void (*PFN_destroyInstance)(VkInstance, const void*);
typedef VkResult (*PFN_enumerateVersion)(uint32_t*);

_Static_assert(sizeof(VkPhysicalDevicePropertiesX) == 292, "VkPhysicalDeviceProperties size");
_Static_assert(offsetof(VkPhysicalDevicePropertiesX, vendorID) == 8, "vendorID offset");
_Static_assert(offsetof(VkPhysicalDevicePropertiesX, deviceID) == 12, "deviceID offset");
_Static_assert(offsetof(VkPhysicalDevicePropertiesX, deviceType) == 16, "deviceType offset");
_Static_assert(offsetof(VkPhysicalDevicePropertiesX, deviceName) == 20, "deviceName offset");
_Static_assert(offsetof(VkPhysicalDevicePropertiesX, pipelineCacheUUID) == 276, "pipelineCacheUUID offset");
_Static_assert(sizeof(VkApplicationInfoX) == 48, "VkApplicationInfo size");
_Static_assert(offsetof(VkApplicationInfoX, apiVersion) == 44, "apiVersion offset");
_Static_assert(sizeof(VkInstanceCreateInfoX) == 64, "VkInstanceCreateInfo size");
_Static_assert(offsetof(VkInstanceCreateInfoX, pApplicationInfo) == 24, "pApplicationInfo offset");
_Static_assert(offsetof(struct drm_amdgpu_info_device, device_id) == 0, "device_id offset");
_Static_assert(offsetof(struct drm_amdgpu_info_device, chip_rev) == 4, "chip_rev offset");
_Static_assert(offsetof(struct drm_amdgpu_info_device, family) == 16, "family offset");
_Static_assert(sizeof(struct drm_version) == 64, "drm_version size");

#define OUT_CAP 8192
#define STAGE_ENTER 1
#define STAGE_DLOPEN_OK 2
#define STAGE_SYMBOLS_OK 4
#define STAGE_INSTANCE_OK 8
#define STAGE_ENUMERATE_OK 16
#define STAGE_PROPS_READ 32
#define STAGE_EXIT_SENTINEL 64
#define STAGE_JNI_OK 128
#define STAGE_CANARY_FAIL 256
#define STAGE_TRUNCATED 512
#define STAGE_SNPRINTF_NEG 1024
#define STAGE_SANITIZED 2048
#define STAGE_JNI_FAIL 4096
#define STAGE_HEAP_FAIL 8192
#define STAGE_OPEN_RDWR_OK 2
#define STAGE_OPEN_RDONLY_OK 4
#define STAGE_VERSION_OK 8
#define STAGE_INFO_OK 16
#define STAGE_OPEN_FAIL 256
#define STAGE_VERSION_FAIL 512
#define STAGE_INFO_FAIL 1024

typedef struct OutBuf {
    unsigned char pre[16];
    char buf[OUT_CAP];
    unsigned char post[16];
    size_t used;
    int truncated;
    int neg;
} OutBuf;

static int vulkan_stage;
static int vulkan_out_len;
static int vulkan_canary_ok;
static int drm_stage;
static int drm_out_len;
static int drm_canary_ok;

static OutBuf* outbuf_new(void) {
    OutBuf* out = (OutBuf*)calloc(1, sizeof(OutBuf));
    if (out == NULL) {
        return NULL;
    }
    memset(out->pre, 0xA5, sizeof(out->pre));
    memset(out->post, 0xA5, sizeof(out->post));
    out->buf[0] = '\0';
    out->used = 0;
    return out;
}

static int outbuf_canary_ok(const OutBuf* out) {
    size_t i;
    for (i = 0; i < sizeof(out->pre); i++) {
        if (out->pre[i] != 0xA5) {
            return 0;
        }
    }
    for (i = 0; i < sizeof(out->post); i++) {
        if (out->post[i] != 0xA5) {
            return 0;
        }
    }
    return 1;
}

static void appendf(OutBuf* out, const char* fmt, ...) {
    if (out->used >= OUT_CAP - 1) {
        out->truncated = 1;
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out->buf + out->used, OUT_CAP - out->used, fmt, ap);
    va_end(ap);
    if (n < 0) {
        out->neg = 1;
        return;
    }
    if ((size_t)n >= OUT_CAP - out->used) {
        out->truncated = 1;
        out->used = OUT_CAP - 1;
        out->buf[out->used] = '\0';
        return;
    }
    out->used += (size_t)n;
}

static int sanitize(char* dst, size_t cap, const char* src) {
    size_t i;
    int changed = 0;
    if (cap == 0) {
        return 0;
    }
    for (i = 0; i + 1 < cap && src[i] != '\0'; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c < 0x20 || c >= 0x7f) {
            dst[i] = '?';
            changed = 1;
        } else {
            dst[i] = (char)c;
        }
    }
    dst[i] = '\0';
    return changed;
}

static jstring finish_string(JNIEnv* env, OutBuf* out, int* stage, int* out_len, int* canary_ok) {
    *canary_ok = outbuf_canary_ok(out);
    if (!*canary_ok) {
        *stage |= STAGE_CANARY_FAIL;
    }
    if (out->truncated) {
        *stage |= STAGE_TRUNCATED;
    }
    if (out->neg) {
        *stage |= STAGE_SNPRINTF_NEG;
    }
    *out_len = (int)out->used;
    jstring result = (*env)->NewStringUTF(env, out->buf);
    if (result == NULL) {
        *stage |= STAGE_JNI_FAIL;
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        }
        result = (*env)->NewStringUTF(env, "error NewStringUTF failed\n");
    } else {
        *stage |= STAGE_JNI_OK;
    }
    free(out);
    return result;
}

static const char* deviceTypeName(uint32_t t) {
    switch (t) {
        case 0: return "OTHER";
        case 1: return "INTEGRATED_GPU";
        case 2: return "DISCRETE_GPU";
        case 3: return "VIRTUAL_GPU";
        case 4: return "CPU";
        default: return "UNKNOWN";
    }
}

static const char* familyName(uint32_t f) {
    switch (f) {
        case 0: return "UNKNOWN";
        case 110: return "SI";
        case 120: return "CI";
        case 125: return "KV";
        case 130: return "VI";
        case 135: return "CZ";
        case 141: return "AI";
        case 142: return "RV";
        case 143: return "NV";
        case 144: return "VGH";
        case 145: return "GC_11_0_0";
        case 146: return "YC";
        case 148: return "GC_11_0_1";
        case 149: return "GC_10_3_6";
        case 150: return "GC_11_5_0";
        case 151: return "GC_10_3_7";
        case 152: return "GC_12_0_0";
        default: return "UNKNOWN_RAW";
    }
}

JNIEXPORT jstring JNICALL Java_dev_omalauncher_linux_XclipseVulkanProbe_probeStageInfo(JNIEnv* env, jclass clazz) {
    (void)clazz;
    char buf[256];
    snprintf(buf, sizeof(buf),
        "vulkan-stage=0x%x out-len=%d canary=%s\n",
        vulkan_stage, vulkan_out_len, vulkan_canary_ok ? "ok" : "fail");
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL Java_dev_omalauncher_linux_XclipseVulkanProbe_drmStageInfo(JNIEnv* env, jclass clazz) {
    (void)clazz;
    char buf[256];
    snprintf(buf, sizeof(buf),
        "drm-stage=0x%x out-len=%d canary=%s\n",
        drm_stage, drm_out_len, drm_canary_ok ? "ok" : "fail");
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL Java_dev_omalauncher_linux_XclipseVulkanProbe_probe(JNIEnv* env, jclass clazz) {
    (void)clazz;
    vulkan_stage = 0;
    vulkan_out_len = 0;
    vulkan_canary_ok = 0;
    OutBuf* out = outbuf_new();
    if (out == NULL) {
        vulkan_stage |= STAGE_HEAP_FAIL;
        return (*env)->NewStringUTF(env, "error heap outbuf\n");
    }
    vulkan_stage |= STAGE_ENTER;
    appendf(out, "probe-enter\n");
    void* handle = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        const char* err = dlerror();
        appendf(out, "error dlopen libvulkan.so: %s\n", err != NULL ? err : "unknown");
        appendf(out, "probe-exit\n");
        vulkan_stage |= STAGE_EXIT_SENTINEL;
        return finish_string(env, out, &vulkan_stage, &vulkan_out_len, &vulkan_canary_ok);
    }
    vulkan_stage |= STAGE_DLOPEN_OK;
    PFN_createInstance createInstance = (PFN_createInstance)dlsym(handle, "vkCreateInstance");
    PFN_enumerateDevices enumerateDevices = (PFN_enumerateDevices)dlsym(handle, "vkEnumeratePhysicalDevices");
    PFN_getProperties getProperties = (PFN_getProperties)dlsym(handle, "vkGetPhysicalDeviceProperties");
    PFN_destroyInstance destroyInstance = (PFN_destroyInstance)dlsym(handle, "vkDestroyInstance");
    PFN_enumerateVersion enumerateVersion = (PFN_enumerateVersion)dlsym(handle, "vkEnumerateInstanceVersion");
    if (createInstance == NULL || enumerateDevices == NULL || getProperties == NULL || destroyInstance == NULL) {
        appendf(out, "error missing vulkan symbols\n");
        appendf(out, "probe-exit\n");
        vulkan_stage |= STAGE_EXIT_SENTINEL;
        dlclose(handle);
        return finish_string(env, out, &vulkan_stage, &vulkan_out_len, &vulkan_canary_ok);
    }
    vulkan_stage |= STAGE_SYMBOLS_OK;
    uint32_t apiVersion = 0;
    if (enumerateVersion != NULL && enumerateVersion(&apiVersion) != 0) {
        apiVersion = 0;
    }
    if (apiVersion == 0) {
        apiVersion = 1u << 22;
    }
    appendf(out, "instance-api=%u.%u.%u\n", apiVersion >> 22, (apiVersion >> 12) & 0x3ffu, apiVersion & 0xfffu);
    VkApplicationInfoX app;
    memset(&app, 0, sizeof(app));
    app.sType = 1;
    app.pApplicationName = "OmalauncherDiag";
    app.applicationVersion = 1;
    app.pEngineName = "OmalauncherDiag";
    app.engineVersion = 1;
    app.apiVersion = apiVersion;
    VkInstanceCreateInfoX createInfo;
    memset(&createInfo, 0, sizeof(createInfo));
    createInfo.sType = 1;
    createInfo.pApplicationInfo = &app;
    VkInstance instance = NULL;
    VkResult result = createInstance(&createInfo, NULL, &instance);
    if (result != 0 || instance == NULL) {
        appendf(out, "error vkCreateInstance=%d\n", (int)result);
        appendf(out, "probe-exit\n");
        vulkan_stage |= STAGE_EXIT_SENTINEL;
        dlclose(handle);
        return finish_string(env, out, &vulkan_stage, &vulkan_out_len, &vulkan_canary_ok);
    }
    vulkan_stage |= STAGE_INSTANCE_OK;
    uint32_t count = 0;
    result = enumerateDevices(instance, &count, NULL);
    appendf(out, "physical-device-count=%u enumerate-result=%d\n", count, (int)result);
    if (result == 0 && count > 0) {
        uint32_t capacity = count;
        VkPhysicalDevice* devices = (VkPhysicalDevice*)calloc(capacity, sizeof(VkPhysicalDevice));
        if (devices != NULL) {
            uint32_t filled = 0;
            for (uint32_t attempt = 0; attempt < 4; attempt++) {
                filled = capacity;
                result = enumerateDevices(instance, &filled, devices);
                appendf(out, "enumerate-attempt=%u capacity=%u enumerate-filled=%u result=%d\n", attempt, capacity, filled, (int)result);
                if (result != 5) {
                    break;
                }
                uint32_t needed = filled;
                if (needed <= capacity) {
                    needed = 0;
                    VkResult query = enumerateDevices(instance, &needed, NULL);
                    appendf(out, "enumerate-requery count=%u result=%d\n", needed, (int)query);
                    if (query != 0 || needed <= capacity) {
                        break;
                    }
                }
                VkPhysicalDevice* grown = (VkPhysicalDevice*)realloc(devices, needed * sizeof(VkPhysicalDevice));
                if (grown == NULL) {
                    appendf(out, "error realloc devices needed=%u\n", needed);
                    break;
                }
                devices = grown;
                capacity = needed;
                memset(devices, 0, capacity * sizeof(VkPhysicalDevice));
            }
            appendf(out, "enumerate-filled=%u result=%d\n", filled, (int)result);
            if (result == 0) {
                vulkan_stage |= STAGE_ENUMERATE_OK;
                uint32_t limit = filled < capacity ? filled : capacity;
                for (uint32_t i = 0; i < limit; i++) {
                    VkPhysicalDevicePropertiesX* props = (VkPhysicalDevicePropertiesX*)calloc(1, sizeof(VkPhysicalDevicePropertiesX));
                    if (props == NULL) {
                        appendf(out, "error calloc props index=%u\n", i);
                        continue;
                    }
                    getProperties(devices[i], props);
                    vulkan_stage |= STAGE_PROPS_READ;
                    props->deviceName[255] = '\0';
                    char safeName[256];
                    if (sanitize(safeName, sizeof(safeName), props->deviceName)) {
                        vulkan_stage |= STAGE_SANITIZED;
                    }
                    appendf(out,
                        "device %u vendorID=0x%04x deviceID=0x%04x type=%s(%u) name=%s api=%u.%u.%u driverVersion=%u.%u.%u driverVersionRaw=0x%08x\n",
                        i, props->vendorID, props->deviceID, deviceTypeName(props->deviceType), props->deviceType,
                        safeName, props->apiVersion >> 22, (props->apiVersion >> 12) & 0x3ffu, props->apiVersion & 0xfffu,
                        props->driverVersion >> 22, (props->driverVersion >> 12) & 0x3ffu, props->driverVersion & 0xfffu, props->driverVersion);
                    free(props);
                }
            } else {
                appendf(out, "enumerate-error result=%d filled=%u capacity=%u\n", (int)result, filled, capacity);
            }
            free(devices);
        } else {
            appendf(out, "error calloc devices\n");
        }
    } else if (result != 0) {
        appendf(out, "enumerate-error result=%d count=%u\n", (int)result, count);
    }
    destroyInstance(instance, NULL);
    dlclose(handle);
    appendf(out, "probe-exit\n");
    vulkan_stage |= STAGE_EXIT_SENTINEL;
    return finish_string(env, out, &vulkan_stage, &vulkan_out_len, &vulkan_canary_ok);
}

JNIEXPORT jstring JNICALL Java_dev_omalauncher_linux_XclipseVulkanProbe_probeDrm(JNIEnv* env, jclass clazz) {
    (void)clazz;
    drm_stage = 0;
    drm_out_len = 0;
    drm_canary_ok = 0;
    OutBuf* out = outbuf_new();
    if (out == NULL) {
        drm_stage |= STAGE_HEAP_FAIL;
        return (*env)->NewStringUTF(env, "error heap outbuf\n");
    }
    drm_stage |= STAGE_ENTER;
    appendf(out, "drm-probe-enter\n");
    appendf(out,
        "drm-structs sizeof-drm-version=%zu sizeof-amdgpu-info=%zu sizeof-amdgpu-info-device=%zu ioctl-version=0x%lx ioctl-amdgpu-info=0x%lx amd-info-dev-info=0x%x\n",
        sizeof(struct drm_version), sizeof(struct drm_amdgpu_info), sizeof(struct drm_amdgpu_info_device),
        (unsigned long)DRM_IOCTL_VERSION, (unsigned long)DRM_IOCTL_AMDGPU_INFO, AMDGPU_INFO_DEV_INFO);
    int fd = open("/dev/dri/renderD128", O_RDWR | O_CLOEXEC);
    int openErrno = errno;
    const char* mode = "rdwr";
    if (fd >= 0) {
        drm_stage |= STAGE_OPEN_RDWR_OK;
        appendf(out, "drm-open path=/dev/dri/renderD128 mode=%s result=ok fd=%d\n", mode, fd);
    } else {
        appendf(out, "drm-open path=/dev/dri/renderD128 mode=%s result=error errno=%d (%s)\n", mode, openErrno, strerror(openErrno));
        fd = open("/dev/dri/renderD128", O_RDONLY | O_CLOEXEC);
        openErrno = errno;
        mode = "rdonly";
        if (fd >= 0) {
            drm_stage |= STAGE_OPEN_RDONLY_OK;
            appendf(out, "drm-open path=/dev/dri/renderD128 mode=%s result=ok fd=%d\n", mode, fd);
        }
    }
    if (fd < 0) {
        drm_stage |= STAGE_OPEN_FAIL;
        appendf(out, "drm-open-error errno=%d (%s)\n", openErrno, strerror(openErrno));
        appendf(out, "drm-probe-exit\n");
        drm_stage |= STAGE_EXIT_SENTINEL;
        return finish_string(env, out, &drm_stage, &drm_out_len, &drm_canary_ok);
    }
    char verName[64];
    char verDate[64];
    char verDesc[128];
    memset(verName, 0, sizeof(verName));
    memset(verDate, 0, sizeof(verDate));
    memset(verDesc, 0, sizeof(verDesc));
    struct drm_version version;
    memset(&version, 0, sizeof(version));
    version.name_len = sizeof(verName);
    version.name = verName;
    version.date_len = sizeof(verDate);
    version.date = verDate;
    version.desc_len = sizeof(verDesc);
    version.desc = verDesc;
    errno = 0;
    int versionResult = ioctl(fd, DRM_IOCTL_VERSION, &version);
    int versionErrno = errno;
    if (versionResult == 0) {
        drm_stage |= STAGE_VERSION_OK;
    } else {
        drm_stage |= STAGE_VERSION_FAIL;
    }
    char safeName[64];
    char safeDate[64];
    char safeDesc[128];
    int nameChanged = sanitize(safeName, sizeof(safeName), verName);
    int dateChanged = sanitize(safeDate, sizeof(safeDate), verDate);
    int descChanged = sanitize(safeDesc, sizeof(safeDesc), verDesc);
    if (nameChanged || dateChanged || descChanged) {
        drm_stage |= STAGE_SANITIZED;
    }
    appendf(out,
        "drm-version ioctl-result=%d errno=%d (%s) major=%d minor=%d patch=%d name=%s date=%s desc=%s\n",
        versionResult, versionErrno, strerror(versionErrno),
        version.version_major, version.version_minor, version.version_patchlevel,
        safeName, safeDate, safeDesc);
    struct drm_amdgpu_info_device infoDevice;
    memset(&infoDevice, 0, sizeof(infoDevice));
    struct drm_amdgpu_info request;
    memset(&request, 0, sizeof(request));
    request.return_pointer = (uint64_t)(uintptr_t)&infoDevice;
    request.return_size = (uint32_t)sizeof(infoDevice);
    request.query = AMDGPU_INFO_DEV_INFO;
    errno = 0;
    int infoResult = ioctl(fd, DRM_IOCTL_AMDGPU_INFO, &request);
    int infoErrno = errno;
    if (infoResult == 0) {
        drm_stage |= STAGE_INFO_OK;
        appendf(out,
            "amdgpu-dev-info ioctl-result=%d errno=%d (%s) device-id=0x%04x (%u) chip-rev=0x%x external-rev=0x%x pci-rev=0x%x family=%u (%s) num-shader-engines=%u num-shader-arrays-per-engine=%u cu-active-number=%u\n",
            infoResult, infoErrno, strerror(infoErrno),
            infoDevice.device_id, infoDevice.device_id, infoDevice.chip_rev, infoDevice.external_rev,
            infoDevice.pci_rev, infoDevice.family, familyName(infoDevice.family),
            infoDevice.num_shader_engines, infoDevice.num_shader_arrays_per_engine, infoDevice.cu_active_number);
    } else {
        drm_stage |= STAGE_INFO_FAIL;
        appendf(out,
            "amdgpu-dev-info ioctl-result=%d errno=%d (%s) device-id=0x%04x (%u) chip-rev=0x%x external-rev=0x%x pci-rev=0x%x family=%u (%s) num-shader-engines=%u num-shader-arrays-per-engine=%u cu-active-number=%u\n",
            infoResult, infoErrno, strerror(infoErrno),
            infoDevice.device_id, infoDevice.device_id, infoDevice.chip_rev, infoDevice.external_rev,
            infoDevice.pci_rev, infoDevice.family, familyName(infoDevice.family),
            infoDevice.num_shader_engines, infoDevice.num_shader_arrays_per_engine, infoDevice.cu_active_number);
    }
    close(fd);
    appendf(out, "drm-probe-exit\n");
    drm_stage |= STAGE_EXIT_SENTINEL;
    return finish_string(env, out, &drm_stage, &drm_out_len, &drm_canary_ok);
}
