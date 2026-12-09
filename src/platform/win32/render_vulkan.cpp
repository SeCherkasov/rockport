#include "game/math/native_exponent.h"
#include "platform/render_gpu.h"
#include "platform/render/threaded_device.h"
#include "platform/fixed_task_pool.h"
#include "platform/runtime_cleanup.h"
#include "platform/game_directory.h"
#include "core/log.h"
#include "core/config.h"
#include "render_fp_environment.h"
#include "platform/render/material_assets.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#define VK_USE_PLATFORM_WIN32_KHR
#endif
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#ifdef _WIN32
#include <vulkan/vulkan_win32.h>
#else
#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <dlfcn.h>
#include <unistd.h>
#include <filesystem>
#include <cstdlib>
#endif
#if defined(__linux__)
#include <cerrno>
#include <sys/resource.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <functional>
#include <filesystem>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "platform/render/vulkan_draw_stream.h"
#include "platform/render/vulkan_pipeline_recipes.h"
#include "platform/render/vulkan_object_shader.h"

namespace nfs::platform::render::gpu {
namespace {
struct AcquireHostUsage {
    bool supported=false,valid=false;
    int status=0,error=0;
    std::uint64_t userUs=0,systemUs=0,voluntary=0,involuntary=0;
};
#if defined(__linux__) && defined(RUSAGE_THREAD)
bool AcquireHostTimeUs(const timeval& value,std::uint64_t& result) {
    if(value.tv_sec<0 || value.tv_usec<0 || value.tv_usec>=1000000)return false;
    const auto seconds=static_cast<std::uint64_t>(value.tv_sec);
    const auto micros=static_cast<std::uint64_t>(value.tv_usec);
    if(seconds>(std::numeric_limits<std::uint64_t>::max()-micros)/1000000)return false;
    result=seconds*1000000+micros;return true;
}
#endif
AcquireHostUsage ReadAcquireHostUsage() {
    AcquireHostUsage result;
#if defined(__linux__) && defined(RUSAGE_THREAD)
    result.supported=true;
    rusage usage{};
    result.status=getrusage(RUSAGE_THREAD,&usage);
    result.error=result.status==0?0:errno;
    if(result.status!=0 || usage.ru_nvcsw<0 || usage.ru_nivcsw<0 ||
       !AcquireHostTimeUs(usage.ru_utime,result.userUs) ||
       !AcquireHostTimeUs(usage.ru_stime,result.systemUs))return result;
    result.voluntary=static_cast<std::uint64_t>(usage.ru_nvcsw);
    result.involuntary=static_cast<std::uint64_t>(usage.ru_nivcsw);
    result.valid=true;
#endif
    return result;
}
struct AcquireHostDelta {
    bool supported=false,valid=false;
    int beforeStatus=0,beforeError=0,afterStatus=0,afterError=0;
    std::uint64_t userUs=0,systemUs=0,totalUs=0,voluntary=0,involuntary=0;
};
AcquireHostDelta SubtractAcquireHostUsage(const AcquireHostUsage& before,const AcquireHostUsage& after) {
    AcquireHostDelta result;
    result.supported=before.supported && after.supported;
    result.beforeStatus=before.status;result.beforeError=before.error;
    result.afterStatus=after.status;result.afterError=after.error;
    if(!result.supported || !before.valid || !after.valid || after.userUs<before.userUs ||
       after.systemUs<before.systemUs || after.voluntary<before.voluntary || after.involuntary<before.involuntary)return result;
    const auto user=after.userUs-before.userUs,system=after.systemUs-before.systemUs;
    if(user>std::numeric_limits<std::uint64_t>::max()-system)return result;
    result.userUs=user;result.systemUs=system;result.totalUs=user+system;
    result.voluntary=after.voluntary-before.voluntary;result.involuntary=after.involuntary-before.involuntary;
    result.valid=true;return result;
}
struct RenderKeyHash {
    std::size_t operator()(const std::vector<std::uint64_t>& key) const noexcept {
        std::size_t hash=2166136261u;
        for(const auto value:key) {
            hash^=static_cast<std::size_t>(value)^static_cast<std::size_t>(value>>32);
            hash*=16777619u;
        }
        return hash;
    }
};
// Long pipeline keys benefit from libstdc++ per-node hash storage.
// Keep this wrapper potentially throwing so its table caches each node hash;
// the delegated hash and complete vector equality are unchanged.
struct PipelineKeyHash {
    std::size_t operator()(const std::vector<std::uint64_t>& key) const {
        return RenderKeyHash{}(key);
    }
};
class DescriptorCache {
    struct Entry {
        std::vector<std::uint64_t> key;
        VkDescriptorSet set=VK_NULL_HANDLE;
        std::size_t hash=0;
        unsigned next=0;
    };
    std::array<unsigned,8192> buckets_{};
    std::vector<Entry> entries_;
    unsigned used_=0;
public:
    VkDescriptorSet Find(const std::vector<std::uint64_t>& key,std::size_t hash) const {
        for(unsigned link=buckets_[hash&(buckets_.size()-1)];link;link=entries_[link-1].next) {
            const auto& entry=entries_[link-1];
            if(entry.hash==hash && entry.key==key)return entry.set;
        }
        return VK_NULL_HANDLE;
    }
    void Insert(const std::vector<std::uint64_t>& key,std::size_t hash,VkDescriptorSet set) {
        if(used_==4096)return;
        if(used_==entries_.size())entries_.emplace_back();
        auto& entry=entries_[used_];
        const auto bucket=hash&(buckets_.size()-1);
        entry.key.assign(key.begin(),key.end());entry.hash=hash;entry.set=set;
        entry.next=buckets_[bucket];buckets_[bucket]=++used_;
    }
    void clear() {
        // Recycle lookup entries after their frame context has completed;
        // retain key storage instead of churning the heap.
        buckets_.fill(0);used_=0;
    }
    unsigned size() const { return used_; }
};
// Registry membership stays stable between resource creations/destructions.
// Cache both hits and misses, without dereferencing a possibly foreign handle.
template<class T> class ResourceLookup {
    struct Entry { const void* key=nullptr; T* value=nullptr; std::uint64_t epoch=0; };
    std::array<Entry,128> entries_{};
public:
    template<class Base> T* Find(Base* key, const std::unordered_set<const void*>& registry,
            std::uint64_t epoch) {
        if(!key)return nullptr;
        auto hash=reinterpret_cast<std::uintptr_t>(key)>>4;
        hash^=hash>>9;hash*=0x9e3779b1u;
        auto& entry=entries_[hash&(entries_.size()-1)];
        if(entry.key!=key || entry.epoch!=epoch) {
            entry={key,registry.contains(key)?static_cast<T*>(key):nullptr,epoch};
        }
        return entry.value;
    }
};
struct SnapshotKey {
    std::uint64_t serial,version,layout;
    unsigned stream,offset,stride;
    bool operator==(const SnapshotKey&) const = default;
};
struct SnapshotKeyHash {
    std::size_t operator()(const SnapshotKey& key) const noexcept {
        std::size_t hash=2166136261u;
        const auto word=[&](std::uint64_t value) {
            hash^=static_cast<std::size_t>(value)^static_cast<std::size_t>(value>>32);
            hash*=16777619u;
        };
        word(key.serial);word(key.version);word(key.layout);
        word(key.stream);word(key.offset);word(key.stride);
        return hash;
    }
};
void Message(const char* text) {
    ::nfs::LogWarn("Vulkan: %s", text);
#ifdef _WIN32
    OutputDebugStringA(text);
    OutputDebugStringA("\n");
#endif
    std::fprintf(stderr, "Vulkan: %s\n", text);
}
bool Failure(const char* operation) {
    ::nfs::LogError("Vulkan initialization: %s", operation);
    return false;
}
#ifdef _WIN32
using LoaderLibrary = HMODULE;
LoaderLibrary OpenLoader() { return LoadLibraryA("vulkan-1.dll"); }
void CloseLoader(LoaderLibrary library) { FreeLibrary(library); }
auto LoaderSymbol(LoaderLibrary library, const char* name) { return GetProcAddress(library, name); }
#else
using LoaderLibrary = void*;
LoaderLibrary OpenLoader() { return dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL); }
void CloseLoader(LoaderLibrary library) { dlclose(library); }
void* LoaderSymbol(LoaderLibrary library, const char* name) { return dlsym(library, name); }
#endif
#ifndef _WIN32
class SdlVulkanLoaderLease {
    bool loaded_=false;
public:
    SdlVulkanLoaderLease()=default;
    SdlVulkanLoaderLease(const SdlVulkanLoaderLease&)=delete;
    SdlVulkanLoaderLease& operator=(const SdlVulkanLoaderLease&)=delete;
    ~SdlVulkanLoaderLease() {Reset();}
    bool Load() {
        if(loaded_)return true;
        loaded_=SDL_Vulkan_LoadLibrary(nullptr)==0;
        return loaded_;
    }
    void Reset() {
        if(loaded_) {loaded_=false;SDL_Vulkan_UnloadLibrary();}
    }
};
#endif
bool Win32Failure(const char* operation) {
#ifdef _WIN32
    const auto error = GetLastError();
    ::nfs::LogError("Vulkan initialization: %s failed, Win32 error %lu", operation, error);
#else
    const char* error = dlerror();
    ::nfs::LogError("Vulkan initialization: %s failed: %s", operation, error ? error : SDL_GetError());
#endif
    return false;
}
bool Result(VkResult result, const char* operation) {
    if (result == VK_SUCCESS) return true;
    char text[160];
    std::snprintf(text, sizeof(text), "%s failed: VkResult %d", operation, result);
    Message(text);
    return false;
}
bool EligibleDeviceProperties(const VkPhysicalDeviceProperties& properties) {
    return properties.apiVersion>=VK_API_VERSION_1_3 && properties.limits.maxBoundDescriptorSets>=2 &&
        properties.limits.maxPerStageDescriptorSamplers>=16 && properties.limits.maxPerStageDescriptorUniformBuffers>=4 &&
        properties.limits.maxDescriptorSetSamplers>=32 && properties.limits.maxDescriptorSetUniformBuffers>=3 &&
        properties.limits.maxDescriptorSetUniformBuffersDynamic>=3;
}
struct Functions {
#define VK_FN(name) PFN_vk##name name = nullptr
    VK_FN(GetInstanceProcAddr); VK_FN(GetDeviceProcAddr); VK_FN(CreateInstance);
    VK_FN(DestroyInstance);
#ifdef _WIN32
    VK_FN(CreateWin32SurfaceKHR);
#endif
    VK_FN(DestroySurfaceKHR);
    VK_FN(EnumeratePhysicalDevices); VK_FN(GetPhysicalDeviceProperties); VK_FN(GetPhysicalDeviceProperties2);
    VK_FN(GetPhysicalDeviceMemoryProperties); VK_FN(GetPhysicalDeviceFeatures2);
    VK_FN(GetPhysicalDeviceQueueFamilyProperties); VK_FN(GetPhysicalDeviceSurfaceSupportKHR);
    VK_FN(GetPhysicalDeviceSurfaceCapabilitiesKHR); VK_FN(GetPhysicalDeviceSurfaceFormatsKHR);
    VK_FN(GetPhysicalDeviceSurfacePresentModesKHR); VK_FN(GetPhysicalDeviceFormatProperties);
    VK_FN(GetPhysicalDeviceImageFormatProperties);
    VK_FN(CreateDevice); VK_FN(DestroyDevice); VK_FN(GetDeviceQueue); VK_FN(DeviceWaitIdle);
    VK_FN(CreateSwapchainKHR); VK_FN(DestroySwapchainKHR); VK_FN(GetSwapchainImagesKHR);
    VK_FN(AcquireNextImageKHR); VK_FN(QueuePresentKHR); VK_FN(QueueSubmit); VK_FN(QueueWaitIdle);
    VK_FN(WaitForPresentKHR);
    VK_FN(CreateCommandPool); VK_FN(DestroyCommandPool); VK_FN(AllocateCommandBuffers);
    VK_FN(FreeCommandBuffers); VK_FN(ResetCommandPool); VK_FN(ResetCommandBuffer); VK_FN(BeginCommandBuffer); VK_FN(EndCommandBuffer);
    VK_FN(CreateFence); VK_FN(DestroyFence); VK_FN(WaitForFences); VK_FN(ResetFences); VK_FN(GetFenceStatus);
    VK_FN(CreateSemaphore); VK_FN(DestroySemaphore); VK_FN(CreateImage); VK_FN(DestroyImage);
    VK_FN(GetImageMemoryRequirements); VK_FN(GetImageMemoryRequirements2);
    VK_FN(AllocateMemory); VK_FN(FreeMemory); VK_FN(BindImageMemory);
    VK_FN(CreateImageView); VK_FN(DestroyImageView); VK_FN(CreateBuffer); VK_FN(DestroyBuffer);
    VK_FN(GetBufferMemoryRequirements); VK_FN(BindBufferMemory); VK_FN(MapMemory); VK_FN(UnmapMemory);
    VK_FN(CreateShaderModule); VK_FN(DestroyShaderModule); VK_FN(CreateSampler); VK_FN(DestroySampler);
    VK_FN(CreateDescriptorSetLayout); VK_FN(DestroyDescriptorSetLayout);
    VK_FN(CreateDescriptorPool); VK_FN(DestroyDescriptorPool);
    VK_FN(AllocateDescriptorSets); VK_FN(UpdateDescriptorSets); VK_FN(CreatePipelineLayout);
    VK_FN(DestroyPipelineLayout); VK_FN(CreateGraphicsPipelines); VK_FN(DestroyPipeline);
    VK_FN(CreatePipelineCache); VK_FN(GetPipelineCacheData); VK_FN(DestroyPipelineCache);
    VK_FN(CmdPipelineBarrier); VK_FN(CmdCopyBuffer); VK_FN(CmdCopyBufferToImage); VK_FN(CmdCopyImageToBuffer);
    VK_FN(CmdCopyImage); VK_FN(CmdBlitImage); VK_FN(CmdResolveImage); VK_FN(CmdBeginRendering);
    VK_FN(CmdEndRendering); VK_FN(CmdClearAttachments); VK_FN(CmdBindPipeline);
    VK_FN(CmdBindDescriptorSets); VK_FN(CmdBindVertexBuffers); VK_FN(CmdBindIndexBuffer);
    VK_FN(CmdSetViewport); VK_FN(CmdSetScissor); VK_FN(CmdDraw); VK_FN(CmdDrawIndexed);
    VK_FN(CmdDrawIndirect); VK_FN(CmdDrawIndexedIndirect); VK_FN(CmdExecuteCommands);
    VK_FN(CreateQueryPool); VK_FN(DestroyQueryPool); VK_FN(CmdResetQueryPool);
    VK_FN(CmdWriteTimestamp); VK_FN(GetQueryPoolResults); VK_FN(CmdBeginQuery); VK_FN(CmdEndQuery);
#undef VK_FN
};
class NativeBuffer;
enum class SyncReason : unsigned {
    Unknown, FrameReuse, CommandReuse, Present, ReadbackBefore, ReadbackAfter,
    UploadBatch, ImageDestruction, Recreate, Shutdown, Chunk, Count
};
struct Runtime {
    LoaderLibrary library = nullptr;
#ifndef _WIN32
    SdlVulkanLoaderLease sdlVulkanLoader;
#endif
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    unsigned family = 0;
    unsigned timestampBits = 0;
    Functions vk;
    VkPhysicalDeviceMemoryProperties memory{};
    VkPhysicalDeviceProperties properties{};
    VkPhysicalDeviceFeatures features{};
    VkPhysicalDeviceDepthStencilResolveProperties depthResolve{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_STENCIL_RESOLVE_PROPERTIES};
    std::map<VkFormat,VkFormatProperties> formatProperties;
    std::unordered_set<const void*> images, buffers, shaders;
    std::unordered_map<std::uint64_t,NativeBuffer*> buffersBySerial;
    std::vector<std::uint64_t> completionDirtyBuffers;
    std::uint64_t descriptorResourceEpoch=0;
    std::uint64_t uniformAllocationEpoch=0;
    std::uint64_t resourceEpoch=1;
    std::uint64_t imageEpoch=1,bufferEpoch=1,shaderEpoch=1;
    std::uint64_t nextOwnedImageSerial=0;
    std::uint64_t imageWriteEpoch=0;
    std::uint32_t loggedBufferMemoryTypes=0,loggedStaticMemoryTypes=0;
    std::function<bool(SyncReason)> drain;
    std::function<void()> flushCapture;
    std::function<void()> savePipelineRecipes;
    std::function<void()> finishPresentation;
    struct MemoryUsage {
        std::uint64_t count=0,allocated=0,freed=0;
        VkDeviceSize bytes=0;
    } imageMemory,bufferMemory;
    static constexpr VkDeviceSize imageBlockBytes=8u*1024*1024;
    static constexpr VkDeviceSize maximumPooledImageBytes=2u*1024*1024;
    std::uint32_t imagePoolGrowthFailures=0;
    struct ImageMemoryBlock {
        struct Range { VkDeviceSize offset=0,size=0; };
        VkDeviceMemory memory=VK_NULL_HANDLE;
        unsigned type=0,used=0;
        std::array<Range,512> ranges{};
    };
    // Only optimal images share these allocations; buffers retain their own memory.
    // Fixed metadata caps pooled commitment at 256 MiB without reserving it up front.
    std::array<ImageMemoryBlock,32> imageMemoryBlocks{};
    std::size_t pipelineCount=0,descriptorPoolCount=0;
    bool allocationFailureLogged=false;
    bool failed = false;
    VkPipelineCache pipelineCache = VK_NULL_HANDLE;
#ifdef _WIN32
    std::wstring pipelineCachePath;
#else
    std::string pipelineCachePath;
#endif
    bool savePipelineCache = false;
    static constexpr std::size_t maximumCacheBytes = 32u*1024*1024;

    void LogMemory(const char* reason,VkDeviceSize requested=0,unsigned type=~0u,VkResult result=VK_SUCCESS) const {
        const auto heap=type<memory.memoryTypeCount?memory.memoryTypes[type].heapIndex:~0u;
        const auto heapBytes=heap<memory.memoryHeapCount?memory.memoryHeaps[heap].size:0;
        unsigned pooledBlocks=0,pooledRanges=0;
        VkDeviceSize pooledUsed=0;
        for(const auto& block:imageMemoryBlocks) {
            if(!block.memory)continue;
            ++pooledBlocks;pooledRanges+=block.used;
            for(unsigned i=0;i<block.used;++i)pooledUsed+=block.ranges[i].size;
        }
        const auto pooledSlack=pooledBlocks*imageBlockBytes-pooledUsed;
        ::nfs::LogInfo("Vulkan memory %s: image_count=%llu image_bytes=%llu image_allocated=%llu image_freed=%llu buffer_count=%llu buffer_bytes=%llu buffer_allocated=%llu buffer_freed=%llu images=%zu buffers=%zu shaders=%zu pipelines=%zu descriptor_pools=%zu max_allocations=%u requested=%llu type=%u heap=%u heap_bytes=%llu result=%d image_pooled_blocks=%u image_pooled_ranges=%u image_pooled_used_bytes=%llu image_pooled_slack_bytes=%llu",
            reason,static_cast<unsigned long long>(imageMemory.count),static_cast<unsigned long long>(imageMemory.bytes),
            static_cast<unsigned long long>(imageMemory.allocated),static_cast<unsigned long long>(imageMemory.freed),
            static_cast<unsigned long long>(bufferMemory.count),static_cast<unsigned long long>(bufferMemory.bytes),
            static_cast<unsigned long long>(bufferMemory.allocated),static_cast<unsigned long long>(bufferMemory.freed),
            images.size(),buffers.size(),shaders.size(),pipelineCount,descriptorPoolCount,properties.limits.maxMemoryAllocationCount,
            static_cast<unsigned long long>(requested),type,heap,static_cast<unsigned long long>(heapBytes),result,
            pooledBlocks,pooledRanges,static_cast<unsigned long long>(pooledUsed),static_cast<unsigned long long>(pooledSlack));
    }
    VkResult AllocateMemory(const VkMemoryAllocateInfo& info,VkDeviceMemory* allocation,bool image) {
        VkDeviceMemory created=VK_NULL_HANDLE;
        const auto result=vk.AllocateMemory(device,&info,nullptr,&created);
        if(result==VK_SUCCESS) {
            *allocation=created;
            auto& usage=image?imageMemory:bufferMemory;
            ++usage.count;++usage.allocated;usage.bytes+=info.allocationSize;
        } else if(!allocationFailureLogged) {
            allocationFailureLogged=true;
            LogMemory(image?"first image allocation failure":"first buffer allocation failure",info.allocationSize,info.memoryTypeIndex,result);
        }
        return result;
    }
    void FreeMemory(VkDeviceMemory allocation,VkDeviceSize bytes,bool image) {
        vk.FreeMemory(device,allocation,nullptr);
        auto& usage=image?imageMemory:bufferMemory;
        --usage.count;++usage.freed;usage.bytes-=bytes;
        imagePoolGrowthFailures=0;
    }

    static bool ReserveImageRange(ImageMemoryBlock& block,const VkMemoryRequirements& requirements,
                                  VkDeviceSize& result) {
        if(block.used==block.ranges.size())return false;
        VkDeviceSize offset=0;
        for(unsigned position=0;position<=block.used;++position) {
            const auto end=position<block.used?block.ranges[position].offset:imageBlockBytes;
            // Alignment only increases offset: a raw gap too small cannot fit.
            if(offset<=end && requirements.size<=end-offset) {
                const auto remainder=offset%requirements.alignment;
                if(remainder) {
                    const auto padding=requirements.alignment-remainder;
                    if(padding>imageBlockBytes-offset)return false;
                    offset+=padding;
                }
                if(offset<=end && requirements.size<=end-offset) {
                    std::move_backward(block.ranges.begin()+position,block.ranges.begin()+block.used,
                                       block.ranges.begin()+block.used+1);
                    block.ranges[position]={offset,requirements.size};
                    ++block.used;result=offset;return true;
                }
            }
            if(position<block.used)offset=block.ranges[position].offset+block.ranges[position].size;
        }
        return false;
    }
    VkResult AllocateImageMemory(VkImage image,const VkMemoryRequirements& requirements,unsigned type,
                                 bool dedicated,VkDeviceMemory& allocation,VkDeviceSize& offset,
                                 unsigned& blockIndex) {
        const auto heap=memory.memoryTypes[type].heapIndex;
        const bool pool=!dedicated && requirements.size && requirements.size<=maximumPooledImageBytes &&
            requirements.alignment && requirements.alignment<=imageBlockBytes &&
            imageBlockBytes<=memory.memoryHeaps[heap].size/16;
        if(pool) {
            for(unsigned i=0;i<imageMemoryBlocks.size();++i) {
                auto& block=imageMemoryBlocks[i];
                if(block.memory && block.type==type && ReserveImageRange(block,requirements,offset)) {
                    allocation=block.memory;blockIndex=i;return VK_SUCCESS;
                }
            }
            for(unsigned i=0;!(imagePoolGrowthFailures&(1u<<type)) && i<imageMemoryBlocks.size();++i) {
                auto& block=imageMemoryBlocks[i];
                if(block.memory)continue;
                VkMemoryAllocateInfo create{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
                create.allocationSize=imageBlockBytes;create.memoryTypeIndex=type;
                VkDeviceMemory created=VK_NULL_HANDLE;
                if(AllocateMemory(create,&created,true)!=VK_SUCCESS) {
                    // Avoid retrying optional block growth until a physical free
                    // changes the budget; existing free ranges remain reusable.
                    imagePoolGrowthFailures|=1u<<type;break;
                }
                block.memory=created;block.type=type;
                if(ReserveImageRange(block,requirements,offset)) {
                    allocation=created;blockIndex=i;return VK_SUCCESS;
                }
                FreeMemory(created,imageBlockBytes,true);block.memory=VK_NULL_HANDLE;
                break;
            }
        }
        // Required/preferred dedicated images, large images, or a full/fragmented
        // pool retain an exact-size allocation tied to this image.
        VkMemoryDedicatedAllocateInfo dedicatedImage{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO};
        dedicatedImage.image=image;
        VkMemoryAllocateInfo create{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        create.pNext=&dedicatedImage;create.allocationSize=requirements.size;create.memoryTypeIndex=type;
        offset=0;blockIndex=~0u;
        return AllocateMemory(create,&allocation,true);
    }
    void ReleaseImageMemory(VkDeviceMemory allocation,VkDeviceSize offset,VkDeviceSize bytes,unsigned blockIndex) {
        if(blockIndex==~0u) {FreeMemory(allocation,bytes,true);return;}
        auto& block=imageMemoryBlocks[blockIndex];
        for(unsigned i=0;i<block.used;++i) {
            if(block.ranges[i].offset!=offset)continue;
            std::move(block.ranges.begin()+i+1,block.ranges.begin()+block.used,block.ranges.begin()+i);
            if(!--block.used) {
                FreeMemory(block.memory,imageBlockBytes,true);block.memory=VK_NULL_HANDLE;
            }
            return;
        }
    }

    bool ValidPipelineCache(const void* bytes,std::size_t size) const {
        if(size<sizeof(VkPipelineCacheHeaderVersionOne) || size>maximumCacheBytes)return false;
        VkPipelineCacheHeaderVersionOne header{};
        std::memcpy(&header,bytes,sizeof(header));
        return header.headerSize==sizeof(header) && header.headerVersion==VK_PIPELINE_CACHE_HEADER_VERSION_ONE &&
            header.vendorID==properties.vendorID && header.deviceID==properties.deviceID &&
            std::memcmp(header.pipelineCacheUUID,properties.pipelineCacheUUID,VK_UUID_SIZE)==0;
    }
    std::string PipelineCacheFileName() const {
        char prefix[64];
        std::snprintf(prefix,sizeof(prefix),"vulkan-%08x-%08x-",properties.vendorID,properties.deviceID);
        std::string name=prefix;
        constexpr char hex[]="0123456789abcdef";
        for(auto byte:properties.pipelineCacheUUID){name+=hex[byte>>4];name+=hex[byte&15];}
        return name+".bin";
    }
    std::filesystem::path PipelineRecipeSeedPath() const {
        return ::nfs::platform::BundledAssetPath("pipeline-recipes/v4/" + PipelineCacheFileName());
    }
    void InitializePipelineCache() {
#ifdef _WIN32
        std::array<wchar_t,MAX_PATH+1> directory{};
        auto length=GetEnvironmentVariableW(L"LOCALAPPDATA",directory.data(),directory.size());
        if(!length || length>=directory.size())length=GetTempPathW(directory.size(),directory.data());
        if(length && length<directory.size()) {
            std::wstring path(directory.data(),length);
            if(path.back()!=L'\\' && path.back()!=L'/')path+=L'\\';
            path+=L"Rockport";
            if(CreateDirectoryW(path.c_str(),nullptr) || GetLastError()==ERROR_ALREADY_EXISTS) {
                pipelineCachePath=(std::filesystem::path(path)/PipelineCacheFileName()).native();
            }
        }
#else
        const char* base = std::getenv("XDG_CACHE_HOME");
        std::string directory;
        if (base && *base) directory = base;
        else if (const char* home = std::getenv("HOME")) directory = std::string(home) + "/.cache";
        if (!directory.empty()) {
            directory += "/rockport";
            std::error_code error;
            std::filesystem::create_directories(directory, error);
            if (!error) {
                pipelineCachePath=directory+"/"+PipelineCacheFileName();
            }
        }
#endif
        std::unique_ptr<std::byte[]> bytes;
        std::size_t size=0;
        if(!pipelineCachePath.empty()) {
#ifdef _WIN32
            const auto file=CreateFileW(pipelineCachePath.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file!=INVALID_HANDLE_VALUE) {
                LARGE_INTEGER length{};
                if(GetFileSizeEx(file,&length) && length.QuadPart>=static_cast<LONGLONG>(sizeof(VkPipelineCacheHeaderVersionOne)) &&
                   length.QuadPart<=static_cast<LONGLONG>(maximumCacheBytes)) {
                    bytes.reset(new(std::nothrow)std::byte[static_cast<std::size_t>(length.QuadPart)]);
                    DWORD read=0;
                    if(bytes && ReadFile(file,bytes.get(),static_cast<DWORD>(length.QuadPart),&read,nullptr) &&
                       read==length.QuadPart && ValidPipelineCache(bytes.get(),read))size=read;
                }
                CloseHandle(file);
                if(!size)::nfs::LogWarn("Vulkan pipeline cache: ignoring invalid, incompatible or unreadable file");
            }
#else
            if (auto* file = std::fopen(pipelineCachePath.c_str(), "rb")) {
                if (std::fseek(file, 0, SEEK_END) == 0) {
                    const auto length = std::ftell(file);
                    if (length >= static_cast<long>(sizeof(VkPipelineCacheHeaderVersionOne)) &&
                        static_cast<std::size_t>(length) <= maximumCacheBytes && std::fseek(file, 0, SEEK_SET) == 0) {
                        bytes.reset(new(std::nothrow) std::byte[length]);
                        if (bytes && std::fread(bytes.get(), 1, length, file) == static_cast<std::size_t>(length) &&
                            ValidPipelineCache(bytes.get(), length)) size = length;
                    }
                }
                std::fclose(file);
                if (!size) ::nfs::LogWarn("Vulkan pipeline cache: ignoring incompatible or unreadable file");
            }
#endif
        }
        VkPipelineCacheCreateInfo create{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
        create.initialDataSize=size;create.pInitialData=size?bytes.get():nullptr;
        auto result=vk.CreatePipelineCache(device,&create,nullptr,&pipelineCache);
        if(result!=VK_SUCCESS && size) {
            ::nfs::LogWarn("Vulkan pipeline cache: initial data rejected (%d), retrying empty",result);
            size=0;create.initialDataSize=0;create.pInitialData=nullptr;
            result=vk.CreatePipelineCache(device,&create,nullptr,&pipelineCache);
        }
        if(result!=VK_SUCCESS) {
            pipelineCache=VK_NULL_HANDLE;
            ::nfs::LogWarn("Vulkan pipeline cache: unavailable (%d); continuing without cache",result);
        } else ::nfs::LogInfo("Vulkan pipeline cache: loaded %zu bytes",size);
    }
    void SavePipelineCache() {
        if(!pipelineCache || !savePipelineCache || failed || pipelineCachePath.empty())return;
        std::size_t size=0;
        if(vk.GetPipelineCacheData(device,pipelineCache,&size,nullptr)!=VK_SUCCESS ||
           size<sizeof(VkPipelineCacheHeaderVersionOne) || size>maximumCacheBytes) {
            ::nfs::LogWarn("Vulkan pipeline cache: cannot save size %zu",size);return;
        }
        auto bytes=std::unique_ptr<std::byte[]>(new(std::nothrow)std::byte[size]);
        if(!bytes || vk.GetPipelineCacheData(device,pipelineCache,&size,bytes.get())!=VK_SUCCESS ||
           !ValidPipelineCache(bytes.get(),size)) {
            ::nfs::LogWarn("Vulkan pipeline cache: data unavailable; previous file retained");return;
        }
#ifdef _WIN32
        const auto temporary=pipelineCachePath+L".tmp-"+std::to_wstring(GetCurrentProcessId());
        const auto file=CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE) {
            ::nfs::LogWarn("Vulkan pipeline cache: cannot create output, Win32 error %lu",GetLastError());return;
        }
        DWORD written=0;
        const bool complete=WriteFile(file,bytes.get(),static_cast<DWORD>(size),&written,nullptr) && written==size;
        const bool closed=CloseHandle(file)!=0;
        if(complete && closed && MoveFileExW(temporary.c_str(),pipelineCachePath.c_str(),MOVEFILE_REPLACE_EXISTING)) {
            savePipelineCache=false;
            ::nfs::LogInfo("Vulkan pipeline cache: saved %zu bytes",size);
        } else {
            ::nfs::LogWarn("Vulkan pipeline cache: write failed; previous file retained (Win32 error %lu)",GetLastError());
            DeleteFileW(temporary.c_str());
        }
#else
        const auto temporary = pipelineCachePath + ".tmp-" + std::to_string(getpid());
        auto* file = std::fopen(temporary.c_str(), "wb");
        if (!file) { ::nfs::LogWarn("Vulkan pipeline cache: cannot create output"); return; }
        const bool complete = std::fwrite(bytes.get(), 1, size, file) == size;
        const bool closed = std::fclose(file) == 0;
        if (complete && closed && std::rename(temporary.c_str(), pipelineCachePath.c_str()) == 0) {
            savePipelineCache = false;
            ::nfs::LogInfo("Vulkan pipeline cache: saved %zu bytes", size);
        } else {
            ::nfs::LogWarn("Vulkan pipeline cache: write failed; previous file retained");
            std::remove(temporary.c_str());
        }
#endif
    }
    void ReleaseSurface() {
        if (surface && vk.DestroySurfaceKHR) vk.DestroySurfaceKHR(instance, surface, nullptr);
        surface=VK_NULL_HANDLE;
    }
    ~Runtime() {
        if (device) {
            if(vk.DeviceWaitIdle)vk.DeviceWaitIdle(device);
            for(auto& block:imageMemoryBlocks) {
                if(block.memory) {FreeMemory(block.memory,imageBlockBytes,true);block.memory=VK_NULL_HANDLE;}
            }
            if(pipelineCache) {
                SavePipelineCache();
                vk.DestroyPipelineCache(device,pipelineCache,nullptr);
            }
            if(vk.DestroyDevice)vk.DestroyDevice(device, nullptr);
        }
        ReleaseSurface();
        if (instance && vk.DestroyInstance) vk.DestroyInstance(instance, nullptr);
#ifndef _WIN32
        // Keep SDL's extension names and loader alive through instance teardown.
        // The window owns a separate reference; release only this runtime's load.
        sdlVulkanLoader.Reset();
#endif
        if (library) CloseLoader(library);
    }
    const VkFormatProperties& FormatProperties(VkFormat format) {
        auto [entry,inserted]=formatProperties.try_emplace(format);
        // Format capabilities are immutable for this runtime's physical device.
        if(inserted)vk.GetPhysicalDeviceFormatProperties(physical,format,&entry->second);
        return entry->second;
    }
    unsigned Memory(unsigned mask, VkMemoryPropertyFlags properties) const {
        for (unsigned i = 0; i < memory.memoryTypeCount; ++i)
            if ((mask & (1u << i)) && (memory.memoryTypes[i].propertyFlags & properties) == properties) return i;
        return ~0u;
    }
    void Drain(SyncReason reason=SyncReason::ImageDestruction) {
        if (drain) { if (!drain(reason)) failed = true; }
        else if (device && vk.DeviceWaitIdle) vk.DeviceWaitIdle(device);
    }
};
std::vector<const char*> SurfaceExtensions([[maybe_unused]] Runtime& runtime) {
#ifdef _WIN32
    return {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
#else
    if (!runtime.sdlVulkanLoader.Load()) { Message(SDL_GetError()); return {}; }
    unsigned count = 0;
    if (!SDL_Vulkan_GetInstanceExtensions(nullptr, &count, nullptr) || !count) return {};
    std::vector<const char*> extensions(count);
    if (!SDL_Vulkan_GetInstanceExtensions(nullptr, &count, extensions.data())) return {};
    extensions.resize(count);
    return extensions;
#endif
}
std::vector<std::weak_ptr<Runtime>>& LiveVulkanRuntimes() {
    static std::vector<std::weak_ptr<Runtime>> runtimes;
    return runtimes;
}
struct FormatData { VkFormat format; unsigned bytes, block; VkImageAspectFlags aspect; };
FormatData Describe(Format format) {
    switch (format) {
        case Format::BGRA8: return {VK_FORMAT_B8G8R8A8_UNORM,4,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::RGBA8: return {VK_FORMAT_R8G8B8A8_UNORM,4,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::RGB565: return {VK_FORMAT_R5G6B5_UNORM_PACK16,2,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::ARGB1555: return {VK_FORMAT_A1R5G5B5_UNORM_PACK16,2,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::ARGB4444: return {VK_FORMAT_R4G4B4A4_UNORM_PACK16,2,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::A8: case Format::L8: return {VK_FORMAT_R8_UNORM,1,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::RG16F: return {VK_FORMAT_R16G16_SFLOAT,4,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::RGBA16F: return {VK_FORMAT_R16G16B16A16_SFLOAT,8,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::R32F: return {VK_FORMAT_R32_SFLOAT,4,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::RGBA32F: return {VK_FORMAT_R32G32B32A32_SFLOAT,16,0,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::BC1: return {VK_FORMAT_BC1_RGBA_UNORM_BLOCK,0,8,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::BC2: return {VK_FORMAT_BC2_UNORM_BLOCK,0,16,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::BC3: return {VK_FORMAT_BC3_UNORM_BLOCK,0,16,VK_IMAGE_ASPECT_COLOR_BIT};
        case Format::Depth16: return {VK_FORMAT_D16_UNORM,2,0,VK_IMAGE_ASPECT_DEPTH_BIT};
        case Format::Depth24Stencil8: return {VK_FORMAT_D24_UNORM_S8_UINT,4,0,VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT};
    }
    return {};
}
VkFormat Srgb(VkFormat format) {
    switch (format) {
        case VK_FORMAT_B8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_SRGB;
        case VK_FORMAT_R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_SRGB;
        case VK_FORMAT_BC1_RGBA_UNORM_BLOCK: return VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
        case VK_FORMAT_BC2_UNORM_BLOCK: return VK_FORMAT_BC2_SRGB_BLOCK;
        case VK_FORMAT_BC3_UNORM_BLOCK: return VK_FORMAT_BC3_SRGB_BLOCK;
        default: return VK_FORMAT_UNDEFINED;
    }
}
Extent Mip(const ImageDesc& description, unsigned level) {
    return {std::max(1u, description.size.width >> level), std::max(1u, description.size.height >> level)};
}
VkSampleCountFlagBits Samples(unsigned samples) {
    switch (samples) {
        case 1: return VK_SAMPLE_COUNT_1_BIT; case 2: return VK_SAMPLE_COUNT_2_BIT;
        case 4: return VK_SAMPLE_COUNT_4_BIT; case 8: return VK_SAMPLE_COUNT_8_BIT;
        case 16: return VK_SAMPLE_COUNT_16_BIT; case 32: return VK_SAMPLE_COUNT_32_BIT;
        case 64: return VK_SAMPLE_COUNT_64_BIT; default: return static_cast<VkSampleCountFlagBits>(0);
    }
}
VkPrimitiveTopology Topology(Primitive primitive) {
    switch (primitive) {
        case Primitive::Points: return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
        case Primitive::Lines: return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        case Primitive::LineStrip: return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
        case Primitive::Triangles: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        case Primitive::TriangleStrip: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        case Primitive::TriangleFan: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
    }
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
}
VkCompareOp ApiCompare(gpu::Compare value) { return static_cast<VkCompareOp>(value); }
VkStencilOp ApiStencil(StencilOperation value) {
    static constexpr VkStencilOp modes[] = {VK_STENCIL_OP_KEEP,VK_STENCIL_OP_ZERO,VK_STENCIL_OP_REPLACE,VK_STENCIL_OP_INCREMENT_AND_CLAMP,VK_STENCIL_OP_DECREMENT_AND_CLAMP,VK_STENCIL_OP_INVERT,VK_STENCIL_OP_INCREMENT_AND_WRAP,VK_STENCIL_OP_DECREMENT_AND_WRAP};
    return modes[static_cast<unsigned>(value)];
}
VkBlendFactor ApiBlend(BlendFactor value) {
    static constexpr VkBlendFactor modes[] = {VK_BLEND_FACTOR_ZERO,VK_BLEND_FACTOR_ONE,VK_BLEND_FACTOR_SRC_COLOR,VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,VK_BLEND_FACTOR_SRC_ALPHA,VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,VK_BLEND_FACTOR_DST_ALPHA,VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA,VK_BLEND_FACTOR_DST_COLOR,VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR,VK_BLEND_FACTOR_SRC_ALPHA_SATURATE,VK_BLEND_FACTOR_CONSTANT_COLOR,VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR};
    return modes[static_cast<unsigned>(value)];
}
VkBlendOp ApiBlendOperation(gpu::BlendOperation value) { return static_cast<VkBlendOp>(value); }
VkSamplerAddressMode ApiAddress(AddressMode value) {
    static constexpr VkSamplerAddressMode modes[] = {VK_SAMPLER_ADDRESS_MODE_REPEAT,VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT,VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER};
    return modes[static_cast<unsigned>(value)];
}

struct Allocation {
    std::shared_ptr<Runtime> owner;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
    std::size_t size = 0;
    VkDeviceSize memorySize = 0;
    bool uniform = false;
    ~Allocation() {
        if (buffer && uniform) {
            ++owner->descriptorResourceEpoch;
            ++owner->uniformAllocationEpoch;
        }
        if (mapped) owner->vk.UnmapMemory(owner->device,memory);
        if (buffer) owner->vk.DestroyBuffer(owner->device,buffer,nullptr);
        if (memory) owner->FreeMemory(memory,memorySize,false);
    }
};
std::unique_ptr<Allocation> AllocateBuffer(std::shared_ptr<Runtime> owner, std::size_t size, VkBufferUsageFlags usage,
                                           VkDeviceSize maximumMemory=std::numeric_limits<VkDeviceSize>::max(),bool preferLocal=false,bool preferCached=false) {
    if (!size) return {};
    auto result = std::make_unique<Allocation>(); result->owner=owner; result->size=size;
    result->uniform=(usage&VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT)!=0;
    VkBufferCreateInfo create{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    create.size=size; create.usage=usage; create.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
    if (!Result(owner->vk.CreateBuffer(owner->device,&create,nullptr,&result->buffer),"create buffer")) return {};
    VkMemoryRequirements requirements{}; owner->vk.GetBufferMemoryRequirements(owner->device,result->buffer,&requirements);
    result->memorySize=requirements.size;
    if(requirements.size>maximumMemory)return {};
    constexpr auto hostFlags=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    const unsigned fallback=owner->Memory(requirements.memoryTypeBits,hostFlags);
    unsigned type=preferCached?owner->Memory(requirements.memoryTypeBits,hostFlags|VK_MEMORY_PROPERTY_HOST_CACHED_BIT):
        preferLocal?owner->Memory(requirements.memoryTypeBits,hostFlags|VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT):fallback;
    if(type==~0u)type=fallback;
    if (type==~0u) { Message("No coherent host-visible buffer memory"); return {}; }
    VkMemoryAllocateInfo allocate{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; allocate.allocationSize=requirements.size; allocate.memoryTypeIndex=type;
    auto allocated=owner->AllocateMemory(allocate,&result->memory,false);
    // Preferred static/readback memory may fall back to ordinary coherent
    // host-visible memory without changing the dynamic upload policy.
    if(allocated!=VK_SUCCESS && (preferLocal || preferCached) && fallback!=~0u && fallback!=type) {
        allocate.memoryTypeIndex=fallback;
        allocated=owner->AllocateMemory(allocate,&result->memory,false);
    }
    if (!Result(allocated,"allocate buffer memory") ||
        !Result(owner->vk.BindBufferMemory(owner->device,result->buffer,result->memory,0),"bind buffer memory") ||
        !Result(owner->vk.MapMemory(owner->device,result->memory,0,size,0,&result->mapped),"map buffer")) return {};
    auto& logged=preferLocal?owner->loggedStaticMemoryTypes:owner->loggedBufferMemoryTypes;
    const auto selected=allocate.memoryTypeIndex;
    if(!(logged&(1u<<selected))) {
        logged|=1u<<selected;
        ::nfs::LogInfo("Vulkan %s buffer placement: type=%u heap=%u flags=0x%x",
            preferCached?"readback":preferLocal?"static geometry":"upload",selected,owner->memory.memoryTypes[selected].heapIndex,
            owner->memory.memoryTypes[selected].propertyFlags);
    }
    return result;
}
struct BufferSlice {
    Allocation* allocation=nullptr;
    VkDeviceSize offset=0;
};
struct FrameArena {
    struct Block {
        std::unique_ptr<Allocation> allocation;
        std::size_t used=0;
    };
    std::vector<Block> blocks;
    std::size_t current=0;
};
enum class ImageAccess { Unknown, Read, Write };

class NativeImage final : public Image {
public:
    std::shared_ptr<Runtime> owner;
    VkImage image=VK_NULL_HANDLE;
    VkDeviceMemory memory=VK_NULL_HANDLE;
    VkDeviceSize memorySize=0,memoryOffset=0;
    unsigned memoryBlock=~0u;
    VkImageView sampled=VK_NULL_HANDLE, sampledSrgb=VK_NULL_HANDLE;
    VkFormat format;
    bool external=false;
    std::uint64_t ownedSerial=0,ownedWriteRevision=0;
    // Conservative full-subresource D24S8 content witness; never inferred from access flags.
    bool depthOneStencilZero=false;
    ImageAccess access=ImageAccess::Unknown;
    VkPipelineStageFlags accessStages=VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    VkAccessFlags accessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
    std::map<std::array<unsigned,3>,VkImageView> surfaces;
    NativeImage(std::shared_ptr<Runtime> owner,const ImageDesc& desc) : Image(desc),owner(std::move(owner)),format(Describe(desc.format).format) { this->owner->images.insert(this);
        ++this->owner->resourceEpoch;++this->owner->imageEpoch; }
    ~NativeImage() override {
        owner->Drain(); owner->images.erase(this);
        ++owner->resourceEpoch;
        ++owner->imageEpoch;
        ++owner->descriptorResourceEpoch;
        for (const auto& entry:surfaces) owner->vk.DestroyImageView(owner->device,entry.second,nullptr);
        if (sampledSrgb) owner->vk.DestroyImageView(owner->device,sampledSrgb,nullptr);
        if (sampled) owner->vk.DestroyImageView(owner->device,sampled,nullptr);
        if (image && !external) owner->vk.DestroyImage(owner->device,image,nullptr);
        if (memory) owner->ReleaseImageMemory(memory,memoryOffset,memorySize,memoryBlock);
    }
    VkImageView View(unsigned level,unsigned layer,bool srgb) {
        if(desc.depth>1)return VK_NULL_HANDLE;
        const std::array<unsigned,3> key{level,layer,srgb?1u:0u};
        if (auto found=surfaces.find(key);found!=surfaces.end()) return found->second;
        const auto viewFormat=srgb?Srgb(format):format;
        if (!viewFormat) return VK_NULL_HANDLE;
        VkImageViewCreateInfo create{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        create.image=image; create.viewType=VK_IMAGE_VIEW_TYPE_2D; create.format=viewFormat;
        create.subresourceRange={Describe(desc.format).aspect,level,1,layer,1};
        VkImageView view=VK_NULL_HANDLE;
        if (!Result(owner->vk.CreateImageView(owner->device,&create,nullptr,&view),"surface view")) return VK_NULL_HANDLE;
        surfaces.emplace(key,view); return view;
    }
    VkImageView SampleView(bool srgb) {
        auto& view=srgb?sampledSrgb:sampled;
        if (view) return view;
        VkImageViewCreateInfo create{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        create.image=image; create.viewType=desc.depth>1?VK_IMAGE_VIEW_TYPE_3D:desc.layers==6?VK_IMAGE_VIEW_TYPE_CUBE:VK_IMAGE_VIEW_TYPE_2D;
        create.format=srgb?Srgb(format):format;
        if (!create.format) return VK_NULL_HANDLE;
        auto aspect=Describe(desc.format).aspect;
        if (aspect & VK_IMAGE_ASPECT_DEPTH_BIT) aspect=VK_IMAGE_ASPECT_DEPTH_BIT;
        create.subresourceRange={aspect,0,desc.levels,0,desc.layers};
        if (desc.format==Format::A8) create.components={VK_COMPONENT_SWIZZLE_ONE,VK_COMPONENT_SWIZZLE_ONE,VK_COMPONENT_SWIZZLE_ONE,VK_COMPONENT_SWIZZLE_R};
        if(desc.opaqueAlpha)create.components.a=VK_COMPONENT_SWIZZLE_ONE;
        if (desc.format==Format::L8) create.components={VK_COMPONENT_SWIZZLE_R,VK_COMPONENT_SWIZZLE_R,VK_COMPONENT_SWIZZLE_R,VK_COMPONENT_SWIZZLE_ONE};
        if (!Result(owner->vk.CreateImageView(owner->device,&create,nullptr,&view),"sampled image view")) return VK_NULL_HANDLE;
        return view;
    }
};
class NativeBuffer final : public Buffer {
public:
    std::shared_ptr<Runtime> owner;
    std::vector<std::byte> bytes;
    std::uint64_t serial,version=0;
    struct RecentSnapshot {std::uint64_t epoch=0,version=0;BufferSlice slice;std::size_t coveredBytes=0;};
    RecentSnapshot recentSnapshot;
    RecentSnapshot readyNativeSnapshot;
    struct Change { std::uint64_t version=0;std::size_t first=0,last=0; };
    std::array<Change,8> changes{};
    void Changed(std::size_t first,std::size_t count) {
        ++version;
        changes[version%changes.size()]={version,first,first+count};
    }
    bool ChangesSince(std::uint64_t previous,std::size_t& first,std::size_t& last) const {
        if(previous>=version || version-previous>changes.size())return false;
        first=size;last=0;
        for(std::uint64_t step=1;step<=version-previous;++step) {
            const auto current=previous+step;
            const auto& change=changes[current%changes.size()];
            if(change.version!=current)return false;
            if(change.first!=change.last) {
                first=std::min(first,change.first);last=std::max(last,change.last);
            }
        }
        return first<last;
    }
    std::uint64_t completedVersion=std::numeric_limits<std::uint64_t>::max();
    bool completionQueued=true;
    NativeBuffer(std::shared_ptr<Runtime> owner,std::size_t size,std::uint64_t serial) : Buffer(size),owner(std::move(owner)),bytes(size),serial(serial) {
        this->owner->buffers.insert(this);this->owner->buffersBySerial.emplace(serial,this);
        ++this->owner->resourceEpoch;
        ++this->owner->bufferEpoch;
        this->owner->completionDirtyBuffers.push_back(serial);
    }
    ~NativeBuffer() override { owner->buffersBySerial.erase(serial);owner->buffers.erase(this);++owner->resourceEpoch;++owner->bufferEpoch; }
};
bool VertexIndexIndependentInstruction(unsigned op,std::span<const std::uint32_t> instruction) {
    if(op==71) {
        if(instruction.size()<3)return false;
        if(instruction[2]==11)return instruction.size()==4 && instruction[3]!=42;
    }
    if(op==72) {
        if(instruction.size()<4)return false;
        if(instruction[3]==11)return instruction.size()==5 && instruction[4]!=42;
    }
    // Unsupported decoration transports cannot certify the original input.
    return !(op>=73 && op<=75) && op!=332 && op!=5632 && op!=5633;
}
class NativeShader final : public Shader {
public:
    bool particleAlpha0VertexInput=false,particleAlpha0FragmentInput=false;
    bool instanceInvariant=true;
    bool objectShader=false;
    bool objectZeroCopy=false;
    bool vertexIndexIndependent=true;
    unsigned objectBytes=64;
    bool vertexFloatsDeclared=false;
    // Capture-only facts from the existing reflection/selector pass.
    unsigned inputUniformBytes=0,inputObjectStride=0,firstNonInvariantOp=0,firstNonInvariantDetail=0;
    std::shared_ptr<Runtime> owner;
    VkShaderModule module=VK_NULL_HANDLE;
    std::uint64_t serial;
    std::uint64_t contentHash=0;
    std::array<bool,32> sampled{},cube{},volume{};
    std::uint32_t sampledMask=0,cubeMask=0,volumeMask=0;
    unsigned uniformBytes=4096;
    NativeShader(std::shared_ptr<Runtime> owner,Stage stage,std::uint64_t serial) : Shader(stage),owner(std::move(owner)),serial(serial) { this->owner->shaders.insert(this);++this->owner->resourceEpoch;++this->owner->shaderEpoch; }
    ~NativeShader() override { owner->shaders.erase(this);++owner->resourceEpoch;++owner->shaderEpoch; if(module)owner->vk.DestroyShaderModule(owner->device,module,nullptr); }
};

class VulkanDevice;
class VulkanOcclusionQuery final : public OcclusionQuery {
    friend class VulkanDevice;
    VulkanDevice* device;
    std::shared_ptr<Runtime> owner;
    VkQueryPool pool=VK_NULL_HANDLE;
    std::uint64_t epoch=0;
    bool active=false,begun=false,issued=false;
public:
    VulkanOcclusionQuery(VulkanDevice* d,std::shared_ptr<Runtime> r):device(d),owner(std::move(r)) {}
    ~VulkanOcclusionQuery() override;
    bool Begin() override;
    bool End() override;
    int Result(unsigned& samples) override;
};
class VulkanDevice final : public Device {
    friend class VulkanOcclusionQuery;
    bool occlusionActive_=false;
    VulkanOcclusionQuery* occlusionQuery_=nullptr;
    std::uint64_t nextCommandEpoch_=0,commandEpoch_=0,fenceEpoch_=0,completedCommandEpoch_=0;
    std::uint64_t preparationRevision_=0,preparedRevision_=~std::uint64_t(0),preparedResourceEpoch_=0;
    std::uint64_t sampledImageEpoch_=0,snapshotEpoch_=1;
    Primitive preparedPrimitive_=Primitive::Triangles;
    std::shared_ptr<Runtime> runtime_=std::make_shared<Runtime>();
    static constexpr std::size_t readbackCacheBytes_=64u*1024;
    std::unique_ptr<Allocation> readbackCache_,transientReadback_;
    std::string name_="Vulkan 1.3 (native)";
    VkSwapchainKHR swapchain_=VK_NULL_HANDLE;
    bool presentationFinished_=false;
    void FinishPresentation();
    void ReleaseSwapchain() {
        if(swapchain_ && runtime_->device && Vk().DestroySwapchainKHR)
            Vk().DestroySwapchainKHR(runtime_->device,swapchain_,nullptr);
        swapchain_=VK_NULL_HANDLE;
        swapImages_.clear();swapInitialized_.clear();
    }
    VkFormat swapFormat_=VK_FORMAT_UNDEFINED;
    Extent swapSize_{};
    bool presentationVsync_=true,swapchainNeedsRecreation_=false;
    std::vector<VkImage> swapImages_;
    std::vector<bool> swapInitialized_;
    std::unique_ptr<NativeImage> backBuffer_,white_,whiteCube_,whiteVolume_;
    Surface colour_{},depth_{},auxiliaryColour_{};
    struct DeferredClear {
        Surface colourTarget,depthTarget;
        unsigned flags,colour,stencil,srgb;
        float depth;
        std::vector<Rect> rectangles;
    };
    std::vector<DeferredClear> deferredClears_;
    VkCommandPool commandPool_=VK_NULL_HANDLE;
    VkCommandBuffer command_=VK_NULL_HANDLE;
    VkPipeline boundPipeline_=VK_NULL_HANDLE;
    std::array<VkBuffer,16> boundVertexBuffers_{};
    std::array<VkDeviceSize,16> boundVertexOffsets_{};
    VkBuffer boundIndexBuffer_=VK_NULL_HANDLE;
    VkDeviceSize boundIndexOffset_=0;
    VkIndexType boundIndexType_=VK_INDEX_TYPE_UINT16;
    std::array<std::uint32_t,6> boundViewportBits_{};
#if defined(__x86_64__)
    NativeFpMode boundViewportControl_{};
#else
    unsigned short boundViewportControl_=0;
#endif
    VkRect2D boundScissor_{};
    bool boundViewportValid_=false,boundScissorValid_=false;
    VkFence fence_=VK_NULL_HANDLE;
    VkSemaphore available_=VK_NULL_HANDLE;
    std::vector<VkSemaphore> finished_;
    VkDescriptorSetLayout descriptorLayout_=VK_NULL_HANDLE;
    VkDescriptorSetLayout uniformDescriptorLayout_=VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout_=VK_NULL_HANDLE;
    static constexpr unsigned setsPerPool_=128;
    struct DescriptorBatch {
        VkDescriptorPool pool=VK_NULL_HANDLE;
        std::array<VkDescriptorSet,setsPerPool_> sets{};
    };
    std::vector<DescriptorBatch> descriptorPools_;
    unsigned descriptorPoolIndex_=0,descriptorSetIndex_=0;
    VkDescriptorSet lastDescriptor_=VK_NULL_HANDLE,boundDescriptor_=VK_NULL_HANDLE;
    std::array<VkDescriptorBufferInfo,3> lastDescriptorBuffers_{};
    std::array<VkDescriptorImageInfo,32> lastDescriptorImages_{};
    std::uint32_t lastDescriptorMask_=0;
    bool descriptorBindingsDirty_=true;
    std::array<std::uint32_t,3> descriptorShaderRequirements_{};
    std::array<std::uint32_t,3> dynamicOffsets_{},boundDynamicOffsets_{};
    DescriptorCache descriptorCache_;
    DescriptorCache uniformDescriptorCache_;
    std::vector<DescriptorBatch> uniformDescriptorPools_;
    unsigned uniformDescriptorPoolIndex_=0,uniformDescriptorSetIndex_=0;
    VkDescriptorSet uniformDescriptor_=VK_NULL_HANDLE,boundUniformDescriptor_=VK_NULL_HANDLE;
    std::uint64_t descriptorResourceEpoch_=0;
    std::vector<std::uint64_t> descriptorKey_;
    FrameArena snapshotArena_,uniformArena_,imageUploadArena_;
    FrameArena vertexUniformArena_;
    FrameArena indirectArena_;
    struct DrawRecordingPool {
        VkCommandPool pool=VK_NULL_HANDLE;
        std::vector<VkCommandBuffer> commands;
        unsigned used=0;
    };
    std::array<DrawRecordingPool,platform::kMaxComputeParticipants> drawRecordingPools_;
    std::vector<detail::VulkanPreparedDraw> preparedDraws_;
    static constexpr unsigned kDrawBatchLimit = 1024;
    static constexpr unsigned kDrawStreamTailBlock = 64;
    std::array<std::unique_ptr<detail::VulkanDrawStreamTail[]>,
        (kDrawBatchLimit+kDrawStreamTailBlock-1)/kDrawStreamTailBlock> drawStreamTailBlocks_{};
    unsigned drawStreamTailsUsed_ = 0;
    std::vector<detail::VulkanDrawGroup> drawGroups_;
    std::array<VkFormat,2> renderingColourFormats_{};
    VkFormat renderingDepthFormat_=VK_FORMAT_UNDEFINED;
    VkSampleCountFlagBits renderingSamples_=VK_SAMPLE_COUNT_1_BIT;
    bool secondaryRendering_=false;
    // Draw scopes are logical until their first flush; clears begin at once.
    bool renderingBegun_=false;
    VkRenderingInfo drawRenderingInfo_{};
    std::array<VkRenderingAttachmentInfo,2> drawColourAttachments_{};
    VkRenderingAttachmentInfo drawDepthAttachment_{};
    std::array<BufferSlice,3> cachedUniforms_{};
    std::array<unsigned,3> cachedUniformLengths_{};
    std::array<std::uint64_t,2> constantVersions_{},cachedConstantVersions_{};
    std::array<std::byte,8256> cachedUniformBytes_{};
    using PerfClock = std::chrono::steady_clock;
    struct PerfTimer {
        double& milliseconds;
        double* intervalMilliseconds=nullptr;
        std::uint64_t* intervalNanoseconds=nullptr;
        PerfClock::time_point* endedAt=nullptr;
        PerfClock::time_point started=PerfClock::now();
        ~PerfTimer() {
            const auto ended=PerfClock::now();
            const double elapsed=std::chrono::duration<double,std::milli>(ended-started).count();
            milliseconds+=elapsed;
            if(intervalMilliseconds)*intervalMilliseconds+=elapsed;
            if(intervalNanoseconds)*intervalNanoseconds+=std::chrono::duration_cast<std::chrono::nanoseconds>(ended-started).count();
            if(endedAt)*endedAt=ended;
        }
    };
    // One allocation before rendering, no raw-log I/O until destruction. Stop
    // rather than wrap so an overflow cannot silently replace the chosen route.
    struct PresentSample {
        perf::FrameContext context;
        std::uint64_t sequence,steadyNs,intervalNs,waitNs,acquireNs,presentNs;
        std::int32_t result;
        std::uint32_t intervalValid;
    };
    static_assert(sizeof(PresentSample)==80);
    static constexpr unsigned presentSampleCapacity_=262144;
    // Capture-disabled frames have no context; their ordinal supplies the
    // sequence and interval-valid flag. Retain every timing without conversion.
    struct OrdinaryPresentTimes {
        std::uint64_t steadyNs,intervalNs,waitNs,acquireNs,presentNs;
    };
    struct OrdinaryPresentStorage {
        OrdinaryPresentTimes times[presentSampleCapacity_];
        std::int32_t results[presentSampleCapacity_];
    };
    static_assert(sizeof(OrdinaryPresentTimes)==40);
    static_assert(sizeof(OrdinaryPresentStorage)==44ull*presentSampleCapacity_);
    std::unique_ptr<PresentSample[]> presentSamples_;
    std::unique_ptr<OrdinaryPresentStorage> ordinaryPresentSamples_;
    unsigned presentSampleCount_=0;
    std::uint64_t presentSampleDevice_=0,presentSampleSequence_=0,presentSampleDropped_=0;
    std::uint64_t presentWaitNs_=0,presentAcquireNs_=0,presentPresentNs_=0;
    PerfClock::time_point previousSamplePresent_{};
    // Keep individual slow attempts, including failures before recreation.
    // The preceding successful Present is known; a later success is not assumed.
    struct SlowAcquireSample {
        std::uint64_t generation,previousPresentSequence,startNs,endNs;
        std::int32_t result;
        std::uint32_t imageIndex,imageIndexValid;
    };
    static constexpr unsigned slowAcquireCapacity_=64;
    static constexpr std::uint64_t slowAcquireThresholdNs_=40000000;
    std::array<SlowAcquireSample,slowAcquireCapacity_> slowAcquireSamples_{};
    unsigned slowAcquireCount_=0;
    std::uint64_t slowAcquireDropped_=0;
    void RecordSlowAcquire(VkResult result,unsigned imageIndex,PerfClock::time_point started,PerfClock::time_point ended) {
        const auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(ended-started).count();
        if(elapsed<=static_cast<std::int64_t>(slowAcquireThresholdNs_))return;
        if(slowAcquireCount_==slowAcquireCapacity_) {++slowAcquireDropped_;return;}
        auto& sample=slowAcquireSamples_[slowAcquireCount_++];
        sample.generation=swapchainGeneration_;sample.previousPresentSequence=presentSampleSequence_;
        sample.startNs=std::chrono::duration_cast<std::chrono::nanoseconds>(started.time_since_epoch()).count();
        sample.endNs=std::chrono::duration_cast<std::chrono::nanoseconds>(ended.time_since_epoch()).count();
        sample.result=static_cast<std::int32_t>(result);
        sample.imageIndexValid=result==VK_SUCCESS || result==VK_SUBOPTIMAL_KHR;
        sample.imageIndex=sample.imageIndexValid?imageIndex:0;
    }
    bool CollectPresentTiming() const {return (presentSamples_ || ordinaryPresentSamples_) && presentSampleCount_<presentSampleCapacity_;}
    void RecordPresentSample(VkResult result,PerfClock::time_point ended) {
        if(!presentSamples_ && !ordinaryPresentSamples_)return;
        ++presentSampleSequence_;
        if(presentSampleCount_==presentSampleCapacity_) {++presentSampleDropped_;return;}
        if(ordinaryPresentSamples_) {
            auto& sample=ordinaryPresentSamples_->times[presentSampleCount_];
            sample.steadyNs=std::chrono::duration_cast<std::chrono::nanoseconds>(ended.time_since_epoch()).count();
            sample.intervalNs=presentSampleCount_
                ?std::chrono::duration_cast<std::chrono::nanoseconds>(ended-previousSamplePresent_).count():0;
            sample.waitNs=presentWaitNs_;sample.acquireNs=presentAcquireNs_;sample.presentNs=presentPresentNs_;
            ordinaryPresentSamples_->results[presentSampleCount_]=static_cast<std::int32_t>(result);
            previousSamplePresent_=ended;++presentSampleCount_;
            presentWaitNs_=presentAcquireNs_=presentPresentNs_=0;
            return;
        }
        auto context=perf::CurrentFrame();
        if(!context.frame) {
            // Profile zero is PC, not an unknown sentinel. Do not invent a
            // frame or attribute a transition to the configured profile.
            context={};context.profile=context.flowState=std::numeric_limits<std::uint32_t>::max();
        }
        auto& sample=presentSamples_[presentSampleCount_];
        sample.context=context;sample.sequence=presentSampleSequence_;
        sample.steadyNs=std::chrono::duration_cast<std::chrono::nanoseconds>(ended.time_since_epoch()).count();
        sample.intervalValid=presentSampleCount_!=0;
        sample.intervalNs=sample.intervalValid
            ?std::chrono::duration_cast<std::chrono::nanoseconds>(ended-previousSamplePresent_).count():0;
        sample.waitNs=presentWaitNs_;sample.acquireNs=presentAcquireNs_;sample.presentNs=presentPresentNs_;
        sample.result=static_cast<std::int32_t>(result);
        previousSamplePresent_=ended;++presentSampleCount_;
        // Unsuccessful/recreate attempts stay inside the next successful
        // interval. The first sample has no valid preceding interval.
        presentWaitNs_=presentAcquireNs_=presentPresentNs_=0;
    }
    PresentSample ReadPresentSample(unsigned index) const {
        if(presentSamples_)return presentSamples_[index];
        const auto& stored=ordinaryPresentSamples_->times[index];
        PresentSample sample{};
        sample.context.profile=sample.context.flowState=std::numeric_limits<std::uint32_t>::max();
        sample.sequence=static_cast<std::uint64_t>(index)+1;
        sample.steadyNs=stored.steadyNs;sample.intervalNs=stored.intervalNs;
        sample.waitNs=stored.waitNs;sample.acquireNs=stored.acquireNs;sample.presentNs=stored.presentNs;
        sample.result=ordinaryPresentSamples_->results[index];sample.intervalValid=index!=0;
        return sample;
    }
    void FlushPresentSamples() {
        if(!presentSamples_ && !ordinaryPresentSamples_)return;
        const auto started=PerfClock::now();
        ::nfs::LogInfo("PERF_PRESENT_DUMP_BEGIN v=1 device=%llu stored=%u dropped=%llu successful=%llu first_seq=%llu last_seq=%llu first_steady_ns=%llu last_steady_ns=%llu",
            static_cast<unsigned long long>(presentSampleDevice_),presentSampleCount_,
            static_cast<unsigned long long>(presentSampleDropped_),static_cast<unsigned long long>(presentSampleSequence_),
            static_cast<unsigned long long>(presentSampleCount_?ReadPresentSample(0).sequence:0),
            static_cast<unsigned long long>(presentSampleCount_?ReadPresentSample(presentSampleCount_-1).sequence:0),
            static_cast<unsigned long long>(presentSampleCount_?ReadPresentSample(0).steadyNs:0),
            static_cast<unsigned long long>(presentSampleCount_?ReadPresentSample(presentSampleCount_-1).steadyNs:0));
        for(unsigned i=0;i<presentSampleCount_;++i) {
            const auto s=ReadPresentSample(i);
            ::nfs::LogInfo("PERF_PRESENT v=1 device=%llu seq=%llu steady_ns=%llu interval_valid=%u interval_ns=%llu wait_ns=%llu acquire_ns=%llu present_ns=%llu result=%d context_valid=%u frame=%llu stamp=%u requested_profile=%u flow=%u",
                static_cast<unsigned long long>(presentSampleDevice_),static_cast<unsigned long long>(s.sequence),
                static_cast<unsigned long long>(s.steadyNs),s.intervalValid,static_cast<unsigned long long>(s.intervalNs),
                static_cast<unsigned long long>(s.waitNs),static_cast<unsigned long long>(s.acquireNs),
                static_cast<unsigned long long>(s.presentNs),s.result,s.context.frame?1u:0u,
                static_cast<unsigned long long>(s.context.frame),s.context.renderStamp,s.context.profile,s.context.flowState);
        }
        ::nfs::LogInfo("PERF_ACQUIRE_SLOW_DUMP_BEGIN v=1 device=%llu stored=%u dropped=%llu capacity=%u threshold_ns=%llu threshold_exclusive=1 clock=steady",
            static_cast<unsigned long long>(presentSampleDevice_),slowAcquireCount_,
            static_cast<unsigned long long>(slowAcquireDropped_),slowAcquireCapacity_,
            static_cast<unsigned long long>(slowAcquireThresholdNs_));
        for(unsigned i=0;i<slowAcquireCount_;++i) {
            const auto& s=slowAcquireSamples_[i];
            char imageIndex[48]{};
            if(s.imageIndexValid)std::snprintf(imageIndex,sizeof(imageIndex)," image_index=%u",s.imageIndex);
            ::nfs::LogInfo("PERF_ACQUIRE_SLOW v=1 device=%llu generation=%llu previous_successful_seq=%llu steady_start_ns=%llu steady_end_ns=%llu result=%d image_index_valid=%u%s",
                static_cast<unsigned long long>(presentSampleDevice_),static_cast<unsigned long long>(s.generation),
                static_cast<unsigned long long>(s.previousPresentSequence),static_cast<unsigned long long>(s.startNs),
                static_cast<unsigned long long>(s.endNs),s.result,s.imageIndexValid,imageIndex);
        }
        ::nfs::LogInfo("PERF_ACQUIRE_SLOW_DUMP_END v=1 device=%llu rows=%u complete=1",
            static_cast<unsigned long long>(presentSampleDevice_),slowAcquireCount_);
        const auto dumpNs=std::chrono::duration_cast<std::chrono::nanoseconds>(PerfClock::now()-started).count();
        ::nfs::LogInfo("PERF_PRESENT_DUMP_END v=1 device=%llu rows=%u dump_ns=%llu complete=1 (shutdown only; dump time excludes this line; crash loses undumped samples)",
            static_cast<unsigned long long>(presentSampleDevice_),presentSampleCount_,static_cast<unsigned long long>(dumpNs));
        presentSamples_.reset();ordinaryPresentSamples_.reset();
    }
    bool captureEnabled_=false;
    bool objectCapacityWitnessReported_=false;
    bool capturePresentWait_=false;
    std::uint64_t nextPresentId_=0,lastQueuedPresentId_=0;
    std::uint64_t swapchainGeneration_=0;
    perf::FrameContext captureFrame_{};
    perf::Pass capturePass_=perf::Pass::Unknown;
    enum class GpuRangeKind : unsigned { Submission, Rendering, Readback, Present, Count };
    static constexpr unsigned queryCount_=256,rangeCount_=queryCount_/2;
    static constexpr unsigned passCount_=static_cast<unsigned>(perf::Pass::Present)+1;
    struct GpuRange {
        perf::FrameContext frame{};
        perf::Pass pass=perf::Pass::Unknown;
        GpuRangeKind kind=GpuRangeKind::Submission;
        unsigned targetWidth=0,targetHeight=0,targetSamples=0;
        bool tagged=false,mixed=false,closed=false;
    };
    struct ShaderRangeUse {
        struct Pair {std::uint64_t vertex=0,fragment=0,draws=0;};
        std::array<Pair,8> pairs{};
        std::uint64_t draws=0,overflow=0;
        unsigned used=0;
        bool saturated=false;
    };
    struct ShaderRangeCapture {std::array<ShaderRangeUse,rangeCount_> ranges{};};
    struct TextureSubresourceCapture {
        unsigned level=0,layer=0,width=0,height=0,pitch=0,rows=0,bytes=0;
        bool complete=false;
        std::unique_ptr<std::byte[]> data;
    };
    struct TextureSlotCapture {
        NativeImage* image=nullptr; // Identity only after capture; never dereferenced by the dump.
        VkImage handle=VK_NULL_HANDLE;
        VkImageView view=VK_NULL_HANDLE;
        VkSampler sampler=VK_NULL_HANDLE;
        ImageDesc description{};
        SamplerDesc requested{};
        std::unique_ptr<TextureSubresourceCapture[]> subresources;
        unsigned count=0;
        bool complete=false,descriptorMatched=false;
    };
    struct TextureDrawCapture {
        perf::FrameContext frame{};
        std::uint64_t vertex=0,fragment=0,vertexHash=0,fragmentHash=0;
        unsigned first=0,count=0;
        int base=0;
        bool indexed=false,finished=false,complete=false;
        std::array<TextureSlotCapture,3> slots;
        std::size_t bytes=0;
        // 0=pending, 1=complete, 2=unsupported/alias, 3=limit, 4=allocation,
        // 5=readback, 6=post-Prepare identity mismatch, 7=draw did not reach QueueDraw.
        unsigned status=0;
    };
    struct TextureCapture {
        static constexpr std::size_t drawLimit=4u*1024*1024,totalLimit=16u*1024*1024;
        std::array<std::unique_ptr<TextureDrawCapture>,16> draws;
        std::size_t bytes=0;
        std::size_t drawBudget=0,totalBudget=0;
        unsigned used=0,pending=~0u;
    };
    struct ShaderDictionary {
        struct Entry {std::uint64_t serial=0;Stage stage=Stage::Vertex;};
        static constexpr unsigned entryLimit=512;
        static constexpr std::size_t byteLimit=16u*1024*1024;
        std::array<Entry,entryLimit> entries{};
        std::uint64_t device=0;
        std::size_t bytes=0;
        unsigned used=0;
        bool overflowReported=false,identityValid=true;
        std::unique_ptr<TextureCapture> textureCapture;
        // Debugger writes both reserved GPU budgets, then arms while all threads stop.
        volatile unsigned textureCaptureDrawBudget=0,textureCaptureTotalBudget=0;
        volatile bool textureCaptureArmed=false;
        bool Contains(std::uint64_t serial,Stage stage) const {
            if(!identityValid)return false;
            const auto end=entries.begin()+used;
            const auto found=std::lower_bound(entries.begin(),end,serial,
                [](const Entry& entry,std::uint64_t value){return entry.serial<value;});
            return found!=end && found->serial==serial && found->stage==stage;
        }
    };
    std::unique_ptr<ShaderDictionary> shaderDictionary_;
    static void CaptureIncrement(std::uint64_t& value,bool& saturated) {
        if(value==std::numeric_limits<std::uint64_t>::max())saturated=true;
        else ++value;
    }
    void CaptureShader(const NativeShader& shader,std::span<const std::uint32_t> input,
                       std::span<const std::uint32_t> code,unsigned inputUniformBytes) {
        if(!captureEnabled_ || !shaderDictionary_)return;
        auto& dictionary=*shaderDictionary_;
        if(!dictionary.identityValid)return;
        if(!shader.serial || (dictionary.used && shader.serial<=dictionary.entries[dictionary.used-1].serial)) {
            dictionary.identityValid=false;
            ::nfs::LogInfo("PERF_GPU_SHADER_ID_INVALID v=1 device=%llu serial=%llu (dictionary identity no longer admissible)",
                static_cast<unsigned long long>(dictionary.device),static_cast<unsigned long long>(shader.serial));
            return;
        }
        const auto remaining=ShaderDictionary::byteLimit-dictionary.bytes;
        if(dictionary.used==dictionary.entries.size() || input.size()>remaining/4 ||
           code.size()>(remaining-input.size()*4)/4) {
            if(!dictionary.overflowReported) {
                dictionary.overflowReported=true;
                ::nfs::LogInfo("PERF_GPU_SHADER_LIMIT v=1 device=%llu entries=%u bytes=%llu (later unmapped serials are unknown)",
                    static_cast<unsigned long long>(dictionary.device),dictionary.used,
                    static_cast<unsigned long long>(dictionary.bytes));
            }
            return;
        }
        ::nfs::LogInfo("PERF_GPU_SHADER v=1 device=%llu serial=%llu stage=%u input_words=%llu module_words=%llu input_uniform=%u module_uniform=%u object=%u",
            static_cast<unsigned long long>(dictionary.device),static_cast<unsigned long long>(shader.serial),
            static_cast<unsigned>(shader.stage),static_cast<unsigned long long>(input.size()),
            static_cast<unsigned long long>(code.size()),inputUniformBytes,shader.uniformBytes,shader.objectShader);
        const auto words=[&](std::span<const std::uint32_t> source,const char* kind) {
            for(std::size_t offset=0;offset<source.size();offset+=64) {
                char text[64*9+1]{};
                const auto count=std::min<std::size_t>(64,source.size()-offset);
                for(std::size_t i=0;i<count;++i)
                    std::snprintf(text+i*9,sizeof(text)-i*9,"%08x ",source[offset+i]);
                ::nfs::LogInfo("PERF_GPU_SHADER_WORDS v=1 device=%llu serial=%llu kind=%s offset=%llu count=%llu words=%s",
                    static_cast<unsigned long long>(dictionary.device),static_cast<unsigned long long>(shader.serial),kind,
                    static_cast<unsigned long long>(offset),static_cast<unsigned long long>(count),text);
            }
        };
        words(input,"input");words(code,"module");
        ::nfs::LogInfo("PERF_GPU_SHADER_DONE v=1 device=%llu serial=%llu",
            static_cast<unsigned long long>(dictionary.device),static_cast<unsigned long long>(shader.serial));
        dictionary.entries[dictionary.used++]={shader.serial,shader.stage};
        dictionary.bytes+=(input.size()+code.size())*4;
    }
    struct GpuQueries {
        VkQueryPool pool=VK_NULL_HANDLE;
        // A completed previous use disambiguates a reused query's stale value.
        bool terminalBaselineKnown=false;
        std::uint64_t terminalBaselineValue=0;
        std::array<GpuRange,rangeCount_> ranges{};
        unsigned used=0;
        unsigned dropped=0;
        int submissionRange=-1,renderingRange=-1;
        bool submitted=false;
        std::uint64_t serial=0;
        perf::FrameContext submittedFrame{};
        perf::FrameContext submittedCaller{};
        perf::FrameContext ownerFirst{},ownerLast{};
        perf::Pass ownerPass=perf::Pass::Unknown;
        bool ownerTagged=false,ownerMixed=false,passMixed=false;
        SyncReason submittedReason=SyncReason::Unknown;
        PerfClock::time_point submittedAt{};
        std::unique_ptr<ShaderRangeCapture> shaderCapture;
        bool shaderCaptureFailed=false;
    } gpuQueries_;
    static constexpr unsigned chunkPrefixLimit_=4,chunkDrawThreshold_=512;
    struct ChunkPrefix {
        VkCommandBuffer command=VK_NULL_HANDLE;
        GpuQueries queries;
    };
    std::array<ChunkPrefix,chunkPrefixLimit_+2> chunkPrefixes_;
    unsigned chunkPrefixCount_=0,chunkDraws_=0;
    struct ReadbackTicket {
        VkFence fence=VK_NULL_HANDLE;
        std::unique_ptr<Allocation> staging;
        void* destination=nullptr;
        unsigned pitch=0,querySlot=0;
        bool pending=false,counted=false,aborted=false;
        PerfClock::time_point started{};
    } readbackTicket_;
    // Split readback destinations are valid only within their originating frame.
    bool RejectOutstandingReadback() {
        if(!readbackTicket_.pending)return false;
        readbackTicket_.destination=nullptr;
        readbackTicket_.aborted=true;
        return true;
    }
    bool FinishReadbackTicket(bool discard);
    void AccountReadbackTicket(bool success) {
        if(!readbackTicket_.counted)return;
        readbackTicket_.counted=false;
        capture_.readbackFailures+=!success;
        capture_.readbackMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-readbackTicket_.started).count();
    }
    struct OwnedExposureReadback {
        VkFence fence=VK_NULL_HANDLE;
        std::unique_ptr<Allocation> staging;
        NativeImage* identity=nullptr;
        VkImage image=VK_NULL_HANDLE;
        std::uint64_t serial=0,revision=0,generation=0,originFrame=0,submission=0;
        bool pending=false,ready=false,aborted=false,counted=false;
        PerfClock::time_point started{};
    } ownedExposure_;
    bool BeginOwnedExposureReadback(Surface surface);
    bool WaitOwnedExposureReadback();
    void DiscardOwnedExposureReadback();
    void AccountOwnedExposure(bool success) {
        if(!ownedExposure_.counted)return;
        ownedExposure_.counted=false;
        capture_.readbackFailures+=!success;
        capture_.readbackMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-ownedExposure_.started).count();
    }
    bool prefixPending_=false;
    bool failedPrefixIdle_=false;
    struct CaptureCounters {
        struct Range {std::uint64_t count=0;double milliseconds=0;};
        struct Sync {std::uint64_t submits=0,waits=0,idles=0;double submitMs=0,waitMs=0,idleMs=0;};
        std::array<std::array<Range,passCount_+1>,static_cast<unsigned>(GpuRangeKind::Count)> ranges{};
        std::array<Sync,static_cast<unsigned>(SyncReason::Count)> sync{};
        std::uint64_t completed=0,unavailable=0,dropped=0,invalid=0,ambiguous=0;
        std::uint64_t readbacks=0,readbackFailures=0,readbackBytes=0;
        double readbackMs=0,readbackAllocateMs=0,readbackRecordMs=0,readbackCopyMs=0;
        std::uint64_t dumps=0,dumpNs=0;
    } capture_;
    struct GpuSummary {
        struct SceneDetail {
            double milliseconds=0;
            perf::FrameContext owner{};
            unsigned ordinal=0,width=0,height=0,samples=0;
            bool tagged=false;
        };
        static constexpr unsigned sceneCapacity=32;
        std::array<SceneDetail,sceneCapacity> sceneDetails{};
        unsigned sceneCount=0,sceneOverflow=0;
        double sceneStoredMs=0,sceneOverflowMs=0;
        perf::FrameContext first{},last{},caller{};
        std::uint64_t serial=0;
        SyncReason reason=SyncReason::Unknown;
        bool tagged=false,ownerMixed=false,passMixed=false,supported=false;
        unsigned expected=0,valid=0,unavailable=0,invalid=0,ambiguous=0,dropped=0;
        VkResult result=VK_SUCCESS;
        std::array<unsigned,static_cast<unsigned>(GpuRangeKind::Count)> counts{};
        std::array<unsigned,passCount_+1> renderingCounts{};
        std::array<double,passCount_+1> renderingMs{};
        double totalMs=0,readbackMs=0,presentMs=0;
        std::unique_ptr<ShaderRangeCapture> shaderCapture;
        bool shaderCaptureFailed=false;
    };
    std::array<GpuSummary,32> gpuSummaries_{};
    unsigned gpuSummaryCount_=0;
    std::uint64_t nextSubmission_=0;
    unsigned waitSamples_=32,readbackSamples_=8,readbackDepth_=0;
    PerfClock::time_point lastWaitSample_{},lastReadbackSample_{};
    static const char* SyncName(SyncReason reason) {
        constexpr std::array names{"unknown","frame_reuse","command_reuse","present",
            "readback_before","readback_after","upload_batch","image_destroy","recreate","shutdown","chunk"};
        return names[static_cast<unsigned>(reason)];
    }
    static const char* PassName(unsigned pass) {
        constexpr std::array names{"unknown","scene","shadow","reflection","rear_view","frontend",
            "luminance","postprocess","transfer","present","mixed"};
        return names[std::min(pass,passCount_)];
    }
    static bool SameFrame(const perf::FrameContext& a,const perf::FrameContext& b) {
        return a.frame==b.frame && a.renderStamp==b.renderStamp && a.profile==b.profile && a.flowState==b.flowState;
    }
    void TagGpuRange(int index) {
        if(index<0)return;
        auto& range=gpuQueries_.ranges[static_cast<unsigned>(index)];
        if(!range.tagged) {range.frame=captureFrame_;range.pass=capturePass_;range.tagged=true;}
        else if(!SameFrame(range.frame,captureFrame_) || range.pass!=capturePass_)range.mixed=true;
    }
    void CaptureWork() {
        if(!captureEnabled_)return;
        if(!gpuQueries_.ownerTagged) {
            gpuQueries_.ownerFirst=captureFrame_;gpuQueries_.ownerPass=capturePass_;
            gpuQueries_.ownerTagged=true;
        } else {
            gpuQueries_.ownerMixed|=!SameFrame(gpuQueries_.ownerFirst,captureFrame_);
            gpuQueries_.passMixed|=gpuQueries_.ownerPass!=capturePass_;
        }
        gpuQueries_.ownerLast=captureFrame_;
        TagGpuRange(gpuQueries_.submissionRange);
        TagGpuRange(gpuQueries_.renderingRange);
    }
    void CaptureShaderDraw() {
        if(!captureEnabled_ || !shaderDictionary_ || capturePass_!=perf::Pass::Scene ||
           gpuQueries_.renderingRange<0 || gpuQueries_.shaderCaptureFailed)return;
        if(!gpuQueries_.shaderCapture) {
            gpuQueries_.shaderCapture.reset(new(std::nothrow) ShaderRangeCapture);
            if(!gpuQueries_.shaderCapture) {gpuQueries_.shaderCaptureFailed=true;return;}
        }
        auto& range=gpuQueries_.shaderCapture->ranges[static_cast<unsigned>(gpuQueries_.renderingRange)];
        CaptureIncrement(range.draws,range.saturated);
        for(unsigned i=0;i<range.used;++i) {
            auto& pair=range.pairs[i];
            if(pair.vertex==vertex_->serial && pair.fragment==fragment_->serial) {
                CaptureIncrement(pair.draws,range.saturated);return;
            }
        }
        if(range.used==range.pairs.size())CaptureIncrement(range.overflow,range.saturated);
        else range.pairs[range.used++]={vertex_->serial,fragment_->serial,1};
    }
    int BeginGpuRange(GpuRangeKind kind) {
        if(!gpuQueries_.pool)return -1;
        if(gpuQueries_.used==rangeCount_) {++capture_.dropped;++gpuQueries_.dropped;return -1;}
        const unsigned index=gpuQueries_.used++;
        auto& range=gpuQueries_.ranges[index];range={};range.kind=kind;
        Vk().CmdWriteTimestamp(command_,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,gpuQueries_.pool,index*2);
        return static_cast<int>(index);
    }
    void EndGpuRange(int index) {
        if(index<0)return;
        Vk().CmdWriteTimestamp(command_,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,gpuQueries_.pool,
                               static_cast<unsigned>(index)*2+1);
        gpuQueries_.ranges[static_cast<unsigned>(index)].closed=true;
    }
    void BeginGpuRecording() {
        if(captureEnabled_) {gpuQueries_.shaderCapture.reset();gpuQueries_.shaderCaptureFailed=false;}
        gpuQueries_.used=0;gpuQueries_.submissionRange=gpuQueries_.renderingRange=-1;
        gpuQueries_.dropped=0;gpuQueries_.ownerFirst=gpuQueries_.ownerLast={};
        gpuQueries_.ownerTagged=gpuQueries_.ownerMixed=gpuQueries_.passMixed=false;
        if(!gpuQueries_.pool)return;
        Vk().CmdResetQueryPool(command_,gpuQueries_.pool,0,queryCount_);
        gpuQueries_.submissionRange=BeginGpuRange(GpuRangeKind::Submission);
    }
    void FlushGpuSummaries(bool tail=false) {
        if(!captureEnabled_ || (!gpuSummaryCount_ && !tail))return;
        const auto started=PerfClock::now();
        const auto first=gpuSummaryCount_?gpuSummaries_[0].serial:0;
        const auto last=gpuSummaryCount_?gpuSummaries_[gpuSummaryCount_-1].serial:0;
        for(unsigned i=0;i<gpuSummaryCount_;++i) {
            const auto& s=gpuSummaries_[i];
            ::nfs::LogInfo("PERF_GPU v=1 submission=%llu reason=%s ctx_first=%llu,%u,%u,%u ctx_last=%llu,%u,%u,%u caller_frame=%llu owner_tagged=%u owner_mixed=%u pass_mixed=%u supported=%u query_result=%d ranges=%u,%u,%u,%u,%u,%u kind_counts=%u,%u,%u,%u gpu_ms=%.9g readback_ms=%.9g present_ms=%.9g",
                static_cast<unsigned long long>(s.serial),SyncName(s.reason),
                static_cast<unsigned long long>(s.first.frame),s.first.renderStamp,s.first.profile,s.first.flowState,
                static_cast<unsigned long long>(s.last.frame),s.last.renderStamp,s.last.profile,s.last.flowState,
                static_cast<unsigned long long>(s.caller.frame),s.tagged,s.ownerMixed,s.passMixed,s.supported,s.result,
                s.expected,s.valid,s.unavailable,s.invalid,s.ambiguous,s.dropped,
                s.counts[0],s.counts[1],s.counts[2],s.counts[3],s.totalMs,s.readbackMs,s.presentMs);
            ::nfs::LogInfo("PERF_GPU_PASSES v=1 submission=%llu rendering_ms=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g rendering_counts=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
                static_cast<unsigned long long>(s.serial),
                s.renderingMs[0],s.renderingMs[1],s.renderingMs[2],s.renderingMs[3],s.renderingMs[4],s.renderingMs[5],
                s.renderingMs[6],s.renderingMs[7],s.renderingMs[8],s.renderingMs[9],s.renderingMs[10],
                s.renderingCounts[0],s.renderingCounts[1],s.renderingCounts[2],s.renderingCounts[3],s.renderingCounts[4],
                s.renderingCounts[5],s.renderingCounts[6],s.renderingCounts[7],s.renderingCounts[8],s.renderingCounts[9],
                s.renderingCounts[10]);
            const auto scene=static_cast<unsigned>(perf::Pass::Scene);
            ::nfs::LogInfo("PERF_GPU_SCENE v=1 submission=%llu reason=%s expected=%u stored=%u overflow=%u aggregate_ms=%.9g stored_ms=%.9g overflow_ms=%.9g",
                static_cast<unsigned long long>(s.serial),SyncName(s.reason),s.renderingCounts[scene],
                s.sceneCount,s.sceneOverflow,s.renderingMs[scene],s.sceneStoredMs,s.sceneOverflowMs);
            for(unsigned j=0;j<s.sceneCount;++j) {
                const auto& detail=s.sceneDetails[j];
                ::nfs::LogInfo("PERF_GPU_SCENE_RANGE v=1 submission=%llu ordinal=%u owner=%llu,%u,%u,%u tagged=%u target=%u,%u,%u gpu_ms=%.9g",
                    static_cast<unsigned long long>(s.serial),detail.ordinal,
                    static_cast<unsigned long long>(detail.owner.frame),detail.owner.renderStamp,detail.owner.profile,detail.owner.flowState,
                    detail.tagged,detail.width,detail.height,detail.samples,detail.milliseconds);
            }
            // Keep the existing scene header/range block contiguous for readers.
            for(unsigned j=0;j<s.sceneCount;++j) {
                const auto& detail=s.sceneDetails[j];
                const ShaderRangeUse empty{};
                const auto& use=s.shaderCapture?s.shaderCapture->ranges[detail.ordinal]:empty;
                std::uint64_t unmapped=0;
                bool saturated=use.saturated;
                for(unsigned k=0;k<use.used;++k) {
                    const auto& pair=use.pairs[k];
                    const bool known=shaderDictionary_ && shaderDictionary_->Contains(pair.vertex,Stage::Vertex) &&
                        shaderDictionary_->Contains(pair.fragment,Stage::Fragment);
                    if(!known) {
                        if(pair.draws>std::numeric_limits<std::uint64_t>::max()-unmapped)saturated=true;
                        else unmapped+=pair.draws;
                    }
                }
                const auto device=shaderDictionary_?shaderDictionary_->device:0;
                ::nfs::LogInfo("PERF_GPU_SCENE_SHADERS v=1 device=%llu submission=%llu ordinal=%u owner=%llu,%u,%u,%u enabled=%u allocation_failed=%u pairs=%u draws=%llu overflow_draws=%llu unmapped_draws=%llu saturated=%u (logical draws; range GPU time is not divided by pair)",
                    static_cast<unsigned long long>(device),static_cast<unsigned long long>(s.serial),detail.ordinal,
                    static_cast<unsigned long long>(detail.owner.frame),detail.owner.renderStamp,detail.owner.profile,detail.owner.flowState,
                    shaderDictionary_?1u:0u,s.shaderCaptureFailed,use.used,static_cast<unsigned long long>(use.draws),
                    static_cast<unsigned long long>(use.overflow),static_cast<unsigned long long>(unmapped),saturated);
                for(unsigned k=0;k<use.used;++k) {
                    const auto& pair=use.pairs[k];
                    ::nfs::LogInfo("PERF_GPU_SCENE_SHADER_PAIR v=1 device=%llu submission=%llu ordinal=%u pair=%u vertex=%llu fragment=%llu draws=%llu",
                        static_cast<unsigned long long>(device),static_cast<unsigned long long>(s.serial),detail.ordinal,k,
                        static_cast<unsigned long long>(pair.vertex),static_cast<unsigned long long>(pair.fragment),
                        static_cast<unsigned long long>(pair.draws));
                }
            }
        }
        unsigned pending=0;
        const auto pendingQuery=[&](const GpuQueries& query) {
            const auto* q=&query;
            if(!q->submitted)return;
            ++pending;
            ::nfs::LogInfo("PERF_GPU_PENDING v=1 submission=%llu frame_first=%llu frame_last=%llu owner_mixed=%u reason=%s (completion not observed; no GPU wait)",
                static_cast<unsigned long long>(q->serial),static_cast<unsigned long long>(q->ownerFirst.frame),
                static_cast<unsigned long long>(q->ownerLast.frame),q->ownerMixed,SyncName(q->submittedReason));
        };
        if(tail) {
            for(const auto* q:{&gpuQueries_,&spareFrame_.gpuQueries})pendingQuery(*q);
            for(const auto* prefixes:{&chunkPrefixes_,&spareFrame_.chunkPrefixes})
                for(const auto& prefix:*prefixes)pendingQuery(prefix.queries);
        }
        const auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(PerfClock::now()-started).count();
        const auto ns=static_cast<std::uint64_t>(std::max<std::int64_t>(0,elapsed));
        ++capture_.dumps;capture_.dumpNs+=ns;
        ::nfs::LogInfo("PERF_GPU_DUMP v=1 caller_frame=%llu tls_frame=%llu first_submission=%llu last_submission=%llu rows=%u dump_ns=%llu tail=%u tail_pending=%u (row I/O included in CPU wall; scopes overlap)",
            static_cast<unsigned long long>(captureFrame_.frame),static_cast<unsigned long long>(perf::CurrentFrame().frame),
            static_cast<unsigned long long>(first),static_cast<unsigned long long>(last),gpuSummaryCount_,
            static_cast<unsigned long long>(ns),tail,pending);
        for(unsigned i=0;i<gpuSummaryCount_;++i)gpuSummaries_[i].shaderCapture.reset();
        gpuSummaryCount_=0;
    }
    void QueueGpuSummary(GpuSummary&& summary) {
        gpuSummaries_[gpuSummaryCount_++]=std::move(summary);
        if(gpuSummaryCount_==gpuSummaries_.size())FlushGpuSummaries();
    }
    struct AcquirePrefixProbe {
        // reason: 0=queried, 1=no prefix, 2=unsupported, 3=not submitted chunk,
        // 4=no completed baseline (including first use), 5=invalid range.
        unsigned reason=1,slot=0,count=0;
        bool queried=false,baselineKnown=false,fresh=false;
        int result=0;
        std::uint64_t serial=0,value=0,availability=0,baseline=0;
        double milliseconds=0;
    };
    AcquirePrefixProbe ProbeAcquirePrefix() {
        AcquirePrefixProbe probe;
        if(!prefixPending_ || !chunkPrefixCount_)return probe;
        probe.count=chunkPrefixCount_;probe.slot=chunkPrefixCount_-1;
        const auto& queries=chunkPrefixes_[probe.slot].queries;
        probe.serial=queries.serial;probe.baselineKnown=queries.terminalBaselineKnown;
        probe.baseline=queries.terminalBaselineValue;
        const auto bits=runtime_->timestampBits;
        if(!queries.pool || !Vk().GetQueryPoolResults || !bits || bits>64) {
            probe.reason=2;return probe;
        }
        if(!queries.submitted || queries.submittedReason!=SyncReason::Chunk) {
            probe.reason=3;return probe;
        }
        if(!queries.terminalBaselineKnown) {probe.reason=4;return probe;}
        if(!queries.used || queries.ranges[0].kind!=GpuRangeKind::Submission ||
           !queries.ranges[0].closed) {probe.reason=5;return probe;}
        struct alignas(8) ResultPair {std::uint64_t value=0,available=0;} result;
        const auto started=PerfClock::now();
        probe.result=static_cast<int>(Vk().GetQueryPoolResults(runtime_->device,queries.pool,1,1,
            sizeof(result),&result,sizeof(result),VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WITH_AVAILABILITY_BIT));
        probe.milliseconds=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();
        probe.queried=true;probe.reason=0;
        // Error output and unavailable timestamp values are not interpreted.
        if(probe.result==VK_SUCCESS || probe.result==VK_NOT_READY)probe.availability=result.available;
        if(probe.result==VK_SUCCESS && result.available) {
            const auto mask=bits==64?~std::uint64_t{0}:(std::uint64_t{1}<<bits)-1;
            probe.value=result.value&mask;
            probe.fresh=probe.value!=probe.baseline;
        }
        return probe;
    }
    void CollectGpuQueries(GpuQueries& queries) {
        if(!queries.submitted) {
            if(captureEnabled_)queries.terminalBaselineKnown=false;
            return;
        }
        queries.submitted=false;
        if(!captureEnabled_)return;
        queries.terminalBaselineKnown=false;
        ++capture_.completed;
        GpuSummary summary;
        summary.first=queries.ownerFirst;summary.last=queries.ownerLast;summary.caller=queries.submittedCaller;
        summary.serial=queries.serial;summary.reason=queries.submittedReason;
        summary.tagged=queries.ownerTagged;summary.ownerMixed=queries.ownerMixed;summary.passMixed=queries.passMixed;
        summary.shaderCapture=std::move(queries.shaderCapture);
        summary.shaderCaptureFailed=queries.shaderCaptureFailed;
        summary.supported=queries.pool!=VK_NULL_HANDLE;summary.expected=queries.used;summary.dropped=queries.dropped;
        if(!queries.pool || !queries.used) {QueueGpuSummary(std::move(summary));return;}
        struct ResultPair {std::uint64_t value=0,available=0;};
        std::array<ResultPair,queryCount_> results{};
        const unsigned count=queries.used*2;
        // The owner's existing fence has completed. Never wait for a query here.
        const auto result=Vk().GetQueryPoolResults(runtime_->device,queries.pool,0,count,
            count*sizeof(ResultPair),results.data(),sizeof(ResultPair),
            VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        summary.result=result;
        if(result!=VK_SUCCESS && result!=VK_NOT_READY) {
            capture_.invalid+=queries.used;summary.invalid=queries.used;QueueGpuSummary(std::move(summary));return;
        }
        const unsigned bits=runtime_->timestampBits;
        const auto mask=bits==64?~std::uint64_t{0}:(std::uint64_t{1}<<bits)-1;
        if(bits>0 && bits<=64 && queries.ranges[0].kind==GpuRangeKind::Submission &&
           queries.ranges[0].closed && results[1].available) {
            queries.terminalBaselineValue=results[1].value&mask;
            queries.terminalBaselineKnown=true;
        }
#if defined(__x86_64__)
        using TimestampReal = double;
#else
        using TimestampReal = long double;
#endif
        const TimestampReal wrapNs=::nfs::math::NativeLdexp(static_cast<TimestampReal>(runtime_->properties.limits.timestampPeriod),bits);
        const auto wallNs=std::chrono::duration<TimestampReal,std::nano>(PerfClock::now()-queries.submittedAt).count();
        const bool ambiguous=wallNs>=wrapNs;
        for(unsigned i=0;i<queries.used;++i) {
            const auto& range=queries.ranges[i];
            if(!range.closed) {++capture_.invalid;++summary.invalid;continue;}
            if(!results[i*2].available || !results[i*2+1].available) {++capture_.unavailable;++summary.unavailable;continue;}
            if(ambiguous) {++capture_.ambiguous;++summary.ambiguous;continue;}
            const auto ticks=(results[i*2+1].value-results[i*2].value)&mask;
            const double ms=static_cast<double>(static_cast<TimestampReal>(ticks)*runtime_->properties.limits.timestampPeriod/TimestampReal{1000000});
            const unsigned pass=range.mixed?passCount_:static_cast<unsigned>(range.pass);
            auto& total=capture_.ranges[static_cast<unsigned>(range.kind)][pass];
            ++total.count;total.milliseconds+=ms;
            ++summary.valid;++summary.counts[static_cast<unsigned>(range.kind)];
            // Raw endpoints are observed here before result storage expires. This
            // capture-only inline I/O is outside the later PERF_GPU_DUMP timer.
            ::nfs::LogInfo("PERF_GPU_INTERVAL v=1 device=%llu device_known=%u vk_device=%llx vk_queue=%llx family=%u queue_index=0 submission=%llu ordinal=%u kind=%u pass=%u owner=%llu,%u,%u,%u tagged=%u mixed=%u begin=%llu end=%llu bits=%u period_bits=%08x io=collect_inline",
                static_cast<unsigned long long>(shaderDictionary_?shaderDictionary_->device:0),
                static_cast<unsigned>(shaderDictionary_ && shaderDictionary_->device!=0),
                static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(runtime_->device)),
                static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(runtime_->queue)),runtime_->family,
                static_cast<unsigned long long>(queries.serial),i,static_cast<unsigned>(range.kind),pass,
                static_cast<unsigned long long>(range.frame.frame),range.frame.renderStamp,range.frame.profile,range.frame.flowState,
                range.tagged,range.mixed,static_cast<unsigned long long>(results[i*2].value),
                static_cast<unsigned long long>(results[i*2+1].value),bits,
                std::bit_cast<std::uint32_t>(runtime_->properties.limits.timestampPeriod));
            switch(range.kind) {
            case GpuRangeKind::Submission: summary.totalMs+=ms;break;
            case GpuRangeKind::Rendering:
                summary.renderingMs[pass]+=ms;++summary.renderingCounts[pass];
                if(!range.mixed && range.pass==perf::Pass::Scene) {
                    if(summary.sceneCount<summary.sceneDetails.size()) {
                        summary.sceneDetails[summary.sceneCount++]={ms,range.frame,i,
                            range.targetWidth,range.targetHeight,range.targetSamples,range.tagged};
                        summary.sceneStoredMs+=ms;
                    } else {++summary.sceneOverflow;summary.sceneOverflowMs+=ms;}
                }
                break;
            case GpuRangeKind::Readback: summary.readbackMs+=ms;break;
            case GpuRangeKind::Present: summary.presentMs+=ms;break;
            case GpuRangeKind::Count: break;
            }
        }
        QueueGpuSummary(std::move(summary));
    }
    void ReportCapture() {
        if(!captureEnabled_)return;
        ::nfs::LogInfo("GPU capture status: completed=%llu unavailable=%llu dropped=%llu invalid=%llu wrap_ambiguous=%llu timestamp_bits=%u period_ns=%.6f",
            static_cast<unsigned long long>(capture_.completed),static_cast<unsigned long long>(capture_.unavailable),
            static_cast<unsigned long long>(capture_.dropped),static_cast<unsigned long long>(capture_.invalid),
            static_cast<unsigned long long>(capture_.ambiguous),runtime_->timestampBits,runtime_->properties.limits.timestampPeriod);
        constexpr std::array names{"submission","rendering","readback_dependency_copy","present_transfer"};
        for(unsigned k=0;k<capture_.ranges.size();++k)for(unsigned p=0;p<capture_.ranges[k].size();++p) {
            const auto& total=capture_.ranges[k][p];if(!total.count)continue;
            ::nfs::LogInfo("GPU capture ranges: kind=%s pass=%s count=%llu total=%.3f ms mean=%.3f ms (overlapping scopes)",
                names[k],PassName(p),static_cast<unsigned long long>(total.count),total.milliseconds,total.milliseconds/total.count);
        }
        for(unsigned i=0;i<capture_.sync.size();++i) {
            const auto& s=capture_.sync[i];if(!s.submits && !s.waits && !s.idles)continue;
            ::nfs::LogInfo("GPU capture synchronization: reason=%s submits=%llu submit_cpu=%.3f ms waits=%llu wait_cpu=%.3f ms idles=%llu idle_cpu=%.3f ms",
                SyncName(static_cast<SyncReason>(i)),static_cast<unsigned long long>(s.submits),s.submitMs,
                static_cast<unsigned long long>(s.waits),s.waitMs,static_cast<unsigned long long>(s.idles),s.idleMs);
        }
        if(capture_.readbacks)::nfs::LogInfo("GPU capture readback: calls=%llu failures=%llu bytes=%llu inclusive_cpu=%.3f ms allocate_map=%.3f ms record=%.3f ms cpu_copy=%.3f ms (waits included in total)",
            static_cast<unsigned long long>(capture_.readbacks),static_cast<unsigned long long>(capture_.readbackFailures),
            static_cast<unsigned long long>(capture_.readbackBytes),capture_.readbackMs,capture_.readbackAllocateMs,capture_.readbackRecordMs,capture_.readbackCopyMs);
        if(capture_.dumps)::nfs::LogInfo("GPU capture I/O: dumps=%llu dump_ns=%llu (included in CPU wall; excludes dump footer)",
            static_cast<unsigned long long>(capture_.dumps),static_cast<unsigned long long>(capture_.dumpNs));
        capture_={};
    }
    struct PerfCounters {
        struct ObjectVertexReject {
            std::uint64_t serial=0,hash=0,count=0;
            unsigned inputBytes=0,stride=0,invariant=0,rejectOp=0,detail=0;
        };
        std::array<ObjectVertexReject,64> objectVertexRejects{};
        unsigned objectVertexRejectCount=0;
        std::uint64_t objectVertexRejectOverflow=0;
        bool objectVertexRejectReported=false;
        struct GeometryDeltaBin {
            std::uint64_t serial=0,size=0,count=0,patchBytes=0,copiedBytes=0;
            std::array<std::uint64_t,3> origins{};
        };
        std::array<GeometryDeltaBin,16> geometryDeltaBins{};
        unsigned geometryDeltaBinCount=0;
        std::uint64_t geometryDeltaOverflow=0,geometryDeltaOverflowPatch=0,geometryDeltaOverflowCopied=0;
        std::uint64_t geometryDeltaPatch=0;
        PerfClock::time_point started=PerfClock::now();
        std::vector<double> frameTimes;
        std::uint64_t frames=0,uploaded=0,reused=0,barriers=0,submits=0,descriptorHits=0,descriptorMisses=0;
        std::uint64_t uniformDescriptorHits=0,uniformDescriptorMisses=0;
        std::uint64_t pipelineFastHits=0,snapshotFastHits=0,descriptorFastHits=0,descriptorOffsetHits=0,draws=0;
        std::uint64_t geometryUploaded=0,geometryReused=0,geometryDeltas=0,geometryCopied=0;
        std::uint64_t geometryPatches=0,geometryPatchBytes=0,geometryPatchSaved=0;
        // Recording jobs include a serial inline batch as one logical job.
        std::uint64_t recordedCalls=0,indirectDraws=0,instancedDraws=0,objectDraws=0,parallelDraws=0,recordingJobs=0;
        std::uint64_t inlineBatches=0,inlineDraws=0;
        std::uint64_t objectIndirectCalls=0,objectIndirectDraws=0;
        std::uint64_t offsetRebasedIndirectCalls=0,offsetRebasedIndirectDraws=0;
        std::array<std::uint64_t,7> objectDrawClasses{};
        std::array<std::uint64_t,17> objectPairGates{};
        std::array<std::uint64_t,3> objectVertexBindingGates{};
        std::array<std::uint64_t,21> objectOffsetRebaseGates{};
        double descriptorsMs=0,waitMs=0,acquireMs=0,presentMs=0;
        double intervalWaitMs=0,intervalAcquireMs=0,intervalPresentMs=0;
        double worstMs=0,worstWaitMs=0,worstAcquireMs=0,worstPresentMs=0;
        double probedAcquireMs=0;
        int acquireCurrentFence=0,acquireSpareFence=0;
        unsigned acquirePending=0,acquirePrefixes=0;
        std::uint64_t acquirePresentId=0;
        std::uint64_t acquireSwapchainGeneration=0;
        int acquirePresentStatus=0;
        bool acquirePresentQueried=false;
        double acquirePresentProbeMs=0,presentProbeMaxMs=0;
        AcquirePrefixProbe acquirePrefix{};
        double prefixProbeMaxMs=0;
        AcquireHostDelta acquireHost{};
        int acquireResult=0;
        std::int64_t acquireSteadyStartNs=0,acquireSteadyEndNs=0;
    } perf_;
    PerfClock::time_point lastPerfPresent_{};
    bool havePerfPresent_=false;
    void CaptureObjectVertexReject(const NativeShader& shader) {
        // Bounded, draw-weighted identities; no resource pointers outlive this call.
        for(unsigned i=0;i<perf_.objectVertexRejectCount;++i) {
            auto& entry=perf_.objectVertexRejects[i];
            if(entry.serial==shader.serial){++entry.count;return;}
        }
        if(perf_.objectVertexRejectCount==perf_.objectVertexRejects.size()) {
            ++perf_.objectVertexRejectOverflow;return;
        }
        auto& entry=perf_.objectVertexRejects[perf_.objectVertexRejectCount++];
        entry={shader.serial,shader.contentHash,1,shader.inputUniformBytes,shader.inputObjectStride,
            shader.instanceInvariant?1u:0u,shader.firstNonInvariantOp,shader.firstNonInvariantDetail};
    }
    void ReportObjectVertexRejects(bool tail=false) {
        if(!captureEnabled_ || perf_.objectVertexRejectReported || !perf_.objectDrawClasses[1])return;
        const auto device=shaderDictionary_?shaderDictionary_->device:0;
        std::uint64_t tracked=0;
        for(unsigned i=0;i<perf_.objectVertexRejectCount;++i) {
            const auto& entry=perf_.objectVertexRejects[i];
            tracked+=entry.count;
            ::nfs::LogInfo("PERF_OBJECT_VERTEX_REJECT v=1 device=%llu serial=%llu hash=%llu count=%llu inputbytes=%u stride=%u invariant=%u rejectop=%u detail=%u tail=%u",
                static_cast<unsigned long long>(device),static_cast<unsigned long long>(entry.serial),
                static_cast<unsigned long long>(entry.hash),static_cast<unsigned long long>(entry.count),
                entry.inputBytes,entry.stride,entry.invariant,entry.rejectOp,entry.detail,tail?1u:0u);
        }
        ::nfs::LogInfo("PERF_OBJECT_VERTEX_REJECT_SUMMARY v=1 device=%llu entries=%u capacity=64 tracked=%llu overflow=%llu expected=%llu closed=%u tail=%u",
            static_cast<unsigned long long>(device),perf_.objectVertexRejectCount,
            static_cast<unsigned long long>(tracked),static_cast<unsigned long long>(perf_.objectVertexRejectOverflow),
            static_cast<unsigned long long>(perf_.objectDrawClasses[1]),
            tracked+perf_.objectVertexRejectOverflow==perf_.objectDrawClasses[1]?1u:0u,tail?1u:0u);
        // The shutdown callback can precede the destructor. Both are quiescent.
        perf_.objectVertexRejectReported=true;
    }
    void ReportPerformance() {
        const auto now=PerfClock::now();
        if(havePerfPresent_) {
            const double elapsed=std::chrono::duration<double,std::milli>(now-lastPerfPresent_).count();
            perf_.frameTimes.push_back(elapsed);
            if(elapsed>perf_.worstMs) {
                perf_.worstMs=elapsed;
                perf_.worstWaitMs=perf_.intervalWaitMs;
                perf_.worstAcquireMs=perf_.intervalAcquireMs;
                perf_.worstPresentMs=perf_.intervalPresentMs;
            }
        }
        lastPerfPresent_=now;havePerfPresent_=true;
        perf_.intervalWaitMs=perf_.intervalAcquireMs=perf_.intervalPresentMs=0;
        ++perf_.frames;
        const double seconds=std::chrono::duration<double>(now-perf_.started).count();
        if(seconds<5.0)return;
        const double frames=static_cast<double>(perf_.frames);
        std::sort(perf_.frameTimes.begin(),perf_.frameTimes.end());
        const auto percentile=[&](unsigned percent) {
            return perf_.frameTimes.empty()?0.0:perf_.frameTimes[(perf_.frameTimes.size()-1)*percent/100];
        };
        char descriptorTime[64];
        if(captureEnabled_)std::snprintf(descriptorTime,sizeof(descriptorTime),"%.3f ms/f",perf_.descriptorsMs/frames);
        else std::strcpy(descriptorTime,"disabled");
        ::nfs::LogInfo("Vulkan perf: frames=%llu fps=%.1f UBO upload=%.3f MiB/f reuse=%.3f MiB/f descriptors=%s wait=%.3f ms/f acquire=%.3f ms/f present=%.3f ms/f barriers=%.1f/f submits=%.2f/f",
            static_cast<unsigned long long>(perf_.frames),frames/seconds,
            perf_.uploaded/(frames*1048576.0),perf_.reused/(frames*1048576.0),
            descriptorTime,perf_.waitMs/frames,perf_.acquireMs/frames,perf_.presentMs/frames,
            perf_.barriers/frames,perf_.submits/frames);
        ::nfs::LogInfo("Vulkan frame time: p50=%.3f ms p95=%.3f ms p99=%.3f ms max=%.3f ms worst_wait=%.3f ms worst_acquire=%.3f ms worst_present=%.3f ms",
            percentile(50),percentile(95),percentile(99),percentile(100),
            perf_.worstWaitMs,perf_.worstAcquireMs,perf_.worstPresentMs);
        if(captureEnabled_)::nfs::LogInfo("GPU capture WSI: max_acquire=%.3f ms pending_mask=%u before_current_fence=%d before_spare_fence=%d prefix_mask=%u (mask bits=current:1/spare:2; fence values=VkResult, ignored if not pending; fence completion does not prove presentation completion)",
            perf_.probedAcquireMs,perf_.acquirePending,perf_.acquireCurrentFence,perf_.acquireSpareFence,perf_.acquirePrefixes);
        if(captureEnabled_)::nfs::LogInfo("GPU capture present completion: generation=%llu queried=%u id=%llu result=%d probe=%.3f ms (same max_acquire witness); window_max_probe=%.3f ms (may be another frame; result ignored if not queried)",
            static_cast<unsigned long long>(perf_.acquireSwapchainGeneration),perf_.acquirePresentQueried?1u:0u,static_cast<unsigned long long>(perf_.acquirePresentId),
            perf_.acquirePresentStatus,perf_.acquirePresentProbeMs,perf_.presentProbeMaxMs);
        if(captureEnabled_)::nfs::LogInfo("GPU capture acquire host: max_acquire=%.3f ms generation=%llu result=%d steady_start_ns=%lld steady_end_ns=%lld supported=%u valid=%u before_status=%d before_errno=%d after_status=%d after_errno=%d user_us=%llu system_us=%llu total_us=%llu voluntary=%llu involuntary=%llu (same max_acquire witness; deltas ignored if invalid; thread accounting interval surrounds wall interval, includes sampling/bookkeeping overhead, microsecond accounting resolution; wall minus CPU is not driver sleep or pure scheduler time)",
            perf_.probedAcquireMs,static_cast<unsigned long long>(perf_.acquireSwapchainGeneration),perf_.acquireResult,
            static_cast<long long>(perf_.acquireSteadyStartNs),static_cast<long long>(perf_.acquireSteadyEndNs),
            perf_.acquireHost.supported?1u:0u,perf_.acquireHost.valid?1u:0u,
            perf_.acquireHost.beforeStatus,perf_.acquireHost.beforeError,perf_.acquireHost.afterStatus,perf_.acquireHost.afterError,
            static_cast<unsigned long long>(perf_.acquireHost.userUs),static_cast<unsigned long long>(perf_.acquireHost.systemUs),
            static_cast<unsigned long long>(perf_.acquireHost.totalUs),static_cast<unsigned long long>(perf_.acquireHost.voluntary),
            static_cast<unsigned long long>(perf_.acquireHost.involuntary));
        if(captureEnabled_)::nfs::LogInfo("GPU capture acquire prefix: generation=%llu queried=%u reason=%u slot=%u count=%u serial=%llu result=%d availability=%llu value=%llu baseline_known=%u baseline=%llu fresh=%u probe=%.3f ms window_max_probe=%.3f ms (same max_acquire witness; reason 0=queried/1=no_prefix/2=unsupported/3=not_submitted_chunk/4=no_completed_baseline/5=invalid_range; first use skipped; equal/NOT_READY/error unknown; fresh terminal is not presentation completion)",
            static_cast<unsigned long long>(perf_.acquireSwapchainGeneration),perf_.acquirePrefix.queried?1u:0u,
            perf_.acquirePrefix.reason,perf_.acquirePrefix.slot,perf_.acquirePrefix.count,
            static_cast<unsigned long long>(perf_.acquirePrefix.serial),perf_.acquirePrefix.result,
            static_cast<unsigned long long>(perf_.acquirePrefix.availability),static_cast<unsigned long long>(perf_.acquirePrefix.value),
            perf_.acquirePrefix.baselineKnown?1u:0u,static_cast<unsigned long long>(perf_.acquirePrefix.baseline),
            perf_.acquirePrefix.fresh?1u:0u,perf_.acquirePrefix.milliseconds,perf_.prefixProbeMaxMs);
        ::nfs::LogInfo("Vulkan descriptor reuse: hits=%llu updates=%llu",
            static_cast<unsigned long long>(perf_.descriptorHits),static_cast<unsigned long long>(perf_.descriptorMisses));
        ::nfs::LogInfo("Vulkan uniform descriptor reuse: hits=%llu updates=%llu (included above)",
            static_cast<unsigned long long>(perf_.uniformDescriptorHits),static_cast<unsigned long long>(perf_.uniformDescriptorMisses));
        ::nfs::LogInfo("Vulkan CPU reuse: pipeline=%llu snapshot=%llu descriptors=%llu offsets=%llu draws=%.1f/f",
            static_cast<unsigned long long>(perf_.pipelineFastHits),static_cast<unsigned long long>(perf_.snapshotFastHits),
            static_cast<unsigned long long>(perf_.descriptorFastHits),static_cast<unsigned long long>(perf_.descriptorOffsetHits),perf_.draws/frames);
        ::nfs::LogInfo("Vulkan geometry: upload=%.3f MiB/f reuse=%.3f MiB/f staticEntries=%zu pages=%zu delta=%.1f/f GPUcopy=%.3f MiB/f inplace=%.1f/f saved=%.3f MiB/f",
            perf_.geometryUploaded/(frames*1048576.0),perf_.geometryReused/(frames*1048576.0),
            persistentSnapshots_.size(),persistentPages_.size(),perf_.geometryDeltas/frames,perf_.geometryCopied/(frames*1048576.0),
            perf_.geometryPatches/frames,perf_.geometryPatchSaved/(frames*1048576.0));
        ::nfs::LogInfo("Vulkan draw recording: calls=%.1f/f indirect=%.1f/f instanced=%.1f/f objects=%.1f/f parallel=%.1f/f jobs=%.1f/f inline=%.1f/f inline_draws=%.1f/f object_mdi_calls=%llu object_mdi_draws=%llu offset_rebased_mdi_calls=%llu offset_rebased_mdi_draws=%llu",
            perf_.recordedCalls/frames,perf_.indirectDraws/frames,perf_.instancedDraws/frames,
            perf_.objectDraws/frames,perf_.parallelDraws/frames,perf_.recordingJobs/frames,
            perf_.inlineBatches/frames,perf_.inlineDraws/frames,
            static_cast<unsigned long long>(perf_.objectIndirectCalls),
            static_cast<unsigned long long>(perf_.objectIndirectDraws),
            static_cast<unsigned long long>(perf_.offsetRebasedIndirectCalls),
            static_cast<unsigned long long>(perf_.offsetRebasedIndirectDraws));
        if(captureEnabled_) {
            const auto& d=perf_.objectDrawClasses;
            ::nfs::LogInfo("PERF_OBJECT_DRAW_CLASS v=1 draws=%llu no_vertex_object=%llu vertex_not_invariant=%llu fragment_not_invariant=%llu fragment_vertex_bank=%llu legacy_object=%llu raw_object=%llu",
                static_cast<unsigned long long>(d[0]),static_cast<unsigned long long>(d[1]),
                static_cast<unsigned long long>(d[2]),static_cast<unsigned long long>(d[3]),
                static_cast<unsigned long long>(d[4]),static_cast<unsigned long long>(d[5]),static_cast<unsigned long long>(d[6]));
            ReportObjectVertexRejects();
            const auto& g=perf_.objectPairGates;
            ::nfs::LogInfo("PERF_OBJECT_PAIR_GATE v=1 adjacent_pairs=%llu no_object=%llu not_raw=%llu not_invariant=%llu features_limit=%llu indexed_kind=%llu object_bytes=%llu pipeline=%llu descriptors=%llu common_offsets=%llu vertex_bindings=%llu index_binding=%llu viewport_scissor=%llu uniform_buffers=%llu raw_noncontiguous=%llu eligible_same_parameters=%llu eligible_different_parameters=%llu",
                static_cast<unsigned long long>(g[0]),static_cast<unsigned long long>(g[1]),
                static_cast<unsigned long long>(g[2]),static_cast<unsigned long long>(g[3]),
                static_cast<unsigned long long>(g[4]),static_cast<unsigned long long>(g[5]),
                static_cast<unsigned long long>(g[6]),static_cast<unsigned long long>(g[7]),
                static_cast<unsigned long long>(g[8]),static_cast<unsigned long long>(g[9]),
                static_cast<unsigned long long>(g[10]),static_cast<unsigned long long>(g[11]),
                static_cast<unsigned long long>(g[12]),static_cast<unsigned long long>(g[13]),
                static_cast<unsigned long long>(g[14]),static_cast<unsigned long long>(g[15]),static_cast<unsigned long long>(g[16]));
            const auto& v=perf_.objectVertexBindingGates;
            ::nfs::LogInfo("PERF_OBJECT_VERTEX_BINDING_GATE v=1 expected=%llu mask=%llu buffers=%llu offsets=%llu",
                static_cast<unsigned long long>(g[10]),static_cast<unsigned long long>(v[0]),
                static_cast<unsigned long long>(v[1]),static_cast<unsigned long long>(v[2]));
            const auto& r=perf_.objectOffsetRebaseGates;
            // Both lines partition the original adjacent offset-only rejects,
            // not real group-head comparisons or a simulated group count.
            ::nfs::LogInfo("PERF_OBJECT_OFFSET_REBASE_GATE v=1 basis=indexed16 expected=%llu nonindexed=%llu vertex_id=%llu index_type=%llu strides=%llu head_negative=%llu head_upper=%llu item_negative=%llu item_upper=%llu inactive_offset=%llu zero_stride=%llu",
                static_cast<unsigned long long>(v[2]),static_cast<unsigned long long>(r[0]),
                static_cast<unsigned long long>(r[1]),static_cast<unsigned long long>(r[2]),
                static_cast<unsigned long long>(r[3]),static_cast<unsigned long long>(r[4]),
                static_cast<unsigned long long>(r[5]),static_cast<unsigned long long>(r[6]),
                static_cast<unsigned long long>(r[7]),static_cast<unsigned long long>(r[8]),static_cast<unsigned long long>(r[9]));
            ::nfs::LogInfo("PERF_OBJECT_OFFSET_REBASE_SUFFIX v=1 basis=indexed16 expected=%llu nonintegral=%llu delta_range=%llu stream_delta=%llu no_positive_stream=%llu adjusted_negative=%llu adjusted_upper=%llu index_binding=%llu viewport_scissor=%llu uniform_buffers=%llu raw_noncontiguous=%llu eligible=%llu",
                static_cast<unsigned long long>(v[2]),static_cast<unsigned long long>(r[10]),
                static_cast<unsigned long long>(r[11]),static_cast<unsigned long long>(r[12]),
                static_cast<unsigned long long>(r[13]),static_cast<unsigned long long>(r[14]),
                static_cast<unsigned long long>(r[15]),static_cast<unsigned long long>(r[16]),
                static_cast<unsigned long long>(r[17]),static_cast<unsigned long long>(r[18]),
                static_cast<unsigned long long>(r[19]),static_cast<unsigned long long>(r[20]));
            ::nfs::LogInfo("PERF_GEOMETRY_PATCH v=1 frames=%llu count=%llu patch_bytes=%llu saved_untouched_bytes=%llu",
                static_cast<unsigned long long>(perf_.frames),static_cast<unsigned long long>(perf_.geometryPatches),
                static_cast<unsigned long long>(perf_.geometryPatchBytes),static_cast<unsigned long long>(perf_.geometryPatchSaved));
            ::nfs::LogInfo("PERF_GEOMETRY_DELTA v=1 frames=%llu count=%llu patch_bytes=%llu copied_bytes=%llu bins=%u overflow_count=%llu overflow_patch_bytes=%llu overflow_copied_bytes=%llu",
                static_cast<unsigned long long>(perf_.frames),static_cast<unsigned long long>(perf_.geometryDeltas),
                static_cast<unsigned long long>(perf_.geometryDeltaPatch),static_cast<unsigned long long>(perf_.geometryCopied),
                perf_.geometryDeltaBinCount,static_cast<unsigned long long>(perf_.geometryDeltaOverflow),
                static_cast<unsigned long long>(perf_.geometryDeltaOverflowPatch),static_cast<unsigned long long>(perf_.geometryDeltaOverflowCopied));
            for(unsigned i=0;i<perf_.geometryDeltaBinCount;++i) {
                const auto& b=perf_.geometryDeltaBins[i];
                ::nfs::LogInfo("PERF_GEOMETRY_DELTA_BIN v=1 serial=%llu size=%llu count=%llu patch_bytes=%llu copied_bytes=%llu origin_current_arena=%llu origin_persistent=%llu origin_other=%llu epoch_match=%llu",
                    static_cast<unsigned long long>(b.serial),static_cast<unsigned long long>(b.size),static_cast<unsigned long long>(b.count),
                    static_cast<unsigned long long>(b.patchBytes),static_cast<unsigned long long>(b.copiedBytes),
                    static_cast<unsigned long long>(b.origins[0]),static_cast<unsigned long long>(b.origins[1]),
                    static_cast<unsigned long long>(b.origins[2]),static_cast<unsigned long long>(b.count));
            }
        }
        ReportCapture();
        // Keep the callback boundary and allocation across reporting. The next
        // interval includes this report's sorting, logging and counter reset.
        auto frameTimes=std::move(perf_.frameTimes);frameTimes.clear();
        perf_=PerfCounters{};
        perf_.started=now;perf_.frameTimes=std::move(frameTimes);
    }
    static constexpr std::size_t imageUploadBlockBytes_=4u*1024*1024,imageUploadBatchBytes_=16u*1024*1024;
    std::size_t imageUploadBytes_=0;
    std::unordered_map<SnapshotKey,BufferSlice,SnapshotKeyHash> snapshots_;
    struct PersistentSnapshot {
        std::shared_ptr<Allocation> allocation;
        BufferSlice slice;
        std::size_t reservedBytes=0;
    };
    struct PersistentRange { std::size_t offset=0,size=0; };
    struct PersistentPage {
        std::shared_ptr<Allocation> allocation;
        std::size_t used=0;
        // Holes enter this list only after this context's completion boundary.
        std::vector<PersistentRange> freeRanges;
        // Failed unpublished conversions retire at the same boundary as draws.
        std::vector<PersistentRange> abandonedRanges;
    };
    static bool TakePersistentRange(std::vector<PersistentRange>& ranges,
                                    std::size_t size,std::size_t& offset) {
        if(!size)return false;
        for(std::size_t i=0;i<ranges.size();++i) {
            const auto range=ranges[i];
            const auto padding=(-range.offset)&std::size_t{15};
            if(padding>range.size || size>range.size-padding)continue;
            offset=range.offset+padding;
            const auto tail=range.size-padding-size;
            if(padding) {
                ranges[i].size=padding;
                if(tail)ranges.insert(ranges.begin()+i+1,{offset+size,tail});
            } else if(tail)ranges[i]={offset+size,tail};
            else ranges.erase(ranges.begin()+i);
            return true;
        }
        return false;
    }
    static bool ReturnPersistentRange(std::vector<PersistentRange>& ranges,
                                      PersistentRange range,std::size_t capacity) {
        if(!range.size || range.offset>capacity || range.size>capacity-range.offset)
            return false;
        auto at=std::lower_bound(ranges.begin(),ranges.end(),range.offset,
            [](const auto& entry,std::size_t offset){return entry.offset<offset;});
        // Reject inconsistent metadata without publishing overlapping free bytes.
        if(at!=ranges.end() && range.size>at->offset-range.offset)return false;
        if(at!=ranges.begin()) {
            auto previous=at-1;
            if(previous->size>range.offset-previous->offset)return false;
            if(previous->size==range.offset-previous->offset) {
                previous->size+=range.size;
                if(at!=ranges.end() && previous->size==at->offset-previous->offset) {
                    previous->size+=at->size;ranges.erase(at);
                }
                return true;
            }
        }
        if(at!=ranges.end() && range.size==at->offset-range.offset) {
            at->offset=range.offset;at->size+=range.size;return true;
        }
        ranges.insert(at,range);return true;
    }
    void RetirePersistentSlice(const PersistentSnapshot& snapshot,bool completed) {
        if(!snapshot.allocation)return;
        for(auto& page:persistentPages_)if(page.allocation==snapshot.allocation) {
            // Buffer offsets are 64-bit even on i686. Reject inconsistent metadata
            // without recycling or narrowing it; the old append path remains safe.
            const auto capacity=page.allocation->size;
            if(capacity>std::numeric_limits<std::size_t>::max() ||
               snapshot.slice.offset>capacity ||
               snapshot.reservedBytes>capacity-snapshot.slice.offset)return;
            const PersistentRange range{static_cast<std::size_t>(snapshot.slice.offset),snapshot.reservedBytes};
            if(completed)ReturnPersistentRange(page.freeRanges,range,static_cast<std::size_t>(capacity));
            else page.abandonedRanges.push_back(range);
            return;
        }
        // Missing ownership cannot authorize reuse. Leave the bytes unavailable.
    }
    static constexpr VkDeviceSize snapshotCacheLimit_=64ull*1024*1024;
    static constexpr std::size_t snapshotCacheEntries_=8192,snapshotPageBytes_=4u*1024*1024;
    std::vector<PersistentPage> persistentPages_;
    VkDeviceSize snapshotCacheBytes_=0;
    std::unordered_map<SnapshotKey,PersistentSnapshot,SnapshotKeyHash> persistentSnapshots_;
    struct FrameStorage {
        VkCommandBuffer command=VK_NULL_HANDLE;
        VkFence fence=VK_NULL_HANDLE;
        VkSemaphore available=VK_NULL_HANDLE;
        bool pending=false;
        std::uint64_t fenceEpoch=0;
        GpuQueries gpuQueries;
        std::array<ChunkPrefix,chunkPrefixLimit_+2> chunkPrefixes;
        unsigned chunkPrefixCount=0,chunkDraws=0;
        bool prefixPending=false;
        std::vector<DescriptorBatch> descriptorPools;
        DescriptorCache descriptorCache;
        DescriptorCache uniformDescriptorCache;
        std::vector<DescriptorBatch> uniformDescriptorPools;
        unsigned uniformDescriptorPoolIndex=0,uniformDescriptorSetIndex=0;
        unsigned descriptorPoolIndex=0,descriptorSetIndex=0;
        FrameArena snapshotArena,uniformArena,imageUploadArena;
        FrameArena vertexUniformArena;
        FrameArena indirectArena;
        std::array<DrawRecordingPool,platform::kMaxComputeParticipants> drawRecordingPools;
        std::array<BufferSlice,3> cachedUniforms{};
        std::array<unsigned,3> cachedUniformLengths{};
        std::array<std::uint64_t,2> cachedConstantVersions{};
        std::array<std::byte,8256> cachedUniformBytes{};
        std::size_t imageUploadBytes=0;
        VkDeviceSize snapshotCacheBytes=0;
        std::unordered_map<SnapshotKey,BufferSlice,SnapshotKeyHash> snapshots;
        std::unordered_map<SnapshotKey,PersistentSnapshot,SnapshotKeyHash> persistentSnapshots;
        std::vector<PersistentPage> persistentPages;
    } spareFrame_;
    void SwapFrames() {
        // Only completed recording streams may change ownership. Each context
        // retains upload allocations until its final submission has finished.
        using std::swap;
        swap(command_,spareFrame_.command);swap(fence_,spareFrame_.fence);
        swap(available_,spareFrame_.available);swap(pending_,spareFrame_.pending);
        swap(fenceEpoch_,spareFrame_.fenceEpoch);
        if(captureEnabled_)swap(gpuQueries_,spareFrame_.gpuQueries);
        for(unsigned i=0;i<chunkPrefixes_.size();++i) {
            swap(chunkPrefixes_[i].command,spareFrame_.chunkPrefixes[i].command);
            if(captureEnabled_)swap(chunkPrefixes_[i].queries,spareFrame_.chunkPrefixes[i].queries);
        }
        swap(chunkPrefixCount_,spareFrame_.chunkPrefixCount);
        swap(chunkDraws_,spareFrame_.chunkDraws);swap(prefixPending_,spareFrame_.prefixPending);
        swap(descriptorPools_,spareFrame_.descriptorPools);
        swap(descriptorCache_,spareFrame_.descriptorCache);
        swap(uniformDescriptorCache_,spareFrame_.uniformDescriptorCache);
        swap(uniformDescriptorPools_,spareFrame_.uniformDescriptorPools);
        swap(uniformDescriptorPoolIndex_,spareFrame_.uniformDescriptorPoolIndex);
        swap(uniformDescriptorSetIndex_,spareFrame_.uniformDescriptorSetIndex);
        swap(descriptorPoolIndex_,spareFrame_.descriptorPoolIndex);swap(descriptorSetIndex_,spareFrame_.descriptorSetIndex);
        swap(snapshotArena_,spareFrame_.snapshotArena);swap(uniformArena_,spareFrame_.uniformArena);
        swap(vertexUniformArena_,spareFrame_.vertexUniformArena);
        swap(indirectArena_,spareFrame_.indirectArena);
        swap(drawRecordingPools_,spareFrame_.drawRecordingPools);
        swap(imageUploadArena_,spareFrame_.imageUploadArena);swap(imageUploadBytes_,spareFrame_.imageUploadBytes);
        swap(cachedUniforms_,spareFrame_.cachedUniforms);swap(cachedUniformBytes_,spareFrame_.cachedUniformBytes);
        swap(cachedUniformLengths_,spareFrame_.cachedUniformLengths);
        swap(cachedConstantVersions_,spareFrame_.cachedConstantVersions);
        swap(snapshots_,spareFrame_.snapshots);swap(persistentSnapshots_,spareFrame_.persistentSnapshots);
        swap(snapshotCacheBytes_,spareFrame_.snapshotCacheBytes);
        swap(persistentPages_,spareFrame_.persistentPages);
    }
    std::unordered_map<std::vector<std::uint64_t>,VkPipeline,PipelineKeyHash> pipelines_;
    std::unordered_map<std::vector<std::uint64_t>,VkPipeline,PipelineKeyHash> warmedPipelines_;
    detail::VulkanPipelineRecipes pipelineRecipes_;
    bool savePipelineRecipes_=false;
    static std::uint64_t PipelineCreationTimestamp() {
        ::nfs::platform::render::detail::ScopedNativeFpEnvironment floatingPoint;
        const auto value=std::chrono::duration_cast<std::chrono::nanoseconds>(PerfClock::now().time_since_epoch()).count();
        return value>0?static_cast<std::uint64_t>(value):0;
    }
    void SavePipelineRecipes() {
        if(!savePipelineRecipes_ || runtime_->failed || runtime_->pipelineCachePath.empty())return;
        if(pipelineRecipes_.Save(std::filesystem::path(runtime_->pipelineCachePath))) {
            savePipelineRecipes_=false;
            ::nfs::LogInfo("Vulkan pipeline recipes: saved %u known variants",static_cast<unsigned>(pipelineRecipes_.Entries().size()));
        } else ::nfs::LogWarn("Vulkan pipeline recipes: write failed; previous file retained");
    }
    // Recipes only append after the initial load. Keep indices, not references
    // into that vector. Shader scratch is read only within one warmup call.
    struct PrewarmRecipe {
        std::vector<std::uint64_t> key;
        bool pending=true;
    };
    std::vector<PrewarmRecipe> prewarmRecipes_;
    std::size_t prewarmIndexedRecipes_=0;
    struct PrewarmDependency {
        std::vector<std::size_t> indices;
        std::uint64_t serial=0;
        bool hadShader=false;
        NativeShader* current=nullptr;
    };
    using PrewarmDependencies=std::unordered_map<std::uint64_t,PrewarmDependency>;
    std::array<PrewarmDependencies,2> prewarmDependencies_;
    const std::vector<std::uint64_t>* lastPipelineKey_=nullptr;
    VkPipeline lastPipeline_=VK_NULL_HANDLE;
    bool pipelineDirty_=true;
    std::array<std::uint64_t,7> pipelineSignature_{};
    std::uint64_t vertexLayoutRevision_=0;
    struct SnapshotCache {
        std::uint64_t serial=0,version=0,layoutRevision=0;
        unsigned offset=0,stride=0;
        bool convert=false,valid=false;
        BufferSlice slice{};
        std::size_t coveredBytes=0;
    };
    std::array<SnapshotCache,17> snapshotCache_{};
    std::vector<std::uint64_t> pipelineKey_;
    std::vector<VkVertexInputAttributeDescription> pipelineAttributes_;
    std::vector<VkVertexInputBindingDescription> pipelineBindings_;
    std::vector<std::uint64_t> pipelineInputKey_;
    bool pipelineInputDirty_=true;
    std::map<std::array<unsigned,11>,VkSampler> samplers_;
    std::array<SamplerDesc,32> samplerStates_{};
    std::array<NativeImage*,32> textures_{};
    struct SampleCache {
        NativeImage* image=nullptr;
        bool valid=false,descriptorValid=false,used=false,cube=false,volume=false,depth=false;
        VkDescriptorImageInfo descriptor{};
    };
    std::array<SampleCache,32> sampledCache_{};
    std::uint64_t sampledReadRevision_=~std::uint64_t{0},sampledReadResourceEpoch_=0,
                  sampledReadWriteEpoch_=~std::uint64_t{0};
    PipelineState pipeline_{};
    bool pipelineValid_=true;
    int nativeBGRA_=-1;
    std::array<std::array<float,4>,4> parameters_{};
    std::array<std::array<std::byte,4096>,2> constants_{};
    std::array<const std::byte*,2> borrowedConstants_{};
    std::span<const std::byte> executingPayload_;
    const std::byte* ConstantBytes(unsigned binding) const {
        return borrowedConstants_[binding]?borrowedConstants_[binding]:constants_[binding].data();
    }
    void MaterializeConstant(unsigned binding) {
        if(!borrowedConstants_[binding])return;
        std::memcpy(constants_[binding].data(),borrowedConstants_[binding],4096);
        borrowedConstants_[binding]=nullptr;
    }
    std::array<NativeBuffer*,16> streams_{};
    std::array<unsigned,16> offsets_{},strides_{};
    std::vector<VertexAttribute> attributes_;
    std::uint32_t vertexStreamsMask_=0,boundedVertexStreamsMask_=0;
    std::array<std::size_t,16> vertexAttributeEnds_{};
    NativeBuffer* indices_=nullptr;
    NativeShader* vertex_=nullptr;
    NativeShader* fragment_=nullptr;
    std::unordered_set<std::string> reportedRejects_;
    std::uint64_t nextSerial_=1;
    std::unique_ptr<Shader> particleAlpha0Shader_;
    bool particleAlpha0Unavailable_=false,particleAlpha0Creating_=false,particleAlpha0Announced_=false;
    NativeShader* ParticleAlpha0Fragment();
    Viewport viewport_{};
    unsigned renderingAttachments_=0;
    bool initialized_=false,inFrame_=false,recording_=false,rendering_=false,wideIndices_=false,invalid_=false,pending_=false;

    Functions& Vk() {return runtime_->vk;}
    bool RecreateSwapchain(Extent size,bool vsync);
    void RequestSwapchainRecreation(const char* operation,VkResult result) {
        if(!swapchainNeedsRecreation_)
            ::nfs::LogInfo("Vulkan: %s returned %d; recreating presentation swapchain before next frame",operation,result);
        swapchainNeedsRecreation_=true;
    }
    bool Ready() const {return initialized_ && !runtime_->failed;}
    ResourceLookup<NativeImage> imageLookup_;
    ResourceLookup<NativeBuffer> bufferLookup_;
    ResourceLookup<NativeShader> shaderLookup_;
    NativeImage* ImageOf(Image* value) {return imageLookup_.Find(value,runtime_->images,runtime_->imageEpoch);}
    NativeBuffer* BufferOf(Buffer* value) {return bufferLookup_.Find(value,runtime_->buffers,runtime_->bufferEpoch);}
    NativeShader* ShaderOf(Shader* value) {return shaderLookup_.Find(value,runtime_->shaders,runtime_->shaderEpoch);}
    bool Valid(Surface surface) {auto* i=ImageOf(surface.image);return i && i->desc.depth==1 && surface.level<i->desc.levels && surface.layer<i->desc.layers;}
    unsigned Slot(unsigned stage) {return stage<32?stage:32;}
    bool Reject(const char* reason,unsigned key=0,std::uint64_t a=0,std::uint64_t b=0,std::uint64_t c=0) {
        if(reportedRejects_.insert(std::string(reason)+":"+std::to_string(key)).second) {
            const auto* vertex=ShaderOf(vertex_);const auto* fragment=ShaderOf(fragment_);
            const auto* colour=ImageOf(colour_.image);const auto* depth=ImageOf(depth_.image);
            ::nfs::LogWarn("Vulkan draw rejected: %s key=%u details=[%llu,%llu,%llu] VS=%llu PS=%llu colour=%p format=%u extent=%ux%u level=%u layer=%u samples=%u depth=%p format=%u extent=%ux%u level=%u layer=%u samples=%u viewport=%ux%u",
                reason,key,static_cast<unsigned long long>(a),static_cast<unsigned long long>(b),static_cast<unsigned long long>(c),
                static_cast<unsigned long long>(vertex?vertex->serial:0),static_cast<unsigned long long>(fragment?fragment->serial:0),
                static_cast<const void*>(colour),colour?static_cast<unsigned>(colour->desc.format):0,colour?colour->desc.size.width:0,colour?colour->desc.size.height:0,colour_.level,colour_.layer,colour?colour->desc.samples:0,
                static_cast<const void*>(depth),depth?static_cast<unsigned>(depth->desc.format):0,depth?depth->desc.size.width:0,depth?depth->desc.size.height:0,depth_.level,depth_.layer,depth?depth->desc.samples:0,
                viewport_.width,viewport_.height);
        }
        return false;
    }
    bool FlushDraws(bool closing=false);
    void CaptureObjectAdmission(bool objectIndirect);
    bool CaptureTextureDraw(bool indexed,unsigned first,unsigned count,int base);
    void FinishTextureDraw(bool indexed,unsigned first,unsigned count,int base);
    bool QueueDraw(bool indexed,unsigned first,unsigned count,int base=0);
    void BeginDrawRendering(bool secondary) {
        if(!renderingBegun_) {
            auto info=drawRenderingInfo_;
            info.flags=secondary?VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT:0;
            Vk().CmdBeginRendering(command_,&info);
            renderingBegun_=true;
        }
        if(occlusionQuery_&&!occlusionQuery_->begun) {
            Vk().CmdBeginQuery(command_,occlusionQuery_->pool,0,VK_QUERY_CONTROL_PRECISE_BIT);
            occlusionQuery_->begun=true;
        }
    }
    void StopRendering() {
        if(rendering_) {
            if(!FlushDraws(true))runtime_->failed=true;
            if(renderingBegun_)Vk().CmdEndRendering(command_);
            rendering_=renderingBegun_=false;
            EndGpuRange(gpuQueries_.renderingRange);gpuQueries_.renderingRange=-1;
        }
    }
    bool StartCommand() {
        chunkDraws_=0;
        ++preparationRevision_;
        lastDescriptor_=boundDescriptor_=VK_NULL_HANDLE;
        uniformDescriptor_=boundUniformDescriptor_=VK_NULL_HANDLE;
        // Image destruction drains commands before releasing views. Resolved
        // pointers expire here; descriptor keys also carry the resource epoch.
        sampledCache_={};
        snapshotCache_={};
        pipelineDirty_=true;
        boundPipeline_=VK_NULL_HANDLE;boundVertexBuffers_.fill(VK_NULL_HANDLE);
        boundIndexBuffer_=VK_NULL_HANDLE;boundViewportValid_=boundScissorValid_=false;
        if(!WaitCompletion(SyncReason::CommandReuse))return false;
        if(!Result(Vk().ResetCommandBuffer(command_,0),"reset command"))return false;
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        recording_=Result(Vk().BeginCommandBuffer(command_,&begin),"begin command");
        if(!recording_)return false;
        commandEpoch_=++nextCommandEpoch_;
        BeginGpuRecording();
        // Post-present clears belong to the next command stream. Recording them
        // here leaves the CPU free to prepare that frame while the GPU finishes.
        auto clears=std::move(deferredClears_);
        deferredClears_.clear();
        const auto colour=colour_,depth=depth_;
        const auto srgb=pipeline_.blend.srgbWrite;
        bool ok=true;
        for(const auto& clear:clears) {
            StopRendering();colour_=clear.colourTarget;depth_=clear.depthTarget;pipeline_.blend.srgbWrite=clear.srgb;
            if(!ClearRectangles(clear.rectangles,clear.flags,clear.colour,clear.depth,clear.stencil)){ok=false;break;}
        }
        if(!clears.empty())StopRendering();
        colour_=colour;depth_=depth;pipeline_.blend.srgbWrite=srgb;
        if(!ok)runtime_->failed=true;
        return ok;
    }
    void RecordWait(SyncReason reason,const GpuQueries& queries,PerfClock::time_point started,bool spare) {
        if(!captureEnabled_)return;
        const auto now=PerfClock::now();
        const double ms=std::chrono::duration<double,std::milli>(now-started).count();
        auto& s=capture_.sync[static_cast<unsigned>(reason)];++s.waits;s.waitMs+=ms;
        if(waitSamples_ || now-lastWaitSample_>=std::chrono::seconds(1)) {
            ::nfs::LogInfo("GPU capture wait: caller_frame=%llu pending_frame=%llu submission=%llu reason=%s origin=%s spare=%u cpu=%.3f ms",
                static_cast<unsigned long long>(captureFrame_.frame),static_cast<unsigned long long>(queries.submittedFrame.frame),
                static_cast<unsigned long long>(queries.serial),SyncName(reason),SyncName(queries.submittedReason),spare,ms);
            if(waitSamples_)--waitSamples_;
            lastWaitSample_=now;
        }
    }
    bool WaitCompletion(SyncReason reason=SyncReason::Unknown) {
        if(!pending_)return true;
        VkResult result;
        const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
        {PerfTimer timer{perf_.waitMs,&perf_.intervalWaitMs,CollectPresentTiming()?&presentWaitNs_:nullptr};result=Vk().WaitForFences(runtime_->device,1,&fence_,VK_TRUE,~std::uint64_t(0));}
        RecordWait(reason,gpuQueries_,started,false);
        if(!Result(result,"wait frame")) {
            runtime_->failed=true;return false;
        }
        for(unsigned i=0;i<chunkPrefixCount_;++i)CollectGpuQueries(chunkPrefixes_[i].queries);
        CollectGpuQueries(gpuQueries_);
        completedCommandEpoch_=std::max(completedCommandEpoch_,fenceEpoch_);
        pending_=prefixPending_=false;return true;
    }
    bool Submit(VkSemaphore wait=VK_NULL_HANDLE,VkSemaphore signal=VK_NULL_HANDLE,bool waitCompletion=true,
                SyncReason reason=SyncReason::Unknown,bool prefix=false,VkFence prefixFence=VK_NULL_HANDLE) {
        const auto failed=[&] {
            if(prefix || prefixPending_)runtime_->failed=true;
            return false;
        };
        if(prefix && (!recording_ || pending_))return false;
        if(!recording_ && (pending_ || !prefixPending_))return WaitCompletion(reason);
        const bool recorded=recording_;
        if(recorded)StopRendering();
        recording_=false;
        if(runtime_->failed)return false;
        if(recorded) {
            EndGpuRange(gpuQueries_.submissionRange);gpuQueries_.submissionRange=-1;
            if(!Result(Vk().EndCommandBuffer(command_),"end command"))return failed();
        }
        if(!prefix && !Result(Vk().ResetFences(runtime_->device,1,&fence_),"reset fence"))return failed();
        // The only semaphore wait here acquires the swapchain image for a transfer.
        const VkPipelineStageFlags stage=VK_PIPELINE_STAGE_TRANSFER_BIT;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=recorded?1u:0u;submit.pCommandBuffers=recorded?&command_:nullptr;
        if(wait){submit.waitSemaphoreCount=1;submit.pWaitSemaphores=&wait;submit.pWaitDstStageMask=&stage;}
        if(signal){submit.signalSemaphoreCount=1;submit.pSignalSemaphores=&signal;}
        const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
        // Even a failed queue operation must conservatively retain an unfenced
        // prefix until the failure drain/shutdown wait establishes completion.
        if(prefix)prefixPending_=true;
        if(!Result(Vk().QueueSubmit(runtime_->queue,1,&submit,prefix?prefixFence:fence_),"submit"))return failed();
        if(captureEnabled_) {
            auto& s=capture_.sync[static_cast<unsigned>(reason)];++s.submits;
            s.submitMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();
            if(!recorded) {
                // An empty fence seal owns no timestamp commands. Do not tag a
                // completed recording's old ranges as this submission's work.
                gpuQueries_.used=gpuQueries_.dropped=0;
                gpuQueries_.submissionRange=gpuQueries_.renderingRange=-1;
                gpuQueries_.ownerFirst=gpuQueries_.ownerLast={};
                gpuQueries_.ownerPass=perf::Pass::Unknown;
                gpuQueries_.ownerTagged=gpuQueries_.ownerMixed=gpuQueries_.passMixed=false;
            }
            gpuQueries_.serial=++nextSubmission_;
            gpuQueries_.submittedFrame=gpuQueries_.ownerTagged?gpuQueries_.ownerFirst:captureFrame_;
            gpuQueries_.submittedCaller=captureFrame_;
            gpuQueries_.submittedReason=reason;gpuQueries_.submittedAt=started;gpuQueries_.submitted=true;
        }
        ++perf_.submits;
        if(!prefix){pending_=true;fenceEpoch_=commandEpoch_;}
        return prefix || !waitCompletion || WaitCompletion(reason);
    }
    bool Drain(SyncReason reason=SyncReason::Unknown) {
        const auto failed=[&] {
            const bool prefix=prefixPending_ || spareFrame_.prefixPending;
            if(prefix)runtime_->failed=true;
            if(prefix && !failedPrefixIdle_) {
                // Image destruction calls Drain before releasing Vulkan views.
                // A failed tail cannot leave its unfenced prefix using them.
                const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
                const auto result=Vk().DeviceWaitIdle(runtime_->device);
                if(captureEnabled_) {auto& s=capture_.sync[static_cast<unsigned>(reason)];
                    ++s.idles;s.idleMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();}
                failedPrefixIdle_=result==VK_SUCCESS;
                Result(result,"failed chunk drain");
            }
            return false;
        };
        // Owned payloads never retain a caller address or a frame query index.
        if(ownedExposure_.pending && !WaitOwnedExposureReadback())return failed();
        // Resource retirement never writes through a retained caller address.
        if(readbackTicket_.pending && !FinishReadbackTicket(true))return failed();
        const bool resume=inFrame_;
        if(!recording_ && !deferredClears_.empty() && !StartCommand())return failed();
        if(!Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,true,reason))return failed();
        if(spareFrame_.pending) {
            const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
            VkResult result;
            {PerfTimer timer{perf_.waitMs,&perf_.intervalWaitMs,CollectPresentTiming()?&presentWaitNs_:nullptr};result=Vk().WaitForFences(runtime_->device,1,&spareFrame_.fence,VK_TRUE,~std::uint64_t(0));}
            RecordWait(reason,spareFrame_.gpuQueries,started,true);
            if(!Result(result,"wait spare frame")) {
                runtime_->failed=true;
                return failed();
            }
            for(unsigned i=0;i<spareFrame_.chunkPrefixCount;++i)
                CollectGpuQueries(spareFrame_.chunkPrefixes[i].queries);
            CollectGpuQueries(spareFrame_.gpuQueries);
            completedCommandEpoch_=std::max(completedCommandEpoch_,spareFrame_.fenceEpoch);
            spareFrame_.pending=spareFrame_.prefixPending=false;
        }
        if(spareFrame_.prefixPending)return failed();
        if(resume && !StartCommand())return failed();
        return true;
    }
    bool Record(const std::function<void(VkCommandBuffer)>& operation) {
        if(!Ready())return false;
        if(!recording_ && !StartCommand())return false;
        StopRendering();if(runtime_->failed)return false;
        CaptureWork();operation(command_);
        return !runtime_->failed;
    }
    struct ImageBarrierScope {
        VkImageLayout layout;
        VkPipelineStageFlags stage;
        VkAccessFlags access;
    };
    void Barrier(VkImage image,VkImageSubresourceRange range,ImageBarrierScope source,ImageBarrierScope destination) {
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.srcAccessMask=source.access;barrier.dstAccessMask=destination.access;
        barrier.oldLayout=source.layout;barrier.newLayout=destination.layout;
        barrier.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.image=image;barrier.subresourceRange=range;
        Vk().CmdPipelineBarrier(command_,source.stage,destination.stage,0,0,nullptr,0,nullptr,1,&barrier);
        ++perf_.barriers;
    }
    static constexpr VkPipelineStageFlags imageReadStages_=VK_PIPELINE_STAGE_VERTEX_SHADER_BIT|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_TRANSFER_BIT;
    static constexpr VkAccessFlags imageReadMask_=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_TRANSFER_READ_BIT;
    static constexpr VkPipelineStageFlags depthStages_=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    static constexpr VkAccessFlags depthMask_=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    static VkImageMemoryBarrier ImageDependency(const NativeImage& image,VkAccessFlags destination) {
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.srcAccessMask=image.accessMask;
        barrier.dstAccessMask=image.access==ImageAccess::Unknown?VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT:destination;
        barrier.oldLayout=barrier.newLayout=VK_IMAGE_LAYOUT_GENERAL;
        barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.image=image.image;
        barrier.subresourceRange={Describe(image.desc.format).aspect,0,image.desc.levels,0,image.desc.layers};
        return barrier;
    }
    static VkPipelineStageFlags ImageDestinationStages(const NativeImage& image,VkPipelineStageFlags stages) {
        return image.access==ImageAccess::Unknown?VK_PIPELINE_STAGE_ALL_COMMANDS_BIT:stages;
    }
    static void RememberImageAccess(NativeImage& image,ImageAccess access,VkPipelineStageFlags stages,VkAccessFlags mask) {
        if(access==ImageAccess::Read) {
            // Keep the prior writer (including Unknown) and every reader until
            // the next write orders them all. Context/chunk switches retain it.
            image.accessStages|=stages;image.accessMask|=mask;
        } else {
            // A full-image dependency precedes the actual write operation.
            // Older available values survive in untouched texels/subresources;
            // the new writer connects the next full-image dependency chain.
            image.depthOneStencilZero=false;
            if(image.ownedSerial && image.ownedWriteRevision!=std::numeric_limits<std::uint64_t>::max())
                ++image.ownedWriteRevision;
            image.accessStages=stages;image.accessMask=mask;
            // A cached set of shader reads is valid only until the next write,
            // including attachment writes and writes through another context.
            // Saturation permanently disables that cache instead of wrapping.
            if(image.owner->imageWriteEpoch!=std::numeric_limits<std::uint64_t>::max())
                ++image.owner->imageWriteEpoch;
        }
        image.access=access;
    }
    bool UseImage(NativeImage& image,ImageAccess access,VkPipelineStageFlags stages,VkAccessFlags mask) {
        if(runtime_->failed)return false;
        if(image.access!=ImageAccess::Read || access!=ImageAccess::Read) {
            StopRendering();if(runtime_->failed)return false;
            // Read/read stays barrier-free even when a later reader introduces
            // another stage, so the first dependency covers all supported reads.
            const auto barrier=ImageDependency(image,access==ImageAccess::Read?imageReadMask_:mask);
            Vk().CmdPipelineBarrier(command_,image.accessStages,ImageDestinationStages(image,access==ImageAccess::Read?imageReadStages_:stages),
                                    0,0,nullptr,0,nullptr,1,&barrier);
            ++perf_.barriers;
        }
        RememberImageAccess(image,access,stages,mask);
        return true;
    }
    NativeImage* SampledImage(unsigned slot) {
        const bool used=vertex_->sampled[slot] || fragment_->sampled[slot];
        const bool cube=vertex_->cube[slot] || fragment_->cube[slot];
        const bool volume=vertex_->volume[slot] || fragment_->volume[slot];
        auto& cached=sampledCache_[slot];
        if(cached.valid && cached.used==used && cached.cube==cube && cached.volume==volume)return cached.image;
        auto* image=used?ImageOf(textures_[slot]):nullptr;
        if(!image)image=volume?whiteVolume_.get():cube?whiteCube_.get():white_.get();
        cached={};cached.image=image;cached.used=used;cached.cube=cube;cached.volume=volume;cached.valid=true;
        cached.depth=image && (Describe(image->desc.format).aspect&VK_IMAGE_ASPECT_DEPTH_BIT);
        return image;
    }
    bool BeginRendering(unsigned clearFlags=0,bool secondary=false);
    unsigned RawObjectBankBytes() const {
        // Bound only the wrapped VS instance bank by the physical-device limit.
        return std::min(65536u,runtime_->properties.limits.maxUniformBufferRange)&~15u;
    }
    bool NativeBGRA() {
        if(nativeBGRA_<0) {
            const auto& properties=runtime_->FormatProperties(VK_FORMAT_B8G8R8A8_UNORM);
            nativeBGRA_=(properties.bufferFeatures&VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT)!=0;
        }
        return nativeBGRA_!=0;
    }
    BufferSlice ArenaSlice(FrameArena& arena,std::size_t size,std::size_t alignment,std::size_t chunk,VkBufferUsageFlags usage,std::size_t accessible=0,bool grow=true) {
        if(!size || !alignment)return {};
        // Uniform descriptors retain the full bank range, but only the proven
        // shader-read prefix occupies immutable storage. Its unused tail may
        // overlap a later slice, provided the full range fits the allocation.
        accessible=std::max(accessible,size);
        for(std::size_t i=arena.current;i<arena.blocks.size();++i) {
            auto& block=arena.blocks[i];
            const auto remaining=block.allocation->size-block.used;
            const auto padding=std::has_single_bit(alignment)?
                ((-block.used)&(alignment-1)):(alignment-block.used%alignment)%alignment;
            if(padding>remaining || accessible>remaining-padding)continue;
            const auto offset=block.used+padding;
            block.used=offset+size;arena.current=i;
            return {block.allocation.get(),offset};
        }
        // Optional bulk reservations must not introduce a speculative Vulkan
        // allocation or change the original per-group failure path.
        if(!grow)return {};
        auto allocation=AllocateBuffer(runtime_,std::max(accessible,chunk),usage);
        if(!allocation)return {};
        auto* result=allocation.get();
        arena.blocks.push_back({std::move(allocation),size});arena.current=arena.blocks.size()-1;
        return {result,0};
    }
    void ResetImageUploads() {
        // Called only after submitted commands complete. Keep mapped blocks for
        // later batches; a larger live frame may temporarily exceed this cache.
        constexpr VkDeviceSize retainedLimit=16ull*1024*1024;
        constexpr std::size_t retainedBlocks=2;
        VkDeviceSize retained=0;
        std::size_t count=0;
        std::erase_if(imageUploadArena_.blocks,[&](auto& block) {
            if(count==retainedBlocks || block.allocation->memorySize>retainedLimit-retained)return true;
            retained+=block.allocation->memorySize;++count;block.used=0;return false;
        });
        imageUploadArena_.current=0;imageUploadBytes_=0;
    }
    PersistentSnapshot PersistentSlice(std::size_t size) {
        // Live versions remain immutable. Only this context's completed retired
        // ranges can be reused; another frame context owns separate pages.
        constexpr auto usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT|
                             VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        if(!size)return {};
        for(auto& page:persistentPages_) {
            std::size_t reusedOffset=0;
            if(TakePersistentRange(page.freeRanges,size,reusedOffset))
                return {page.allocation,{page.allocation.get(),reusedOffset},size};
            const auto padding=(-page.used)&std::size_t{15};
            const auto remaining=page.allocation->size-page.used;
            if(padding>remaining || size>remaining-padding)continue;
            const auto offset=page.used+padding;page.used=offset+size;
            return {page.allocation,{page.allocation.get(),offset},size};
        }
        const auto remaining=snapshotCacheLimit_-snapshotCacheBytes_;
        const auto bytes=std::max(size,snapshotPageBytes_);
        if(bytes>remaining)return {};
        auto allocation=AllocateBuffer(runtime_,bytes,usage,remaining,true);
        if(!allocation)return {};
        snapshotCacheBytes_+=allocation->memorySize;
        std::shared_ptr<Allocation> page=std::move(allocation);
        persistentPages_.push_back({page,size});
        return {page,{page.get(),0},size};
    }
    const BufferSlice* Snapshot(NativeBuffer& buffer,int stream=-1,std::size_t prefix=0) {
        const bool convert=stream>=0 && !NativeBGRA();
        auto& cached=snapshotCache_[stream<0?16:stream];
        const unsigned offset=convert?offsets_[stream]:0,stride=convert?strides_[stream]:0;
        const auto revision=convert?vertexLayoutRevision_:0;
        // Prefix slices keep buffer origin zero. Full and converted requests
        // must never reuse a slice whose initialized coverage is too short.
        const bool ownerNative=!convert && buffer.owner.get()==runtime_.get();
        const auto requiredBytes=ownerNative && stream>=0 && buffer.version!=buffer.completedVersion &&
            prefix && prefix<buffer.size?prefix:buffer.size;
        if(cached.valid && cached.coveredBytes>=requiredBytes && cached.serial==buffer.serial && cached.version==buffer.version &&
           cached.convert==convert && cached.offset==offset && cached.stride==stride && cached.layoutRevision==revision) {
            ++perf_.snapshotFastHits;perf_.geometryReused+=buffer.size;return &cached.slice;
        }
        const auto remember=[&](const BufferSlice& slice,std::size_t coveredBytes) {
            cached={buffer.serial,buffer.version,revision,offset,stride,convert,true,slice,coveredBytes};
            if(ownerNative)
                buffer.readyNativeSnapshot={snapshotEpoch_,buffer.version,slice,coveredBytes};
            if(!convert && coveredBytes==buffer.size && buffer.size>=65536)
                buffer.recentSnapshot={snapshotEpoch_,buffer.version,slice,coveredBytes};
            return &cached.slice;
        };
        // Same-owner native bytes are shared by every stream in this epoch.
        // Keep the previous-version delta/patch record independent of this slot.
        if(ownerNative && buffer.readyNativeSnapshot.epoch==snapshotEpoch_ &&
           buffer.readyNativeSnapshot.version==buffer.version &&
           buffer.readyNativeSnapshot.coveredBytes>=requiredBytes) {
            perf_.geometryReused+=buffer.size;
            const auto slice=buffer.readyNativeSnapshot.slice;
            cached={buffer.serial,buffer.version,revision,offset,stride,convert,true,slice,buffer.readyNativeSnapshot.coveredBytes};
            if(buffer.readyNativeSnapshot.coveredBytes==buffer.size && buffer.size>=65536)
                buffer.recentSnapshot={snapshotEpoch_,buffer.version,slice,buffer.size};
            return &cached.slice;
        }
        // Layout revisions include every attribute offset relevant to BGRA
        // conversion. The native-format path needs no layout identity at all.
        const SnapshotKey key{buffer.serial,buffer.version,revision,
                              convert?static_cast<unsigned>(stream)+1:0,offset,stride};
        // Only completed versions can be promoted into the persistent cache.
        if(buffer.version==buffer.completedVersion) {
            if(auto found=persistentSnapshots_.find(key);found!=persistentSnapshots_.end()) {
                perf_.geometryReused+=buffer.size;return remember(found->second.slice,buffer.size);
            }
        }
        if(auto found=snapshots_.find(key);found!=snapshots_.end()) {
            perf_.geometryReused+=buffer.size;return remember(found->second,buffer.size);
        }
        constexpr auto usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT|
                             VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        // Partial slices live only in slot/owner records and the current arena;
        // full-range hash keys and persistent entries keep their old contract.
        if(requiredBytes<buffer.size) {
            const auto slice=ArenaSlice(snapshotArena_,requiredBytes,16,8u*1024*1024,usage);
            if(!slice.allocation){Reject("snapshot prefix allocation (stream,size,serial)",static_cast<unsigned>(stream),static_cast<unsigned>(stream),requiredBytes,buffer.serial);return nullptr;}
            std::memcpy(static_cast<std::byte*>(slice.allocation->mapped)+slice.offset,buffer.bytes.data(),requiredBytes);
            perf_.geometryUploaded+=requiredBytes;
            return remember(slice,requiredBytes);
        }
        const bool promote=buffer.version==buffer.completedVersion && persistentSnapshots_.size()<snapshotCacheEntries_;
        // Only this context's arena may hold ordered mutable versions. Persistent
        // pages and other contexts retain their immutable snapshot contract.
        if(!promote && !convert && recording_ && buffer.size>=65536 && !(buffer.size%4)) {
            const auto previous=buffer.recentSnapshot;
            std::size_t first=0,last=0;
            if(previous.epoch==snapshotEpoch_ && previous.coveredBytes==buffer.size && buffer.ChangesSince(previous.version,first,last)) {
                first&=~std::size_t{3};last=(last+3)&~std::size_t{3};
                const auto changed=last-first;
                const auto old=previous.slice;
                bool currentArena=false;
                for(const auto& block:snapshotArena_.blocks)
                    if(block.allocation.get()==old.allocation){currentArena=true;break;}
                if(currentArena && changed && changed<=buffer.size/8 && last<=buffer.size &&
                   old.offset<=old.allocation->size && buffer.size<=old.allocation->size-old.offset) {
                    const auto patch=ArenaSlice(snapshotArena_,changed,4,8u*1024*1024,usage);
                    if(patch.allocation && patch.offset<=patch.allocation->size && changed<=patch.allocation->size-patch.offset &&
                       (patch.allocation!=old.allocation || patch.offset+changed<=old.offset || old.offset+buffer.size<=patch.offset)) {
                        std::memcpy(static_cast<std::byte*>(patch.allocation->mapped)+patch.offset,buffer.bytes.data()+first,changed);
                        // Execute every prepared old-version draw before ordering
                        // its GPU reads ahead of this write, including prefixes.
                        StopRendering();
                        if(runtime_->failed)return nullptr;
                        VkBufferMemoryBarrier before{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
                        before.srcAccessMask=VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT|VK_ACCESS_INDEX_READ_BIT|
                                             VK_ACCESS_TRANSFER_READ_BIT|VK_ACCESS_TRANSFER_WRITE_BIT;
                        before.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
                        before.srcQueueFamilyIndex=before.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
                        before.buffer=old.allocation->buffer;before.offset=old.offset+first;before.size=changed;
                        Vk().CmdPipelineBarrier(command_,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT|VK_PIPELINE_STAGE_TRANSFER_BIT,
                            VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,1,&before,0,nullptr);
                        const VkBufferCopy update{patch.offset,old.offset+first,changed};
                        Vk().CmdCopyBuffer(command_,patch.allocation->buffer,old.allocation->buffer,1,&update);
                        VkBufferMemoryBarrier after=before;
                        after.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
                        after.dstAccessMask=VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT|VK_ACCESS_INDEX_READ_BIT|VK_ACCESS_TRANSFER_READ_BIT;
                        Vk().CmdPipelineBarrier(command_,VK_PIPELINE_STAGE_TRANSFER_BIT,
                            VK_PIPELINE_STAGE_VERTEX_INPUT_BIT|VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,1,&after,0,nullptr);
                        perf_.barriers+=2;perf_.geometryUploaded+=changed;perf_.geometryReused+=buffer.size-changed;
                        ++perf_.geometryPatches;perf_.geometryPatchBytes+=changed;perf_.geometryPatchSaved+=buffer.size-changed;
                        // Upload versions are monotonic. Historical keys cannot
                        // be requested again; already prepared users were flushed.
                        return remember(snapshots_.emplace(key,old).first->second,buffer.size);
                    }
                }
            }
        }
        // Fallback materializes a complete new snapshot. Live persistent slices
        // remain immutable; arena snapshots may qualify for a later patch.
        PersistentSnapshot persistent;
        if(promote)
            persistent=PersistentSlice(buffer.size);
        const auto slice=persistent.allocation?persistent.slice:
            ArenaSlice(snapshotArena_,buffer.size,16,8u*1024*1024,usage);
        if(!slice.allocation){Reject("snapshot allocation (stream,size,serial)",static_cast<unsigned>(stream),static_cast<unsigned>(stream),buffer.size,buffer.serial);return nullptr;}
        auto* bytes=static_cast<std::byte*>(slice.allocation->mapped)+slice.offset;
        bool copied=false;
        if(!convert && recording_ && buffer.size>=65536 && !(buffer.size%4)) {
            const auto& previous=buffer.recentSnapshot;
            std::size_t first=0,last=0;
            if(previous.epoch==snapshotEpoch_ && previous.coveredBytes==buffer.size && buffer.ChangesSince(previous.version,first,last)) {
                first&=~std::size_t{3};last=(last+3)&~std::size_t{3};
                const auto changed=last-first;
                if(changed<=buffer.size/8) {
                    const auto patch=ArenaSlice(snapshotArena_,changed,4,8u*1024*1024,usage);
                    if(patch.allocation) {
                        std::memcpy(static_cast<std::byte*>(patch.allocation->mapped)+patch.offset,
                                    buffer.bytes.data()+first,changed);
                        StopRendering();
                        // Earlier versions stay immutable. A prior delta may
                        // itself have been produced by a transfer in this stream.
                        VkMemoryBarrier before{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
                        before.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;before.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
                        Vk().CmdPipelineBarrier(command_,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                0,1,&before,0,nullptr,0,nullptr);
                        const auto& old=previous.slice;
                        std::array<VkBufferCopy,2> regions{};unsigned count=0;
                        if(first)regions[count++]={old.offset,slice.offset,first};
                        if(last<buffer.size)regions[count++]={old.offset+last,slice.offset+last,buffer.size-last};
                        Vk().CmdCopyBuffer(command_,old.allocation->buffer,slice.allocation->buffer,count,regions.data());
                        const VkBufferCopy update{patch.offset,slice.offset+first,changed};
                        Vk().CmdCopyBuffer(command_,patch.allocation->buffer,slice.allocation->buffer,1,&update);
                        VkMemoryBarrier after{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
                        after.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
                        after.dstAccessMask=VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT|VK_ACCESS_INDEX_READ_BIT;
                        Vk().CmdPipelineBarrier(command_,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
                                                0,1,&after,0,nullptr,0,nullptr);
                        perf_.barriers+=2;perf_.geometryUploaded+=changed;perf_.geometryReused+=buffer.size-changed;
                        ++perf_.geometryDeltas;perf_.geometryCopied+=buffer.size-changed;
                        if(captureEnabled_) {
                            perf_.geometryDeltaPatch+=changed;
                            unsigned bin=0;
                            while(bin<perf_.geometryDeltaBinCount &&
                                  (perf_.geometryDeltaBins[bin].serial!=buffer.serial || perf_.geometryDeltaBins[bin].size!=buffer.size))++bin;
                            if(bin==perf_.geometryDeltaBins.size()) {
                                ++perf_.geometryDeltaOverflow;perf_.geometryDeltaOverflowPatch+=changed;
                                perf_.geometryDeltaOverflowCopied+=buffer.size-changed;
                            } else {
                                if(bin==perf_.geometryDeltaBinCount) {
                                    ++perf_.geometryDeltaBinCount;
                                    perf_.geometryDeltaBins[bin].serial=buffer.serial;perf_.geometryDeltaBins[bin].size=buffer.size;
                                }
                                auto& b=perf_.geometryDeltaBins[bin];++b.count;b.patchBytes+=changed;b.copiedBytes+=buffer.size-changed;
                                unsigned origin=2;
                                for(const auto& block:snapshotArena_.blocks)if(block.allocation.get()==old.allocation){origin=0;break;}
                                if(origin==2)for(const auto& page:persistentPages_)if(page.allocation.get()==old.allocation){origin=1;break;}
                                ++b.origins[origin];
                            }
                        }
                        copied=true;
                    }
                }
            }
        }
        if(!copied) {
            std::memcpy(bytes,buffer.bytes.data(),buffer.size);
            perf_.geometryUploaded+=buffer.size;
        }
        if(convert)for(const auto& attribute:attributes_)if(attribute.stream==static_cast<unsigned>(stream) && attribute.bgra) {
            if(!strides_[stream]){RetirePersistentSlice(persistent,false);Reject("snapshot BGRA zero stride",stream,buffer.serial);return nullptr;}
            for(std::size_t pos=static_cast<std::size_t>(offsets_[stream])+attribute.offset;pos+4<=buffer.size;pos+=strides_[stream])std::swap(bytes[pos],bytes[pos+2]);
        }
        if(persistent.allocation) {
            const auto [entry,inserted]=persistentSnapshots_.emplace(key,persistent);
            if(!inserted)RetirePersistentSlice(persistent,false);
            return remember(entry->second.slice,buffer.size);
        }
        return remember(snapshots_.emplace(key,slice).first->second,buffer.size);
    }
    VkSampler Sampler(unsigned slot,bool depth);
    VkDescriptorSet Descriptors();
    VkDescriptorSet AllocateDescriptor(bool uniforms) {
        auto& pools=uniforms?uniformDescriptorPools_:descriptorPools_;
        auto& poolIndex=uniforms?uniformDescriptorPoolIndex_:descriptorPoolIndex_;
        auto& setIndex=uniforms?uniformDescriptorSetIndex_:descriptorSetIndex_;
        if(poolIndex==pools.size()) {
            const VkDescriptorPoolSize size=uniforms?
                VkDescriptorPoolSize{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,3*setsPerPool_}:
                VkDescriptorPoolSize{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,32*setsPerPool_};
            VkDescriptorPoolCreateInfo create{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
            create.maxSets=setsPerPool_;create.poolSizeCount=1;create.pPoolSizes=&size;
            DescriptorBatch batch;
            if(!Result(Vk().CreateDescriptorPool(runtime_->device,&create,nullptr,&batch.pool),"descriptor pool"))return VK_NULL_HANDLE;
            std::array<VkDescriptorSetLayout,setsPerPool_> layouts;
            layouts.fill(uniforms?uniformDescriptorLayout_:descriptorLayout_);
            VkDescriptorSetAllocateInfo allocate{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
            allocate.descriptorPool=batch.pool;allocate.descriptorSetCount=setsPerPool_;allocate.pSetLayouts=layouts.data();
            if(!Result(Vk().AllocateDescriptorSets(runtime_->device,&allocate,batch.sets.data()),"descriptor set batch")) {
                Vk().DestroyDescriptorPool(runtime_->device,batch.pool,nullptr);return VK_NULL_HANDLE;
            }
            pools.push_back(batch);
            runtime_->descriptorPoolCount=descriptorPools_.size()+uniformDescriptorPools_.size();
        }
        const auto set=pools[poolIndex].sets[setIndex++];
        if(setIndex==setsPerPool_){setIndex=0;++poolIndex;}
        return set;
    }
    VkPipeline Pipeline(Primitive primitive);
    struct PreparedPipeline {
        // Every field is initialized by PreparePipeline before admission. Do
        // not clear eight unused packets on a trigger with no ready recipes.
        std::array<VkPipelineShaderStageCreateInfo,2> stages;
        VkPipelineVertexInputStateCreateInfo input;
        VkPipelineInputAssemblyStateCreateInfo assembly;
        VkPipelineViewportStateCreateInfo viewport;
        VkPipelineRasterizationStateCreateInfo raster;
        std::array<VkSampleMask,2> sampleMask;
        VkPipelineMultisampleStateCreateInfo multisample;
        VkPipelineDepthStencilStateCreateInfo depthStencil;
        std::array<VkPipelineColorBlendAttachmentState,2> attachments;
        VkPipelineColorBlendStateCreateInfo blend;
        std::array<VkDynamicState,2> dynamicStates;
        VkPipelineDynamicStateCreateInfo dynamic;
        std::array<VkFormat,2> colourFormats;
        VkPipelineRenderingCreateInfo rendering;
        VkGraphicsPipelineCreateInfo create;
    };
    static_assert(sizeof(PreparedPipeline)<=2048);
    bool PreparePipeline(const detail::VulkanPipelineRecipe& recipe,VkShaderModule vertex,
                         VkShaderModule fragment,PreparedPipeline& prepared);
    VkPipeline BuildPipeline(const detail::VulkanPipelineRecipe& recipe,VkShaderModule vertex,VkShaderModule fragment,std::uint64_t* creationNs=nullptr);
    void WarmPipelines();
    void InvalidatePrewarmRecipes(unsigned stage,std::uint64_t hash);
    VkDescriptorSet UniformDescriptor(const std::array<VkDescriptorBufferInfo,3>& buffers);
    std::vector<std::uint64_t> RecipeKey(const detail::VulkanPipelineRecipe& recipe) const;
    bool Prepare(Primitive primitive,unsigned first=0,unsigned count=0);
    void UniformUpload(unsigned binding,const void* data,std::size_t bytes) {
        if(binding>=2 || bytes>4096){invalid_=true;return;}
        if(!bytes || std::memcmp(ConstantBytes(binding),data,bytes)==0)return;
        const auto pointer=reinterpret_cast<std::uintptr_t>(data),start=reinterpret_cast<std::uintptr_t>(executingPayload_.data());
        if(bytes==4096 && pointer>=start && pointer-start<=executingPayload_.size() && bytes<=executingPayload_.size()-(pointer-start))
            borrowedConstants_[binding]=static_cast<const std::byte*>(data);
        else {MaterializeConstant(binding);std::memcpy(constants_[binding].data(),data,bytes);}
        ++constantVersions_[binding];
    }
    bool CleanupFrame() {
        // Neither slices nor descriptor sets may be recycled while a command
        // buffer still records them or a submitted frame is executing.
        if(recording_ || pending_ || prefixPending_)return false;
        if(!preparedDraws_.empty())return false;
        chunkPrefixCount_=chunkDraws_=0;
        // Run has joined all recording workers, and this context's final fence
        // covers its ordered prefixes too. Each secondary slot is used only
        // once until this boundary; reset the retired pool as one operation.
        for(auto& pool:drawRecordingPools_)if(pool.used) {
            if(!Result(Vk().ResetCommandPool(runtime_->device,pool.pool,0),"reset draw recording pool"))return false;
            pool.used=0;
        }
        // Retain slices through completion of their reads and ordered GPU writes.
        // Drop their pointers before the arena is reset or releases allocations.
        cachedUniforms_={};
        cachedUniformLengths_={};
        lastDescriptor_=boundDescriptor_=VK_NULL_HANDLE;
        uniformDescriptor_=boundUniformDescriptor_=VK_NULL_HANDLE;
        // Immutable sets survive completed frames; dynamic offsets select new
        // uniform slices. Recycle slots only here, after this context completes.
        if(descriptorCache_.size()>=4096) {
            descriptorCache_.clear();
            descriptorPoolIndex_=descriptorSetIndex_=0;
        }
        if(uniformDescriptorCache_.size()>=4096) {
            uniformDescriptorCache_.clear();
            uniformDescriptorPoolIndex_=uniformDescriptorSetIndex_=0;
        }
        sampledCache_={};
        snapshotCache_={};
        ++snapshotEpoch_;
        ResetImageUploads();snapshots_.clear();
        // Serial keys cannot alias a replacement NativeBuffer at the same address.
        // The live registry is erased by NativeBuffer destruction; only completed
        // commands may release its cached allocations or superseded versions.
        std::erase_if(persistentSnapshots_,[&](const auto& entry) {
            const auto source=runtime_->buffersBySerial.find(entry.first.serial);
            if(source!=runtime_->buffersBySerial.end() && source->second->version==entry.first.version)return false;
            RetirePersistentSlice(entry.second,true);
            return true;
        });
        for(auto& page:persistentPages_) {
            if(page.allocation->size<=std::numeric_limits<std::size_t>::max())
                for(const auto range:page.abandonedRanges)
                    ReturnPersistentRange(page.freeRanges,range,static_cast<std::size_t>(page.allocation->size));
            page.abandonedRanges.clear();
        }
        // Entries hold page ownership. Reclaim an empty page only after this
        // context's commands complete; live versions on other pages stay intact.
        std::erase_if(persistentPages_,[&](const auto& page) {
            if(page.allocation.use_count()!=1)return false;
            snapshotCacheBytes_-=page.allocation->memorySize;return true;
        });
        // Promotion requires a version observed at a completed-frame boundary.
        // A subsequent upload changes version and keeps dynamic data in the arena.
        // Static buffers need no repeated walk at every completed frame. Keep
        // the same completion boundary, visiting only created/uploaded buffers.
        // Serial lookup also tolerates destruction before that boundary.
        for(const auto serial:runtime_->completionDirtyBuffers)
            if(const auto found=runtime_->buffersBySerial.find(serial);found!=runtime_->buffersBySerial.end()) {
                found->second->completedVersion=found->second->version;
                found->second->completionQueued=false;
            }
        runtime_->completionDirtyBuffers.clear();
        // Cached sets retain their pool slots across frames; misses append new
        // immutable sets until the bounded cache is recycled above.
        // Bound storage retained between frames. A larger live frame is valid,
        // but excess and unused blocks are released only after completion.
        constexpr VkDeviceSize retainedLimit=128ull*1024*1024;
        VkDeviceSize retained=0;
        for(auto* arena:{&uniformArena_,&vertexUniformArena_,&snapshotArena_,&indirectArena_}) {
            std::erase_if(arena->blocks,[&](auto& block) {
                if(!block.used || block.allocation->memorySize>retainedLimit-retained) {
                    return true;
                }
                retained+=block.allocation->memorySize;block.used=0;return false;
            });
            arena->current=0;
        }
        return true;
    }
public:
    ~VulkanDevice() override;
    void SetPerfContext(const perf::FrameContext& frame,perf::Pass pass) override {
        if(!captureEnabled_)return;
        captureFrame_=frame;
        capturePass_=static_cast<unsigned>(pass)<passCount_?pass:perf::Pass::Unknown;
    }
    CommandBatchResult ExecuteCommands(std::span<const DeviceCommand> commands,
                                       std::span<const std::byte> payload,
                                       std::span<const DrawStateCommand> states = {}) override {
        executingPayload_=payload;
        const auto result=ExecuteDeviceCommands(*this,commands,payload,states);
        for(unsigned binding=0;binding<2;++binding)MaterializeConstant(binding);
        executingPayload_={};
        return result;
    }
    const char* Name() const override {return name_.c_str();}
    bool AllocationBytes(std::uint64_t& images, std::uint64_t& buffers) const override {
        images = runtime_->imageMemory.bytes;
        buffers = runtime_->bufferMemory.bytes;
        return true;
    }
    bool Initialize(void* window,Extent size,bool vsync) override;
    bool Resize(Extent size,bool vsync) override;
    bool BeginFrame() override;
    bool EndFrame() override {if(RejectOutstandingReadback())return false;if(!Ready() || !inFrame_)return false;StopRendering();inFrame_=false;return true;}
    bool Present() override;
    Surface BackBuffer() override {return {backBuffer_.get()};}
    std::unique_ptr<Image> CreateImage(const ImageDesc& desc) override;
    std::unique_ptr<OcclusionQuery> CreateOcclusionQuery() override;
    bool Upload(Image& image,unsigned level,unsigned layer,const void* bytes,unsigned pitch) override;
    bool Readback(Surface surface,void* bytes,unsigned pitch) override;
    bool BeginReadback(Surface surface,void* bytes,unsigned pitch) override;
    bool FinishReadback() override;
    bool Copy(Surface from,const Rect* source,Surface to,const Rect* destination,bool linear) override;
    // Creation only allocates CPU storage and registers its identity. The
    // threaded wrapper may serialize it between safe batches without flushing
    // older draws; frame/failure boundaries still require normal queue order.
    bool CanCreateBufferAheadOfCommands() const override {return true;}
    std::unique_ptr<Buffer> CreateBuffer(std::size_t size) override {
        if(!Ready() || !size)return {};
        return std::make_unique<NativeBuffer>(runtime_,size,nextSerial_++);
    }
    bool Upload(Buffer& buffer,std::size_t offset,std::span<const std::byte> bytes) override {
        auto* native=BufferOf(&buffer);if(!Ready() || !native || offset>buffer.size || bytes.size()>buffer.size-offset)return false;
        std::memcpy(native->bytes.data()+offset,bytes.data(),bytes.size());
        native->Changed(offset,bytes.size());
        if(!native->completionQueued) {
            runtime_->completionDirtyBuffers.push_back(native->serial);
            native->completionQueued=true;
        }
        return true;
    }
    std::unique_ptr<Shader> CreateShader(const ShaderDesc& desc) override {
        if(!Ready() || desc.code.size()<5 || desc.code[0]!=0x07230203)return {};
        auto shader=std::make_unique<NativeShader>(runtime_,desc.stage,nextSerial_++);
        shader->contentHash=14695981039346656037ull;
        for(const auto word:desc.code)for(unsigned shift=0;shift<32;shift+=8) {
            shader->contentHash^=(word>>shift)&255u;shader->contentHash*=1099511628211ull;
        }
        const auto particleVertex=assets::XboxParticleCode(assets::XboxParticleModule::Vertex);
        const auto particleFragment=assets::XboxParticleCode(assets::XboxParticleModule::Fragment);
        shader->particleAlpha0VertexInput=desc.stage==Stage::Vertex &&
            desc.code.size()==particleVertex.size() &&
            std::equal(desc.code.begin(),desc.code.end(),particleVertex.begin());
        shader->particleAlpha0FragmentInput=desc.stage==Stage::Fragment &&
            desc.code.size()==particleFragment.size() &&
            std::equal(desc.code.begin(),desc.code.end(),particleFragment.begin());
        if(desc.uniformBytes>4096)return {};
        shader->uniformBytes=std::max(desc.uniformBytes,16u);
        if(captureEnabled_)shader->inputUniformBytes=desc.uniformBytes;
        // Reflect image dimensions from the actual SPIR-V type/variable records.
        // Binding numbers are the public native shader contract, not source names.
        std::map<unsigned,unsigned> bindings,pointers,sampledTypes,dimensions,variables,sets;
        for(std::size_t pos=5;pos<desc.code.size();) {
            const unsigned words=desc.code[pos]>>16,op=desc.code[pos]&0xffff;
            if(!words || words>desc.code.size()-pos)return {};
            const auto* a=desc.code.data()+pos;
            shader->vertexIndexIndependent &= VertexIndexIndependentInstruction(op,{a,words});
            // Instance/draw/primitive IDs and shader side effects cannot be
            // merged into an instanced call. Unknown capabilities opt out too.
            // Fragment metadata queries retain the same sampled images across
            // admitted groups. Derivative-dependent ImageQueryLod opts out.
            if((op==71 && words>=4 && a[2]==11 && a[3]!=0 && a[3]!=15 && a[3]!=17 && a[3]!=42) ||
               (op==72 && words>=5 && a[3]==11 && a[4]!=0 && a[4]!=1 && a[4]!=3 && a[4]!=4) ||
               (op==17 && words>=2 && a[1]!=1 && !(desc.stage==Stage::Fragment && a[1]==50)) ||
               op==99 || op==105 || (op>=227 && op<=242)) {
                if(captureEnabled_ && !shader->firstNonInvariantOp) {
                    shader->firstNonInvariantOp=op;
                    shader->firstNonInvariantDetail=op==71?a[3]:op==72?a[4]:op==17?a[1]:0;
                }
                shader->instanceInvariant=false;
            }
            if(op==71 && words>=4 && a[2]==33)bindings[a[1]]=a[3];
            if(op==71 && words>=4 && a[2]==34)sets[a[1]]=a[3];
            if(op==32 && words==4)pointers[a[1]]=a[3];
            if(op==27 && words==3)sampledTypes[a[1]]=a[2];
            if(op==25 && words>=9) {
                if(a[5] || a[6])return {}; // Array and multisample samplers are outside this contract.
                dimensions[a[1]]=a[3];
            }
            if(op==59 && words>=4 && a[3]==0)variables[a[2]]=a[1];
            pos+=words;
        }
        for(const auto& binding:bindings)if(binding.second==0)shader->vertexFloatsDeclared=true;
        for(const auto& [id,type]:variables) {
            const auto binding=bindings.find(id);if(binding==bindings.end())continue;
            if((sets.contains(id) && sets[id]!=0) || binding->second<6 || binding->second>=38)return {};
            const unsigned slot=binding->second-6;
            if((desc.stage==Stage::Vertex && slot>=16) || (desc.stage==Stage::Fragment && slot<16))return {};
            const unsigned dim=dimensions[sampledTypes[pointers[type]]];
            if(dim!=1 && dim!=2 && dim!=3)return {};
            shader->sampled[slot]=true;shader->cube[slot]=dim==3;shader->volume[slot]=dim==2;
            shader->sampledMask|=1u<<slot;
            if(dim==3)shader->cubeMask|=1u<<slot;
            if(dim==2)shader->volumeMask|=1u<<slot;
        }
        // Vulkan stores material images in set 1 and named uniform blocks in
        // set 0. Remapping only descriptor sets preserves shader arithmetic.
        std::vector<std::uint32_t> code(desc.code.begin(),desc.code.end());
        for(std::size_t pos=5;pos<code.size();) {
            const unsigned words=code[pos]>>16,op=code[pos]&0xffff;
            if(op==71 && words>=4 && code[pos+2]==34) {
                const auto found=bindings.find(code[pos+1]);
                if(found!=bindings.end() && found->second>=6 && found->second<38)code[pos+3]=1;
            }
            pos+=words;
        }
        for(const auto& [id,type]:variables) {
            const auto binding=bindings.find(id);
            if(binding==bindings.end() || sets.contains(id))continue;
            // An omitted set means set 0 in the input contract. Insert its
            // explicit material set before the types/constants section.
            std::size_t pos=5;
            while(pos<code.size() && (code[pos]&0xffff)!=19 &&
                  !((code[pos]&0xffff)>=20 && (code[pos]&0xffff)<=39))pos+=code[pos]>>16;
            if(pos==code.size())return {};
            code.insert(code.begin()+pos,{(4u<<16)|71u,id,34u,1u});
        }
        std::vector<std::uint32_t> objects;
        unsigned objectBytes=0,objectStride=0;
        auto objectKind=detail::VulkanObjectShaderKind::None;
        if(desc.stage==Stage::Vertex && shader->instanceInvariant) {
            const auto alignment=runtime_->properties.limits.minUniformBufferOffsetAlignment;
            if(alignment && std::has_single_bit(alignment) && alignment<=2048 &&
               desc.uniformBytes>=16 && desc.uniformBytes<=2048) {
                const unsigned step=std::max(16u,static_cast<unsigned>(alignment));
                const unsigned stride=(desc.uniformBytes+step-1)&~(step-1);
                if(stride<=2048)objectStride=stride;
            }
            objectKind=detail::SelectVulkanObjectShader(code,true,objects,desc.uniformBytes,
                objectBytes,objectStride,objectStride!=0,RawObjectBankBytes());
        }
        if(captureEnabled_)shader->inputObjectStride=objectStride;
        const bool legacyObject=objectKind==detail::VulkanObjectShaderKind::Legacy;
        const bool zeroCopyObject=objectKind==detail::VulkanObjectShaderKind::ZeroCopy;
        if(legacyObject || zeroCopyObject) {
            if(objectBytes<16 || objectBytes>2048 || objectBytes%16)return {};
            code.swap(objects);shader->objectShader=true;
            shader->objectZeroCopy=zeroCopyObject;shader->objectBytes=objectBytes;
            // Zero-copy instances retain the raw prefix already uploaded by
            // Descriptors; only their SPIR-V array stride includes alignment.
            if(legacyObject)shader->uniformBytes=64;
            // The persistent recipe must distinguish the changed input contract.
            shader->contentHash^=legacyObject?0xd8b411e2f746c931ull:
                0x28ecb9a6507d314full ^ (static_cast<std::uint64_t>(objectBytes)<<32) ^
                (static_cast<std::uint64_t>(RawObjectBankBytes())*0x9e3779b97f4a7c15ull);
            ::nfs::LogInfo("Vulkan object shader: serial=%llu, object=%u bytes, maxInstances=%u",
                           static_cast<unsigned long long>(shader->serial),objectBytes,(zeroCopyObject?RawObjectBankBytes():4096u)/objectBytes);
        }
        VkShaderModuleCreateInfo create{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};create.codeSize=code.size()*sizeof(std::uint32_t);create.pCode=code.data();
        const auto moduleResult=Vk().CreateShaderModule(runtime_->device,&create,nullptr,&shader->module);
        // An optional specialization may fall back after a healthy allocation failure,
        // but a lost device must retain the normal failed-device contract.
        if(particleAlpha0Creating_ && moduleResult==VK_ERROR_DEVICE_LOST)runtime_->failed=true;
        if(!Result(moduleResult,"SPIR-V module"))return {};
        CaptureShader(*shader,desc.code,code,desc.uniformBytes);
        // Private lazy specialization is created inside a draw. Resolve its needed
        // pipeline on demand; do not trigger unrelated optional recipe warmup here.
        if(!particleAlpha0Creating_)WarmPipelines();
        return shader;
    }
    void SetTarget(Surface colour,Surface depth) override {
        if(!Ready())return;
        ++preparationRevision_;
        const auto same=[](Surface a,Surface b){return a.image==b.image && a.level==b.level && a.layer==b.layer;};
        if(!same(colour_,colour) || !same(depth_,depth) || auxiliaryColour_.image)StopRendering();
        colour_=colour;depth_=depth;auxiliaryColour_={};
        if((colour.image && (!Valid(colour) || Describe(colour.image->desc.format).aspect!=VK_IMAGE_ASPECT_COLOR_BIT)) ||
           (depth.image && (!Valid(depth) || !(Describe(depth.image->desc.format).aspect & VK_IMAGE_ASPECT_DEPTH_BIT))))invalid_=true;
    }
    void SetViewport(const Viewport& value) override {
        if(std::memcmp(&viewport_,&value,sizeof(value))) {
            ++preparationRevision_;boundViewportValid_=false;
        }
        viewport_=value;
        parameters_[3][0]=value.width?1.f/value.width:0.f;
        parameters_[3][1]=value.height?-1.f/value.height:0.f;
    }
    bool Clear(unsigned flags,unsigned colour,float depth,unsigned stencil) override;
    bool ClearRectangles(std::span<const Rect> rectangles,unsigned flags,unsigned colour,float depth,unsigned stencil) override;
    void SetTexture(unsigned stage,Image* image) override {
        const unsigned slot=Slot(stage);if(slot==32){invalid_=true;return;}
        auto* resolved=ImageOf(image);
        if(textures_[slot]!=resolved){sampledCache_[slot]={};descriptorBindingsDirty_=true;++preparationRevision_;}
        textures_[slot]=resolved;if(image && !resolved)invalid_=true;
    }
    void SetSampler(unsigned stage,const SamplerDesc& sampler) override {
        const unsigned slot=Slot(stage);if(slot>=32){invalid_=true;return;}
        if(SamplerWords(samplerStates_[slot])!=SamplerWords(sampler)){sampledCache_[slot].descriptorValid=false;descriptorBindingsDirty_=true;++preparationRevision_;}
        samplerStates_[slot]=sampler;
    }
    void SetPipelineState(const PipelineState& state) override;
    void SetVertexLayout(std::span<const VertexAttribute> values) override {
        const auto same=[](const VertexAttribute& a,const VertexAttribute& b) {
            return a.stream==b.stream && a.offset==b.offset && a.location==b.location &&
                   a.components==b.components && a.type==b.type && a.normalized==b.normalized && a.bgra==b.bgra;
        };
        if(values.size()==attributes_.size() && std::equal(values.begin(),values.end(),attributes_.begin(),same))return;
        ++preparationRevision_;
        attributes_.assign(values.begin(),values.end());
        vertexStreamsMask_=0;vertexAttributeEnds_={};
        unsigned unknown=0;
        for(const auto& attribute:attributes_)if(attribute.stream<16) {
            const auto bit=1u<<attribute.stream;
            vertexStreamsMask_|=bit;
            unsigned element=0;
            switch(attribute.type) {
            case VertexAttribute::Type::Float:element=4;break;
            case VertexAttribute::Type::Byte:element=1;break;
            case VertexAttribute::Type::Short:case VertexAttribute::Type::Half:element=2;break;
            }
            if(!element || !attribute.components || attribute.components>4 ||
               (attribute.bgra && (attribute.type!=VertexAttribute::Type::Byte || attribute.components!=4 || !attribute.normalized)) ||
               attribute.offset>std::numeric_limits<std::size_t>::max()-attribute.components*element) {
                unknown|=bit;continue;
            }
            vertexAttributeEnds_[attribute.stream]=std::max(vertexAttributeEnds_[attribute.stream],
                static_cast<std::size_t>(attribute.offset)+attribute.components*element);
        }
        boundedVertexStreamsMask_=vertexStreamsMask_&~unknown;
        ++vertexLayoutRevision_;pipelineDirty_=true;pipelineInputDirty_=true;
    }
    void SetVertexStream(unsigned stream,Buffer* buffer,unsigned offset,unsigned stride) override {
        if(stream>=16){invalid_=true;return;}
        auto* resolved=BufferOf(buffer);
        if(streams_[stream]!=resolved || offsets_[stream]!=offset || strides_[stream]!=stride)++preparationRevision_;
        if(strides_[stream]!=stride){pipelineDirty_=true;pipelineInputDirty_=true;}
        streams_[stream]=resolved;offsets_[stream]=offset;strides_[stream]=stride;
        if(buffer && (!streams_[stream] || offset>buffer->size))invalid_=true;
    }
    void SetIndexBuffer(Buffer* buffer,bool wide) override {indices_=BufferOf(buffer);wideIndices_=wide;if(buffer && !indices_)invalid_=true;}
    void SetShaders(Shader* vertex,Shader* fragment) override {
        auto* v=ShaderOf(vertex);auto* f=ShaderOf(fragment);
        if(vertex_!=v || fragment_!=f)++preparationRevision_;
        // Descriptor compatibility depends on declared resources, not shader
        // identity. Read only new live objects, including after address reuse.
        const std::array<std::uint32_t,3> requirements{
            (v?v->sampledMask:0)|(f?f->sampledMask:0),
            (v?v->cubeMask:0)|(f?f->cubeMask:0),
            (v?v->volumeMask:0)|(f?f->volumeMask:0)};
        if(descriptorShaderRequirements_!=requirements)descriptorBindingsDirty_=true;
        descriptorShaderRequirements_=requirements;
        vertex_=v;fragment_=f;
    }
    void SetUniforms(Stage stage,std::span<const std::byte> bytes) override {UniformUpload(static_cast<unsigned>(stage),bytes.data(),bytes.size());}
    bool DrawIndexed(Primitive primitive,int base,unsigned first,unsigned count) override {
        return DrawIndexedRange(primitive,base,first,count,0,0);
    }
    bool DrawIndexedRange(Primitive primitive,int base,unsigned first,unsigned count,
                          unsigned minimumVertex,unsigned vertices) override {
        const unsigned size=wideIndices_?4:2;
        if(!BufferOf(indices_))return Reject("index buffer missing");
        if(first>indices_->size/size || count>indices_->size/size-first)return Reject("index bounds (first,count,capacity)",0,first,count,indices_->size/size);
        if(!Ready() || !inFrame_ || !recording_ || invalid_)return Reject("index snapshot outside valid frame");
        // Readback may Drain: take no arena snapshot until normal preparation resumes.
        if(captureEnabled_ && !CaptureTextureDraw(true,first,count,base))return false;
        auto* snapshot=Snapshot(*indices_);if(!snapshot)return false;
        // Authored D3D bounds are a CPU-copy hint only. Keep all actual index,
        // base and binding parameters; malformed hints retain the full snapshot.
        unsigned vertexFirst=0,vertexCount=0;
        if(count && vertices) {
            const auto rawLast=static_cast<std::uint64_t>(minimumVertex)+vertices-1u;
            const auto low=static_cast<std::int64_t>(base)+minimumVertex;
            const auto high=static_cast<std::int64_t>(base)+static_cast<std::int64_t>(rawLast);
            if(rawLast<=std::numeric_limits<unsigned>::max() && low>=0 && high<=std::numeric_limits<int>::max()) {
                vertexFirst=static_cast<unsigned>(low);vertexCount=vertices;
            }
        }
        if(!Prepare(primitive,vertexFirst,vertexCount))return false;
        const auto buffer=snapshot->allocation->buffer;
        const auto offset=snapshot->offset;
        const auto type=wideIndices_?VK_INDEX_TYPE_UINT32:VK_INDEX_TYPE_UINT16;
        if(boundIndexBuffer_!=buffer || boundIndexOffset_!=offset || boundIndexType_!=type) {
            boundIndexBuffer_=buffer;boundIndexOffset_=offset;boundIndexType_=type;
        }
        return QueueDraw(true,first,count,base);
    }
    bool Draw(Primitive primitive,unsigned first,unsigned count) override {return Prepare(primitive,first,count) && QueueDraw(false,first,count);}
    bool SupportsAuxiliaryColourTarget() const override {
        return initialized_ && runtime_->properties.limits.maxColorAttachments>=2 &&
            runtime_->properties.limits.maxFragmentOutputAttachments>=2;
    }
    bool DrawWithAuxiliaryColourTarget(Surface auxiliary,Primitive primitive,unsigned first,unsigned count) override {
        if(!SupportsAuxiliaryColourTarget() || !Ready() || !inFrame_ || !recording_ || invalid_)
            return Reject("auxiliary colour draw outside valid frame");
        auto* colour=ImageOf(colour_.image);auto* extra=ImageOf(auxiliary.image);
        if(auxiliaryColour_.image || depth_.image || !colour || !extra || colour==extra ||
           colour->image==extra->image || !Valid(colour_) || !Valid(auxiliary) ||
           colour_.level || colour_.layer || auxiliary.level || auxiliary.layer ||
           !colour->desc.target || !extra->desc.target || colour->desc.format!=Format::BGRA8 ||
           extra->desc.format!=Format::BGRA8 || colour->desc.samples!=1 || extra->desc.samples!=1 ||
           colour->desc.size.width!=extra->desc.size.width || colour->desc.size.height!=extra->desc.size.height ||
           pipeline_.blend.srgbWrite || pipeline_.depth.test || pipeline_.stencil.enabled)
            return Reject("auxiliary colour draw target mismatch");
        StopRendering();if(runtime_->failed)return false;
        auxiliaryColour_=auxiliary;++preparationRevision_;pipelineDirty_=true;
        struct Invocation {
            VulkanDevice* device;
            Primitive primitive;
            unsigned first,count;
            bool result=false,completed=false;
        } call{this,primitive,first,count};
        ::nfs::platform::RunWithRuntimeCleanup([](void* value) {
            auto& call=*static_cast<Invocation*>(value);
            call.result=call.device->Draw(call.primitive,call.first,call.count);
            // Close once on the normal path. Native cleanup must never retry a
            // partial draw or allocate while unwinding. C++ exceptions are disabled.
            call.device->StopRendering();
            call.completed=true;
        },[](void* value) noexcept {
            auto& call=*static_cast<Invocation*>(value);
            auto& device=*call.device;
            device.auxiliaryColour_={};
            ++device.preparationRevision_;device.pipelineDirty_=true;
            if(!call.completed)device.runtime_->failed=true;
        },&call);
        return call.result && !runtime_->failed;
    }
};

__attribute__((noinline)) bool VulkanDevice::CaptureTextureDraw(bool indexed,unsigned first,unsigned count,int base) {
    auto* dictionary=shaderDictionary_.get();
    // A failed Snapshot/Prepare must not lend its readback to a later attempt.
    if(dictionary && dictionary->textureCapture && dictionary->textureCapture->pending!=~0u) {
        auto& capture=*dictionary->textureCapture;
        capture.draws[capture.pending]->status=7;
        capture.pending=~0u;
    }
    if(!captureEnabled_ || !dictionary || !dictionary->textureCaptureArmed || !indexed || !count || count>16384 ||
       capturePass_!=perf::Pass::Scene || captureFrame_.profile!=1 || !captureFrame_.frame ||
       !Ready() || !inFrame_ || !recording_ || invalid_)return true;
    // Prepare owns epoch invalidation. Defer this diagnostic until its cache is
    // current, and validate live shaders before reading their private fields.
    if(sampledImageEpoch_!=runtime_->imageEpoch)return true;
    auto* vertex=ShaderOf(vertex_);auto* fragment=ShaderOf(fragment_);
    if(!vertex || !fragment || vertex->stage!=Stage::Vertex || fragment->stage!=Stage::Fragment ||
       vertex->inputUniformBytes!=1424 ||
       !dictionary->Contains(vertex->serial,Stage::Vertex) ||
       !dictionary->Contains(fragment->serial,Stage::Fragment))return true;
    // Object wrapping salts the recipe hash; recognize the original input
    // without changing the hash used by pipelines or retained draw identity.
    auto inputHash=vertex->contentHash;
    if(vertex->objectShader)
        inputHash^=vertex->objectZeroCopy?
            0x28ecb9a6507d314full ^ (static_cast<std::uint64_t>(vertex->objectBytes)<<32) ^
                (static_cast<std::uint64_t>(RawObjectBankBytes())*0x9e3779b97f4a7c15ull):
            0xd8b411e2f746c931ull;
    if(inputHash!=0xa43f65c5b8dd6b95ull)return true;
    // All diagnostic allocation, driver work, clocks and logging stay inside
    // the existing native environment guard. No FP work on the disarmed path.
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment floatingPoint;
    if(!dictionary->textureCapture) {
        // G reserves its host payload independently before arming. Zero budgets
        // refuse capture. Copy once so later debugger writes cannot extend it.
        const unsigned drawBudget=dictionary->textureCaptureDrawBudget;
        const unsigned totalBudget=dictionary->textureCaptureTotalBudget;
        if(drawBudget<sizeof(TextureDrawCapture)+sizeof(TextureCapture) || drawBudget>TextureCapture::drawLimit ||
           totalBudget>TextureCapture::totalLimit || totalBudget<sizeof(TextureCapture) ||
           drawBudget>totalBudget-sizeof(TextureCapture)) {
            dictionary->textureCaptureArmed=false;
            ::nfs::LogInfo("GPU_TEXTURE_CAPTURE incomplete=arm_budget");return true;
        }
        dictionary->textureCapture.reset(new(std::nothrow) TextureCapture);
        if(!dictionary->textureCapture) {
            dictionary->textureCaptureArmed=false;
            ::nfs::LogInfo("GPU_TEXTURE_CAPTURE incomplete=allocation");return true;
        }
        dictionary->textureCapture->bytes=sizeof(TextureCapture);
        dictionary->textureCapture->drawBudget=drawBudget;
        dictionary->textureCapture->totalBudget=totalBudget;
        ::nfs::LogInfo("GPU_TEXTURE_CAPTURE v=1 device=%llu header=%u draw=%u slot=%u subresource=%u draw_budget=%u total_budget=%u (retained GPU readback; G host payload has a separate reserved partition)",
            static_cast<unsigned long long>(dictionary->device),static_cast<unsigned>(sizeof(TextureCapture)),
            static_cast<unsigned>(sizeof(TextureDrawCapture)),static_cast<unsigned>(sizeof(TextureSlotCapture)),
            static_cast<unsigned>(sizeof(TextureSubresourceCapture)),drawBudget,totalBudget);
    }
    auto& capture=*dictionary->textureCapture;
    if(capture.used==capture.draws.size() ||
       (capture.used && !SameFrame(capture.draws[0]->frame,captureFrame_)) ||
       sizeof(TextureDrawCapture)>capture.totalBudget-capture.bytes) {
        dictionary->textureCaptureArmed=false;
        ::nfs::LogInfo("GPU_TEXTURE_CAPTURE stopped=frame_or_limit draws=%u bytes=%u incomplete=1",
            capture.used,static_cast<unsigned>(capture.bytes));return true;
    }
    auto owned=std::unique_ptr<TextureDrawCapture>(new(std::nothrow) TextureDrawCapture);
    if(!owned) {
        dictionary->textureCaptureArmed=false;
        ::nfs::LogInfo("GPU_TEXTURE_CAPTURE incomplete=draw_allocation");return true;
    }
    auto& draw=*owned;
    draw.frame=captureFrame_;draw.vertex=vertex_->serial;draw.fragment=fragment_->serial;
    draw.vertexHash=vertex_->contentHash;draw.fragmentHash=fragment_->contentHash;
    draw.indexed=indexed;draw.first=first;draw.count=count;draw.base=base;
    // Charge the shared header to the first draw as well as the global total.
    draw.bytes=sizeof(TextureDrawCapture)+(capture.used?0:sizeof(TextureCapture));
    capture.bytes+=sizeof(TextureDrawCapture);
    capture.pending=capture.used;capture.draws[capture.used++]=std::move(owned);
    const auto claim=[&](std::size_t bytes) {
        if(bytes>capture.drawBudget-draw.bytes || bytes>capture.totalBudget-capture.bytes) {
            draw.status=3;return false;
        }
        draw.bytes+=bytes;capture.bytes+=bytes;return true;
    };
    // Resolve with the same fallback/dimension selector used by Prepare.
    // Readback restarts commands and clears sampledCache_, so retain only live
    // backend image identities here; final descriptor handles are taken later.
    for(unsigned i=0;i<draw.slots.size();++i) {
        const unsigned slot=16+i;
        auto& output=draw.slots[i];
        if(!(vertex_->sampled[slot] || fragment_->sampled[slot])) {draw.status=2;continue;}
        auto* image=SampledImage(slot);
        if(!image) {draw.status=2;continue;}
        output.image=image;output.handle=image->image;output.description=image->desc;
        std::memcpy(&output.requested,&samplerStates_[slot],sizeof(output.requested));
    }
    for(auto& output:draw.slots) {
        auto* image=output.image;
        if(!image)continue;
        const auto& desc=output.description;
        const auto format=Describe(desc.format);
        if(desc.depth!=1 || desc.samples!=1 || !desc.levels || desc.levels>16 ||
           !desc.layers || desc.layers>6 || !desc.size.width || !desc.size.height ||
           format.aspect!=VK_IMAGE_ASPECT_COLOR_BIT || (!format.bytes && !format.block) ||
           image==ImageOf(colour_.image) || image==ImageOf(depth_.image) || image==ImageOf(auxiliaryColour_.image)) {
            draw.status=2;continue;
        }
        const unsigned subresources=desc.levels*desc.layers;
        if(!claim(sizeof(TextureSubresourceCapture)*subresources))break;
        output.subresources.reset(new(std::nothrow) TextureSubresourceCapture[subresources]);
        if(!output.subresources) {draw.status=4;break;}
        output.count=subresources;output.complete=true;
        for(unsigned layer=0;layer<desc.layers;++layer) {
            for(unsigned level=0;level<desc.levels;++level) {
                auto& sub=output.subresources[layer*desc.levels+level];
                sub.level=level;sub.layer=layer;
                sub.width=std::max(desc.size.width>>level,1u);sub.height=std::max(desc.size.height>>level,1u);
                const std::uint64_t pitch=format.block?((std::uint64_t(sub.width)+3)/4)*format.block:
                    std::uint64_t(sub.width)*format.bytes;
                const std::uint64_t rows=format.block?(std::uint64_t(sub.height)+3)/4:sub.height;
                if(!pitch || pitch>TextureCapture::drawLimit || rows>TextureCapture::drawLimit/pitch ||
                   !claim(static_cast<std::size_t>(pitch*rows))) {
                    draw.status=3;output.complete=false;break;
                }
                sub.pitch=static_cast<unsigned>(pitch);sub.rows=static_cast<unsigned>(rows);
                sub.bytes=sub.pitch*sub.rows;
                sub.data.reset(new(std::nothrow) std::byte[sub.bytes]);
                if(!sub.data) {draw.status=4;output.complete=false;break;}
                if(!Readback({image,level,layer},sub.data.get(),sub.pitch)) {
                    draw.status=5;output.complete=false;dictionary->textureCaptureArmed=false;
                    return !runtime_->failed;
                }
                sub.complete=true;
            }
            if(!output.complete)break;
        }
        if(!output.complete)break;
    }
    return !runtime_->failed;
}

__attribute__((noinline)) void VulkanDevice::FinishTextureDraw(bool indexed,unsigned first,unsigned count,int base) {
    auto* dictionary=shaderDictionary_.get();
    if(!dictionary || !dictionary->textureCapture || dictionary->textureCapture->pending==~0u)return;
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment floatingPoint;
    auto& capture=*dictionary->textureCapture;
    auto& draw=*capture.draws[capture.pending];
    capture.pending=~0u;draw.finished=true;
    if(!SameFrame(draw.frame,captureFrame_) || draw.vertex!=vertex_->serial || draw.fragment!=fragment_->serial ||
       draw.indexed!=indexed || draw.first!=first || draw.count!=count || draw.base!=base) {
        if(!draw.status)draw.status=6;
    }
    for(unsigned i=0;i<draw.slots.size();++i) {
        auto& output=draw.slots[i];const auto& sampled=sampledCache_[16+i];
        output.descriptorMatched=sampled.valid && sampled.descriptorValid && sampled.image==output.image &&
            SamplerWords(output.requested)==SamplerWords(samplerStates_[16+i]);
        if(output.descriptorMatched) {
            output.view=sampled.descriptor.imageView;output.sampler=sampled.descriptor.sampler;
        } else if(!draw.status)draw.status=6;
    }
    draw.complete=draw.status==0 && std::all_of(draw.slots.begin(),draw.slots.end(),
        [](const TextureSlotCapture& slot){return slot.complete && slot.descriptorMatched;});
    if(draw.complete)draw.status=1;
    ::nfs::LogInfo("GPU_TEXTURE_DRAW v=1 device=%llu index=%u owner=%llu,%u,%u,%u vs=%llu fs=%llu indexed=%u first=%u count=%u base=%d bytes=%u total=%u complete=%u status=%u (retained CPU-readable GPU readback, mip/face metadata in ShaderDictionary; G must match this draw before dumping)",
        static_cast<unsigned long long>(dictionary->device),capture.used-1,
        static_cast<unsigned long long>(draw.frame.frame),draw.frame.renderStamp,draw.frame.profile,draw.frame.flowState,
        static_cast<unsigned long long>(draw.vertex),static_cast<unsigned long long>(draw.fragment),indexed,first,count,base,
        static_cast<unsigned>(draw.bytes),static_cast<unsigned>(capture.bytes),draw.complete,draw.status);
}

std::unique_ptr<OcclusionQuery> VulkanDevice::CreateOcclusionQuery() {
    if(!Ready()||!runtime_->features.occlusionQueryPrecise)return {};
    auto query=std::make_unique<VulkanOcclusionQuery>(this,runtime_);
    VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    info.queryType=VK_QUERY_TYPE_OCCLUSION;info.queryCount=1;
    if(!Result(Vk().CreateQueryPool(runtime_->device,&info,nullptr,&query->pool),"sun occlusion pool"))return {};
    return query;
}
VulkanOcclusionQuery::~VulkanOcclusionQuery() {
    if(!pool)return;
    if(active)End();
    if(owner->drain)owner->drain(SyncReason::ImageDestruction);
    owner->vk.DestroyQueryPool(owner->device,pool,nullptr);
}
bool VulkanOcclusionQuery::Begin() {
    if(active||device->occlusionActive_||!device->Ready()||!device->recording_)return false;
    device->StopRendering();
    if(owner->failed)return false;
    owner->vk.CmdResetQueryPool(device->command_,pool,0,1);
    // Texture/vertex preparation can transition images before its first draw.
    // Open the query only once that draw actually begins dynamic rendering.
    active=device->occlusionActive_=true;begun=issued=false;
    device->occlusionQuery_=this;
    return true;
}
bool VulkanOcclusionQuery::End() {
    if(!active||!device->occlusionActive_)return false;
    bool okay=device->FlushDraws(true);
    if(okay&&!begun) {
        okay=device->BeginRendering(0,false);
        if(okay)device->BeginDrawRendering(false);
    }
    if(begun)owner->vk.CmdEndQuery(device->command_,pool,0);
    epoch=device->commandEpoch_;
    active=device->occlusionActive_=false;issued=okay&&begun;
    device->occlusionQuery_=nullptr;
    return okay;
}
int VulkanOcclusionQuery::Result(unsigned& samples) {
    if(!issued)return 1;
    // A GPU reset has not invalidated old availability until its command runs.
    // Gate reads on that command's fence without waiting or flushing the queue.
    for(const auto& pending:{std::pair{device->pending_,std::pair{device->fence_,device->fenceEpoch_}},
            std::pair{device->spareFrame_.pending,std::pair{device->spareFrame_.fence,device->spareFrame_.fenceEpoch}}}) {
        if(!pending.first)continue;
        const auto status=owner->vk.GetFenceStatus(owner->device,pending.second.first);
        if(status==VK_SUCCESS)device->completedCommandEpoch_=std::max(device->completedCommandEpoch_,pending.second.second);
        else if(status!=VK_NOT_READY)return -1;
    }
    if(epoch>device->completedCommandEpoch_)return 1;
    std::uint64_t values[2]{};
    const auto status=owner->vk.GetQueryPoolResults(owner->device,pool,0,1,sizeof values,values,sizeof values,
        VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if(status==VK_NOT_READY)return 1;
    if(status!=VK_SUCCESS)return -1;
    if(!values[1])return 1;
    samples=static_cast<unsigned>(std::min(values[0],std::uint64_t{~0u}));
    return 0;
}
bool VulkanDevice::QueueDraw(bool indexed,unsigned first,unsigned count,int base) {
    // Prepare has validated attachment identity/resource epoch. Invalidate even
    // for queued draws which reuse an already-open rendering instance.
    if((pipeline_.depth.test || pipeline_.stencil.enabled) && depth_.image)
        static_cast<NativeImage*>(depth_.image)->depthOneStencilZero=false;
    CaptureWork();
    if(captureEnabled_) {
        FinishTextureDraw(indexed,first,count,base);
        CaptureShaderDraw();
    }
    // Tails are stable across vector growth and remain immutable until every
    // recording worker has joined. Common slot-zero draws allocate no tail.
    detail::VulkanDrawStreamTail* streamTail=nullptr;
    if(vertexStreamsMask_&~1u) {
        const auto block=drawStreamTailsUsed_/kDrawStreamTailBlock;
        if(block>=drawStreamTailBlocks_.size()){runtime_->failed=true;return false;}
        if(!drawStreamTailBlocks_[block]) {
            auto storage=std::unique_ptr<detail::VulkanDrawStreamTail[]>(
                new(std::nothrow) detail::VulkanDrawStreamTail[kDrawStreamTailBlock]);
            if(!storage){runtime_->failed=true;return false;}
            drawStreamTailBlocks_[block]=std::move(storage);
        }
        streamTail=&drawStreamTailBlocks_[block][drawStreamTailsUsed_%kDrawStreamTailBlock];
        *streamTail={};
        ++drawStreamTailsUsed_;
    }
    // The prepared vector may grow here; tail pointees remain stable.
    auto& draw=preparedDraws_.emplace_back();
    auto& state=draw.state;
    state.pipeline=boundPipeline_;
    state.descriptors={uniformDescriptor_,boundDescriptor_};state.dynamicOffsets=dynamicOffsets_;
    state.vertexMask=vertexStreamsMask_;state.streams.tail=streamTail;
    for(auto mask=state.vertexMask;mask;mask&=mask-1) {
        const auto stream=std::countr_zero(mask);
        if(stream==0) {
            state.streams.firstBuffer=boundVertexBuffers_[0];
            state.streams.firstOffset=boundVertexOffsets_[0];state.streams.firstStride=strides_[0];
        } else {
            streamTail->vertices[stream]=boundVertexBuffers_[stream];
            streamTail->vertexOffsets[stream]=boundVertexOffsets_[stream];streamTail->vertexStrides[stream]=strides_[stream];
        }
    }
    if(indexed){state.index=boundIndexBuffer_;state.indexOffset=boundIndexOffset_;state.indexType=boundIndexType_;}
    state.viewport={std::bit_cast<float>(boundViewportBits_[0]),std::bit_cast<float>(boundViewportBits_[1]),
        std::bit_cast<float>(boundViewportBits_[2]),std::bit_cast<float>(boundViewportBits_[3]),
        std::bit_cast<float>(boundViewportBits_[4]),std::bit_cast<float>(boundViewportBits_[5])};
    state.scissor=boundScissor_;
    draw.indexed=indexed;draw.first=first;draw.count=count;draw.base=base;
    draw.instanceInvariant=vertex_->instanceInvariant && fragment_->instanceInvariant;
    draw.vertexIndexIndependent=vertex_->vertexIndexIndependent;
    draw.objectShader=vertex_->objectShader && draw.instanceInvariant && !fragment_->vertexFloatsDeclared;
    // A rewritten VS always indexes by InstanceIndex. Its unsupported common
    // input combinations must remain single-instance, including exact repeats.
    if(vertex_->objectShader && !draw.objectShader)draw.instanceInvariant=false;
    if(captureEnabled_) {
        ++perf_.objectDrawClasses[0];
        const unsigned reason=!vertex_->objectShader?1:!vertex_->instanceInvariant?2:
            !fragment_->instanceInvariant?3:fragment_->vertexFloatsDeclared?4:vertex_->objectZeroCopy?6:5;
        ++perf_.objectDrawClasses[reason];
        if(reason==1)CaptureObjectVertexReject(*vertex_);
    }
    if(draw.objectShader) {
        draw.objectZeroCopy=vertex_->objectZeroCopy;draw.objectBytes=vertex_->objectBytes;
        if(!draw.objectZeroCopy)
            std::memcpy(draw.objectWords.data(),ConstantBytes(0),sizeof(draw.objectWords));
        for(unsigned i=0;i<draw.uniformBuffers.size();++i)
            draw.uniformBuffers[i]=cachedUniforms_[i].allocation->buffer;
    }
    ++perf_.draws;++chunkDraws_;
    if(preparedDraws_.size()>=kDrawBatchLimit && !FlushDraws()) {runtime_->failed=true;return false;}
    if(!occlusionActive_ && chunkDraws_>=chunkDrawThreshold_ && chunkPrefixCount_<chunkPrefixLimit_) {
        // Only the outer draw boundary may replace command_: Record callbacks
        // can still hold its previous value while UseImage ends rendering.
        if(!Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,false,SyncReason::Chunk,true)) {
            runtime_->failed=true;return false;
        }
        auto& next=chunkPrefixes_[chunkPrefixCount_++];
        std::swap(command_,next.command);
        if(captureEnabled_)std::swap(gpuQueries_,next.queries);
        // The previous command and its query pool remain immutable until this
        // context's final fence. StartCommand receives an unused primary here.
        if(!StartCommand()) {runtime_->failed=true;return false;}
    }
    return true;
}

void VulkanDevice::CaptureObjectAdmission(bool objectIndirect) {
    // First failing predicate under the original exact-binding contract for
    // adjacent retained draws in this flush, not a simulated group
    // count (a real group also stops at its head's capacity/chunk boundary).
    const auto offsetReason=[](const detail::VulkanPreparedDraw& a,const detail::VulkanPreparedDraw& b) {
        // Called only after the original reasons 1..9 and mask/buffer equality.
        // Indexed16 basis only: nonindexed is not assessed by this diagnostic,
        // even if the separate firstVertex helper admits it. Preserve v1 bins.
        // Mirror the indexed helper, then the otherwise hidden suffix gates.
        constexpr auto maximum=std::numeric_limits<std::int32_t>::max()-65535;
        const auto& x=a.state;const auto& y=b.state;
        if(!a.indexed || !b.indexed)return 0u;
        if(!a.vertexIndexIndependent || !b.vertexIndexIndependent)return 1u;
        if(x.indexType!=VK_INDEX_TYPE_UINT16 || y.indexType!=VK_INDEX_TYPE_UINT16)return 2u;
        if(!a.state.streams.SameStrides(b.state.streams))return 3u;
        if(a.base<0)return 4u;
        if(a.base>maximum)return 5u;
        if(b.base<0)return 6u;
        if(b.base>maximum)return 7u;
        bool found=false;
        std::int64_t delta=0;
        for(unsigned stream=0;stream<16;++stream) {
            const auto from=x.streams.Offset(stream),to=y.streams.Offset(stream);
            if(!(x.vertexMask&(1u<<stream))) {
                if(from!=to)return 8u;
                continue;
            }
            const auto stride=a.state.streams.Stride(stream);
            if(!stride) {
                if(from!=to)return 9u;
                continue;
            }
            const auto magnitude=to>=from?to-from:from-to;
            if(magnitude%stride)return 10u;
            if(magnitude/stride>static_cast<std::uint64_t>(maximum))return 11u;
            const auto amount=static_cast<std::int64_t>(magnitude/stride);
            const auto current=to>=from?amount:-amount;
            if(found && current!=delta)return 12u;
            delta=current;found=true;
        }
        // Within the offset-only domain this bin is necessarily zero: with
        // no positive stream, the preceding checks require all offsets equal.
        if(!found)return 13u;
        const auto adjusted=static_cast<std::int64_t>(b.base)+delta;
        if(adjusted<0)return 14u;
        if(adjusted>maximum)return 15u;
        if(x.index!=y.index || x.indexOffset!=y.indexOffset || x.indexType!=y.indexType)return 16u;
        if(std::memcmp(&x.viewport,&y.viewport,sizeof(x.viewport)) ||
           x.scissor.offset.x!=y.scissor.offset.x || x.scissor.offset.y!=y.scissor.offset.y ||
           x.scissor.extent.width!=y.scissor.extent.width || x.scissor.extent.height!=y.scissor.extent.height)return 17u;
        if(a.uniformBuffers!=b.uniformBuffers)return 18u;
        if(static_cast<std::uint64_t>(y.dynamicOffsets[0])!=
           static_cast<std::uint64_t>(x.dynamicOffsets[0])+a.objectBytes)return 19u;
        return 20u;
    };
    const auto reason=[&](const detail::VulkanPreparedDraw& a,const detail::VulkanPreparedDraw& b) {
        if(!a.objectShader || !b.objectShader)return 1u;
        if(!a.objectZeroCopy || !b.objectZeroCopy)return 2u;
        if(!a.instanceInvariant || !b.instanceInvariant)return 3u;
        if(!objectIndirect)return 4u;
        if(a.indexed!=b.indexed)return 5u;
        if(a.objectBytes!=b.objectBytes || a.objectBytes<16 || a.objectBytes>2048 || a.objectBytes%16)return 6u;
        const auto& x=a.state;const auto& y=b.state;
        if(x.pipeline!=y.pipeline)return 7u;
        if(x.descriptors!=y.descriptors)return 8u;
        if(x.dynamicOffsets[1]!=y.dynamicOffsets[1] || x.dynamicOffsets[2]!=y.dynamicOffsets[2])return 9u;
        if(!x.streams.SameBuffers(y.streams) || !x.streams.SameOffsets(y.streams) || x.vertexMask!=y.vertexMask) {
            const auto subtype=x.vertexMask!=y.vertexMask?0:!x.streams.SameBuffers(y.streams)?1:2;
            ++perf_.objectVertexBindingGates[subtype];
            if(subtype==2)++perf_.objectOffsetRebaseGates[offsetReason(a,b)];
            return 10u;
        }
        if(x.index!=y.index || x.indexOffset!=y.indexOffset || x.indexType!=y.indexType)return 11u;
        if(std::memcmp(&x.viewport,&y.viewport,sizeof(x.viewport)) ||
           x.scissor.offset.x!=y.scissor.offset.x || x.scissor.offset.y!=y.scissor.offset.y ||
           x.scissor.extent.width!=y.scissor.extent.width || x.scissor.extent.height!=y.scissor.extent.height)return 12u;
        if(a.uniformBuffers!=b.uniformBuffers)return 13u;
        if(static_cast<std::uint64_t>(y.dynamicOffsets[0])!=
           static_cast<std::uint64_t>(x.dynamicOffsets[0])+a.objectBytes)return 14u;
        return detail::SameVulkanDrawParameters(a,b)?15u:16u;
    };
    for(std::size_t i=1;i<preparedDraws_.size();++i) {
        ++perf_.objectPairGates[0];
        ++perf_.objectPairGates[reason(preparedDraws_[i-1],preparedDraws_[i])];
    }
}

bool VulkanDevice::FlushDraws(bool closing) {
    if(preparedDraws_.empty())return true;
    // Groups never cross a rendering instance, dependency, clear or copy.
    // Every shader input and referenced allocation is fixed before workers run.
    const unsigned limit=runtime_->features.multiDrawIndirect?
        std::max(1u,std::min(256u,runtime_->properties.limits.maxDrawIndirectCount)):256u;
    // These supported core features are requested together with device creation.
    // Without nonzero indirect firstInstance, preserve the original grouping.
    const bool objectIndirect=runtime_->features.multiDrawIndirect &&
        runtime_->features.drawIndirectFirstInstance && limit>1;
    if(captureEnabled_)CaptureObjectAdmission(objectIndirect);
    detail::GroupVulkanDraws(preparedDraws_,drawGroups_,limit,objectIndirect,RawObjectBankBytes());
    // Observe only the first otherwise-admissible continuation past the shader bank ceiling.
    if(captureEnabled_ && !objectCapacityWitnessReported_ && objectIndirect) {
        for(const auto& group:drawGroups_) {
            if(!group.objects || group.first>=preparedDraws_.size() ||
               group.count>=preparedDraws_.size()-group.first)continue;
            const auto& head=preparedDraws_[group.first];
            if(!head.objectZeroCopy || head.objectBytes<16 || head.objectBytes>2048 || head.objectBytes%16)continue;
            const unsigned capacity=RawObjectBankBytes()/head.objectBytes;
            if(group.count!=capacity || capacity>=limit)continue;
            const auto nextIndex=group.first+group.count;
            const auto& next=preparedDraws_[nextIndex];
            const bool differentParameters=objectIndirect && head.objectZeroCopy && head.instanceInvariant;
            if(!detail::SameVulkanObjectState(head,next,differentParameters) ||
               (differentParameters && !next.instanceInvariant) ||
               static_cast<std::uint64_t>(next.state.dynamicOffsets[0])!=
                   static_cast<std::uint64_t>(head.state.dynamicOffsets[0])+group.count*head.objectBytes)continue;
            objectCapacityWitnessReported_=true;
            ::nfs::LogInfo("PERF_OBJECT_CAPACITY_WITNESS v=1 device=%p frame=%llu stamp=%u profile=%u pass=%u flush_draws=%u head=%u count=%u next=%u object_bytes=%u capacity=%u limit=%u object_indirect=1 different_parameters=%u instanced=%u geometry_rebased=%u indexed=%u head_first=%u head_count=%u head_base=%d next_first=%u next_count=%u next_base=%d vs_offset_head=%u vs_offset_next=%u pipeline=%llu full_head_predicate=1 same_flush=1",
                static_cast<void*>(this),static_cast<unsigned long long>(captureFrame_.frame),captureFrame_.renderStamp,
                captureFrame_.profile,static_cast<unsigned>(capturePass_),static_cast<unsigned>(preparedDraws_.size()),group.first,group.count,
                nextIndex,head.objectBytes,capacity,limit,static_cast<unsigned>(differentParameters),
                static_cast<unsigned>(group.instanced),static_cast<unsigned>(group.geometryRebased),static_cast<unsigned>(head.indexed),
                head.first,head.count,head.base,next.first,next.count,next.base,head.state.dynamicOffsets[0],next.state.dynamicOffsets[0],
                static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(head.state.pipeline)));
            break;
        }
    }
    // Pack legacy object banks into one existing mapped block when possible.
    // Reserve the complete descriptor tail, not merely the copied prefixes.
    const auto alignment=runtime_->properties.limits.minUniformBufferOffsetAlignment;
    const auto maximum=std::numeric_limits<std::size_t>::max();
    const auto needsIndirect=[&](const detail::VulkanDrawGroup& group) {
        return group.count>1 && !group.instanced && preparedDraws_[group.first].instanceInvariant &&
            runtime_->features.multiDrawIndirect;
    };
    bool indirectLayout=true;
    std::size_t indirectBytes=0;
    unsigned indirectGroups=0;
    // On this 32-bit backend ArenaSlice's allocation bound also proves that
    // every absolute dynamic offset fits uint32, before consuming any bytes.
    // Wider hosts retain the original per-group checked-offset path.
    bool objectLayout=maximum<=std::numeric_limits<std::uint32_t>::max() && alignment && alignment<=maximum;
    std::size_t objectBytes=0,objectAccessible=0;
    unsigned objectGroups=0;
    // Derive both layouts in one scan, before any group records are published.
    if(drawGroups_.size()>1)for(auto& group:drawGroups_) {
        if(needsIndirect(group)) {
            ++indirectGroups;
            if(indirectLayout) {
                const auto stride=preparedDraws_[group.first].indexed?sizeof(VkDrawIndexedIndirectCommand):sizeof(VkDrawIndirectCommand);
                if(group.count>(maximum-indirectBytes)/stride)indirectLayout=false;
                else {group.indirectOffset=indirectBytes;indirectBytes+=group.count*stride;}
            }
        }
        if(!group.objects || preparedDraws_[group.first].objectZeroCopy)continue;
        ++objectGroups;
        if(!objectLayout)continue;
        const auto align=static_cast<std::size_t>(alignment);
        const auto padding=(align-objectBytes%align)%align;
        if(padding>maximum-objectBytes) {objectLayout=false;continue;}
        const auto offset=objectBytes+padding;
        if(offset>std::numeric_limits<std::uint32_t>::max() || offset>maximum-4096 ||
           group.count>(maximum-offset)/64) {objectLayout=false;continue;}
        group.objectOffset=static_cast<std::uint32_t>(offset);
        objectBytes=offset+static_cast<std::size_t>(group.count)*64;
        objectAccessible=std::max(objectAccessible,std::max(objectBytes,offset+4096));
    }
    BufferSlice objectBulk{};
    if(objectLayout && objectGroups>1) {
        objectBulk=ArenaSlice(uniformArena_,objectBytes,static_cast<std::size_t>(alignment),
                              4u*1024*1024,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,objectAccessible,false);
    }
    // Fixed bank ranges leave only the epoch and buffer handles in the set key.
    VkDescriptorSet objectDescriptor=VK_NULL_HANDLE;
    std::array<VkBuffer,3> objectBuffers{};
    std::uint64_t objectDescriptorEpoch=0;
    for(auto& group:drawGroups_)if(group.objects) {
        const auto& first=preparedDraws_[group.first];
        if(first.objectZeroCopy) {
            // Consecutive immutable raw slices already form this shader's bank.
            // The original descriptor retains its complete raw-bank range.
            group.objectDescriptor=first.state.descriptors[0];
            group.objectOffset=first.state.dynamicOffsets[0];
            perf_.objectDraws+=group.count;
            continue;
        }
        const auto slice=objectBulk.allocation?
            BufferSlice{objectBulk.allocation,objectBulk.offset+group.objectOffset}:
            ArenaSlice(uniformArena_,group.count*64,static_cast<std::size_t>(alignment),
                       4u*1024*1024,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,4096);
        if(!slice.allocation || slice.offset>std::numeric_limits<std::uint32_t>::max())return false;
        auto* bytes=static_cast<std::byte*>(slice.allocation->mapped)+slice.offset;
        for(unsigned j=0;j<group.count;++j)
            std::memcpy(bytes+j*64,preparedDraws_[group.first+j].objectWords.data(),64);
        constexpr std::array<VkDeviceSize,3> sizes{4096,4096,64};
        std::array<VkDescriptorBufferInfo,3> buffers{};
        for(unsigned i=0;i<buffers.size();++i)
            buffers[i]={i==0?slice.allocation->buffer:preparedDraws_[group.first].uniformBuffers[i],0,sizes[i]};
        const auto epoch=runtime_->uniformAllocationEpoch;
        if(objectDescriptor && objectDescriptorEpoch==epoch &&
           objectBuffers[0]==buffers[0].buffer && objectBuffers[1]==buffers[1].buffer &&
           objectBuffers[2]==buffers[2].buffer) {
            ++perf_.descriptorHits;++perf_.uniformDescriptorHits;
        } else {
            objectDescriptor=UniformDescriptor(buffers);
            if(!objectDescriptor)return false;
            objectDescriptorEpoch=epoch;
            for(unsigned i=0;i<objectBuffers.size();++i)objectBuffers[i]=buffers[i].buffer;
        }
        group.objectDescriptor=objectDescriptor;
        group.objectOffset=static_cast<std::uint32_t>(slice.offset);
        perf_.uploaded+=group.count*64;perf_.objectDraws+=group.count;
    }
    BufferSlice indirectBulk{};
    if(indirectLayout && indirectGroups>1)
        indirectBulk=ArenaSlice(indirectArena_,indirectBytes,4,65536,VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,0,false);
    for(auto& group:drawGroups_)if(needsIndirect(group)) {
        const auto& first=preparedDraws_[group.first];
        const auto stride=first.indexed?sizeof(VkDrawIndexedIndirectCommand):sizeof(VkDrawIndirectCommand);
        const auto slice=indirectBulk.allocation?
            BufferSlice{indirectBulk.allocation,indirectBulk.offset+group.indirectOffset}:
            ArenaSlice(indirectArena_,group.count*stride,4,65536,VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        if(!slice.allocation)return false;
        auto* bytes=static_cast<std::byte*>(slice.allocation->mapped)+slice.offset;
        for(unsigned j=0;j<group.count;++j) {
            const auto& item=preparedDraws_[group.first+j];
            const auto instance=group.objects?j:0;
            if(item.indexed) {
                auto base=item.base;
                if(group.geometryRebased && !item.state.streams.SameOffsets(first.state.streams) &&
                   !detail::RebaseVulkanVertexOffset(first,item,base))return false;
                const VkDrawIndexedIndirectCommand value{item.count,1,item.first,base,instance};
                std::memcpy(bytes+j*stride,&value,stride);
            } else {
                auto firstVertex=item.first;
                if(group.geometryRebased && !item.state.streams.SameOffsets(first.state.streams) &&
                   !detail::RebaseVulkanFirstVertex(first,item,firstVertex))return false;
                const VkDrawIndirectCommand value{item.count,1,firstVertex,instance};
                std::memcpy(bytes+j*stride,&value,stride);
            }
        }
        group.indirect=slice.allocation->buffer;group.indirectOffset=slice.offset;
    }
    struct Job {
        VulkanDevice* device=nullptr;
        VkCommandBuffer command=VK_NULL_HANDLE;
        unsigned first=0,last=0;
        bool ok=false;
        detail::VulkanDrawRecordCounts counts;
    };
    std::array<Job,platform::kMaxComputeParticipants> jobs{};
    unsigned count=1;
    bool recordedInline=false;
    {
        platform::ComputeTaskGroup batch{!occlusionActive_ && preparedDraws_.size()>=96 && drawGroups_.size()>=3};
        if(!batch.WithGroup([&]() -> bool {
            // Retain at least the old 32-draw average work per participant.
            // Every range and pool remains private; execution preserves order.
            count=batch?std::min({batch.ParticipantCount(),static_cast<unsigned>(drawGroups_.size()),
                static_cast<unsigned>(preparedDraws_.size()/32u)}):1u;
            // A quota flush must keep secondary mode available to later jobs.
            // Only the final serial flush can finish this instance inline.
            if(occlusionActive_ || (closing && !renderingBegun_ && count==1)) {
                BeginDrawRendering(false);
                jobs[0].counts=detail::RecordVulkanDrawGroups(Vk(),command_,pipelineLayout_,preparedDraws_,drawGroups_,0,
                    static_cast<unsigned>(drawGroups_.size()));
                jobs[0].ok=true;recordedInline=true;
                return true;
            }
            for(unsigned i=0;i<count;++i) {
                auto& pool=drawRecordingPools_[i];
                if(!pool.pool) {
                    VkCommandPoolCreateInfo create{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
                    create.queueFamilyIndex=runtime_->family;create.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
                    if(!Result(Vk().CreateCommandPool(runtime_->device,&create,nullptr,&pool.pool),"draw recording pool"))return false;
                }
                if(pool.used==pool.commands.size()) {
                    VkCommandBufferAllocateInfo allocate{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
                    allocate.commandPool=pool.pool;allocate.level=VK_COMMAND_BUFFER_LEVEL_SECONDARY;allocate.commandBufferCount=1;
                    VkCommandBuffer command=VK_NULL_HANDLE;
                    if(!Result(Vk().AllocateCommandBuffers(runtime_->device,&allocate,&command),"draw secondary command"))return false;
                    pool.commands.push_back(command);
                }
                jobs[i]={this,pool.commands[pool.used++],static_cast<unsigned>(drawGroups_.size()*i/count),
                    static_cast<unsigned>(drawGroups_.size()*(i+1)/count)};
            }
            BeginDrawRendering(true);
            const auto record=[](void* context,unsigned index) {
                auto& job=static_cast<Job*>(context)[index];auto& device=*job.device;auto& vk=device.Vk();
                VkCommandBufferInheritanceRenderingInfo rendering{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO};
                rendering.colorAttachmentCount=device.renderingColourFormats_[1]!=VK_FORMAT_UNDEFINED?2u:
                    device.renderingColourFormats_[0]!=VK_FORMAT_UNDEFINED?1u:0u;
                rendering.pColorAttachmentFormats=device.renderingColourFormats_.data();
                rendering.depthAttachmentFormat=device.renderingDepthFormat_;
                rendering.stencilAttachmentFormat=device.renderingDepthFormat_==VK_FORMAT_D24_UNORM_S8_UINT?device.renderingDepthFormat_:VK_FORMAT_UNDEFINED;
                rendering.rasterizationSamples=device.renderingSamples_;
                VkCommandBufferInheritanceInfo inheritance{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO};inheritance.pNext=&rendering;
                VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
                begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT|VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
                begin.pInheritanceInfo=&inheritance;
                if(!Result(vk.BeginCommandBuffer(job.command,&begin),"begin draw secondary"))return;
                job.counts=detail::RecordVulkanDrawGroups(vk,job.command,device.pipelineLayout_,device.preparedDraws_,device.drawGroups_,job.first,job.last);
                job.ok=Result(vk.EndCommandBuffer(job.command),"end draw secondary");
            };
            if(count>1) {
                if(!batch.Submit(count,record,jobs.data()) || !batch.Wait())return false;
            } else record(jobs.data(),0);
            return true;
        }))return false;
    }
    std::array<VkCommandBuffer,platform::kMaxComputeParticipants> commands{};
    for(unsigned i=0;i<count;++i) {
        if(!jobs[i].ok)return false;
        commands[i]=jobs[i].command;
        perf_.recordedCalls+=jobs[i].counts.calls;perf_.indirectDraws+=jobs[i].counts.indirect;
        perf_.instancedDraws+=jobs[i].counts.instances;
        perf_.offsetRebasedIndirectCalls+=jobs[i].counts.offsetRebasedIndirectCalls;
        perf_.offsetRebasedIndirectDraws+=jobs[i].counts.offsetRebasedIndirectDraws;
        perf_.objectIndirectCalls+=jobs[i].counts.objectIndirectCalls;
        perf_.objectIndirectDraws+=jobs[i].counts.objectIndirectDraws;
    }
    // vkCmdExecuteCommands preserves this array's order, irrespective of CPU
    // completion order. Secondary pools and indirect data belong to this fence.
    if(recordedInline){++perf_.inlineBatches;perf_.inlineDraws+=preparedDraws_.size();}
    else Vk().CmdExecuteCommands(command_,count,commands.data());
    perf_.recordingJobs+=count;
    if(count>1)perf_.parallelDraws+=preparedDraws_.size();
    preparedDraws_.clear();drawGroups_.clear();drawStreamTailsUsed_=0;return true;
}

void VulkanDevice::FinishPresentation() {
    if(presentationFinished_)return;
    presentationFinished_=true;
    if(!runtime_->device || !Vk().DeviceWaitIdle) { ReleaseSwapchain();return; }
    inFrame_=false;Drain(SyncReason::Shutdown);
    {
        const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
        Vk().DeviceWaitIdle(runtime_->device);
        if(captureEnabled_) {auto& s=capture_.sync[static_cast<unsigned>(SyncReason::Shutdown)];
            ++s.idles;s.idleMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();}
    }
    ReleaseSwapchain();
}
VulkanDevice::~VulkanDevice() {
    runtime_->finishPresentation={};
    FlushPresentSamples();
    ReportObjectVertexRejects(true);
    if(!runtime_->device || !Vk().DeviceWaitIdle)return;
    FinishPresentation();
    SavePipelineRecipes();
    runtime_->drain={};runtime_->flushCapture={};runtime_->savePipelineRecipes={};
    readbackCache_.reset();transientReadback_.reset();
    ownedExposure_.staging.reset();
    if(ownedExposure_.fence)Vk().DestroyFence(runtime_->device,ownedExposure_.fence,nullptr);
    readbackTicket_.staging.reset();
    if(readbackTicket_.fence)Vk().DestroyFence(runtime_->device,readbackTicket_.fence,nullptr);
    FlushGpuSummaries(true);
    ReportCapture();
    for(unsigned frame=0;frame<2;++frame) {
        snapshots_.clear();persistentSnapshots_.clear();persistentPages_.clear();snapshotCacheBytes_=0;
        uniformArena_.blocks.clear();snapshotArena_.blocks.clear();imageUploadArena_.blocks.clear();indirectArena_.blocks.clear();
        vertexUniformArena_.blocks.clear();
        for(auto& pool:drawRecordingPools_)if(pool.pool)Vk().DestroyCommandPool(runtime_->device,pool.pool,nullptr);
        drawRecordingPools_={};
        for(const auto& batch:descriptorPools_)Vk().DestroyDescriptorPool(runtime_->device,batch.pool,nullptr);
        descriptorPools_.clear();
        for(const auto& batch:uniformDescriptorPools_)Vk().DestroyDescriptorPool(runtime_->device,batch.pool,nullptr);
        uniformDescriptorPools_.clear();
        if(available_)Vk().DestroySemaphore(runtime_->device,available_,nullptr);
        if(fence_)Vk().DestroyFence(runtime_->device,fence_,nullptr);
        if(gpuQueries_.pool)Vk().DestroyQueryPool(runtime_->device,gpuQueries_.pool,nullptr);
        gpuQueries_={};
        for(auto& prefix:chunkPrefixes_) {
            if(prefix.queries.pool)Vk().DestroyQueryPool(runtime_->device,prefix.queries.pool,nullptr);
            prefix={};
        }
        available_=VK_NULL_HANDLE;fence_=VK_NULL_HANDLE;
        SwapFrames();
    }
    backBuffer_.reset();white_.reset();whiteCube_.reset();whiteVolume_.reset();
    for(const auto& entry:pipelines_)Vk().DestroyPipeline(runtime_->device,entry.second,nullptr);
    for(const auto& entry:warmedPipelines_)Vk().DestroyPipeline(runtime_->device,entry.second,nullptr);
    particleAlpha0Shader_.reset();
    for(const auto& entry:samplers_)Vk().DestroySampler(runtime_->device,entry.second,nullptr);
    if(pipelineLayout_)Vk().DestroyPipelineLayout(runtime_->device,pipelineLayout_,nullptr);
    if(descriptorLayout_)Vk().DestroyDescriptorSetLayout(runtime_->device,descriptorLayout_,nullptr);
    if(uniformDescriptorLayout_)Vk().DestroyDescriptorSetLayout(runtime_->device,uniformDescriptorLayout_,nullptr);
    for(auto semaphore:finished_)if(semaphore)Vk().DestroySemaphore(runtime_->device,semaphore,nullptr);
    if(commandPool_)Vk().DestroyCommandPool(runtime_->device,commandPool_,nullptr);
}
bool VulkanDevice::Initialize(void* window,Extent size,bool vsync) {
    if(initialized_)return Failure("device already initialized");
    // Include partial initialization in terminal native-window cleanup.
    LiveVulkanRuntimes().push_back(runtime_);
    runtime_->finishPresentation=[this] { FinishPresentation(); };
    captureEnabled_=::nfs::PerfCaptureEnabled();
    if(::nfs::PerfFramesEnabled()) {
        static std::atomic<std::uint64_t> nextPresentSampleDevice{1};
        presentSampleDevice_=nextPresentSampleDevice.fetch_add(1,std::memory_order_relaxed);
        if(captureEnabled_)presentSamples_.reset(new(std::nothrow) PresentSample[presentSampleCapacity_]{});
        else ordinaryPresentSamples_.reset(new(std::nothrow) OrdinaryPresentStorage{});
        const auto presentBytes=captureEnabled_
            ?static_cast<std::uint64_t>(sizeof(PresentSample))*presentSampleCapacity_
            :static_cast<std::uint64_t>(sizeof(OrdinaryPresentStorage));
        if(!presentSamples_ && !ordinaryPresentSamples_)::nfs::LogWarn("PERF_PRESENT_UNAVAILABLE v=1 device=%llu reason=allocation capacity=%u bytes=%llu",
            static_cast<unsigned long long>(presentSampleDevice_),presentSampleCapacity_,
            static_cast<unsigned long long>(presentBytes));
        else ::nfs::LogInfo("PERF_PRESENT_START v=1 device=%llu capacity=%u bytes=%llu perf_capture=%u clock=steady interval=successful_queue_present_return first_interval_invalid=1 overflow=stop dump=shutdown (includes VK_SUBOPTIMAL_KHR; not display timing; context unknown without capture; up to capacity log rows at shutdown)",
            static_cast<unsigned long long>(presentSampleDevice_),presentSampleCapacity_,
            static_cast<unsigned long long>(presentBytes),captureEnabled_?1u:0u);
    }
    capturePresentWait_=false;
    if(captureEnabled_ && !shaderDictionary_) {
        // IDs saturate instead of aliasing a prior device after wrap/recreation.
        static std::atomic<std::uint64_t> nextCaptureDevice{1};
        auto id=nextCaptureDevice.load(std::memory_order_relaxed);
        while(id!=std::numeric_limits<std::uint64_t>::max() &&
              !nextCaptureDevice.compare_exchange_weak(id,id+1,std::memory_order_relaxed)) {}
        if(id!=std::numeric_limits<std::uint64_t>::max()) {
            shaderDictionary_.reset(new(std::nothrow) ShaderDictionary);
            if(shaderDictionary_)shaderDictionary_->device=id;
        }
        ::nfs::LogInfo("PERF_GPU_SHADER_CAPTURE v=1 device=%llu enabled=%u dictionary_bytes=%llu range_bytes=%llu pairs_per_range=8 dictionary_entries=512 dictionary_payload_limit=16777216",
            static_cast<unsigned long long>(shaderDictionary_?shaderDictionary_->device:0),shaderDictionary_?1u:0u,
            static_cast<unsigned long long>(sizeof(ShaderDictionary)),static_cast<unsigned long long>(sizeof(ShaderRangeCapture)));
    }
#ifdef _WIN32
    if(!window || !IsWindow(static_cast<HWND>(window)))return Failure("invalid Win32 window handle");
#else
    if (!window || !SDL_GetWindowID(static_cast<SDL_Window*>(window))) return Failure("invalid SDL window");
#endif
    if(!size.width || !size.height)return Failure("zero rendering extent");
    ::nfs::LogInfo("Vulkan initialization: window=%p, extent=%ux%u, vsync=%u", window, size.width, size.height, vsync ? 1u : 0u);
    auto& ctx=*runtime_;
    ctx.library=OpenLoader();if(!ctx.library)return Win32Failure("LoadLibrary(vulkan-1.dll)");
#ifdef _WIN32
    char loaderPath[MAX_PATH]{};
    GetModuleFileNameA(ctx.library,loaderPath,sizeof(loaderPath));
    ::nfs::LogInfo("Vulkan initialization: loader=%s",loaderPath);
#else
    ::nfs::LogInfo("Vulkan initialization: native libvulkan.so.1");
#endif
    Vk().GetInstanceProcAddr=reinterpret_cast<PFN_vkGetInstanceProcAddr>(LoaderSymbol(ctx.library,"vkGetInstanceProcAddr"));
    if(!Vk().GetInstanceProcAddr)return Win32Failure("GetProcAddress(vkGetInstanceProcAddr)");
    ::nfs::LogInfo("Vulkan global proc: vkGetInstanceProcAddr=%p; querying vkCreateInstance",
                   reinterpret_cast<void*>(Vk().GetInstanceProcAddr));
    Vk().CreateInstance=reinterpret_cast<PFN_vkCreateInstance>(Vk().GetInstanceProcAddr(VK_NULL_HANDLE,"vkCreateInstance"));
    ::nfs::LogInfo("Vulkan global proc: vkCreateInstance=%p",reinterpret_cast<void*>(Vk().CreateInstance));
    if(!Vk().CreateInstance)return Failure("loader does not expose vkCreateInstance");
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.pApplicationName="Rockport";app.apiVersion=VK_API_VERSION_1_3;
    const auto extensions=SurfaceExtensions(ctx);
    if (extensions.empty()) return {};
    // Global DLL exports retain the Win32/stdcall entry point under Wine.
    // Compare the loader query with the export to identify wrapper mismatches.
    const auto exportedEnumerator=reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
        LoaderSymbol(ctx.library,"vkEnumerateInstanceExtensionProperties"));
    ::nfs::LogInfo("Vulkan global proc: exported vkEnumerateInstanceExtensionProperties=%p; querying loader",
                   reinterpret_cast<void*>(exportedEnumerator));
    const auto queriedEnumerator=reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
        Vk().GetInstanceProcAddr(VK_NULL_HANDLE,"vkEnumerateInstanceExtensionProperties"));
    const auto enumerateExtensions=exportedEnumerator?exportedEnumerator:queriedEnumerator;
    ::nfs::LogInfo("Vulkan global proc: queried vkEnumerateInstanceExtensionProperties=%p, selected=%p",
                   reinterpret_cast<void*>(queriedEnumerator),reinterpret_cast<void*>(enumerateExtensions));
    // This is diagnostic only: an unreasonable count must not cause a huge
    // allocation or prevent the original vkCreateInstance request.
    const auto logExtensions=[&] {
        if(!enumerateExtensions) {
            ::nfs::LogWarn("Vulkan loader does not expose vkEnumerateInstanceExtensionProperties; continuing with the original extension request");
            return;
        }
        unsigned extensionCount=0;
        ::nfs::LogInfo("Vulkan instance extension count: before call proc=%p, count=%u",
                       reinterpret_cast<void*>(enumerateExtensions),extensionCount);
        const auto countResult=enumerateExtensions(nullptr,&extensionCount,nullptr);
        ::nfs::LogInfo("Vulkan instance extension count: after call VkResult=%d, count=%u",countResult,extensionCount);
        if(!Result(countResult,"enumerate instance extension count"))return;
        constexpr unsigned maximumDiagnosticExtensions=4096;
        if(extensionCount>maximumDiagnosticExtensions) {
            ::nfs::LogError("Vulkan diagnostic extension count %u exceeds bound %u; skipping allocation",extensionCount,maximumDiagnosticExtensions);
            return;
        }
        std::vector<VkExtensionProperties> supported(extensionCount);
        ::nfs::LogInfo("Vulkan instance extension properties: before call capacity=%u, bytes=%zu",
                       extensionCount,supported.size()*sizeof(VkExtensionProperties));
        const auto extensionResult=enumerateExtensions(nullptr,&extensionCount,supported.empty()?nullptr:supported.data());
        ::nfs::LogInfo("Vulkan instance extension properties: after call VkResult=%d, count=%u",extensionResult,extensionCount);
        if(extensionResult!=VK_SUCCESS && extensionResult!=VK_INCOMPLETE) {
            Result(extensionResult,"enumerate instance extension properties");
            return;
        }
        supported.resize(std::min<std::size_t>(extensionCount,supported.size()));
        ::nfs::LogInfo("Vulkan instance extensions: %u reported%s",extensionCount,
                       extensionResult==VK_INCOMPLETE?" (incomplete list)":"");
        for(const auto& extension:supported)
            ::nfs::LogInfo("Vulkan instance extension supported: %.256s",extension.extensionName);
        for(const char* requested:extensions) {
            const bool available=std::any_of(supported.begin(),supported.end(),
                [requested](const VkExtensionProperties& extension){return std::strncmp(extension.extensionName,requested,VK_MAX_EXTENSION_NAME_SIZE)==0;});
            ::nfs::LogInfo("Vulkan instance extension requested: %s, supported=%s",requested,available?"yes":"no");
            if(!available && extensionResult==VK_SUCCESS)
                ::nfs::LogError("Vulkan loader missing required instance extension: %s",requested);
        }
    };
    logExtensions();
    VkInstanceCreateInfo create{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};create.pApplicationInfo=&app;
    create.enabledExtensionCount=extensions.size();create.ppEnabledExtensionNames=extensions.data();
    if(!Result(Vk().CreateInstance(&create,nullptr,&ctx.instance),"create instance"))return false;
#define INSTANCE(name) Vk().name=reinterpret_cast<PFN_vk##name>(Vk().GetInstanceProcAddr(ctx.instance,"vk" #name));if(!Vk().name)return Failure("missing Vulkan entry point vk" #name)
    INSTANCE(DestroyInstance);
#ifdef _WIN32
    INSTANCE(CreateWin32SurfaceKHR);
#endif
    INSTANCE(DestroySurfaceKHR);
    INSTANCE(EnumeratePhysicalDevices);
    INSTANCE(GetPhysicalDeviceProperties);
    INSTANCE(GetPhysicalDeviceProperties2);
    INSTANCE(GetPhysicalDeviceMemoryProperties);
    INSTANCE(GetPhysicalDeviceFeatures2);
    INSTANCE(GetPhysicalDeviceQueueFamilyProperties);
    INSTANCE(GetPhysicalDeviceSurfaceSupportKHR);
    INSTANCE(GetPhysicalDeviceSurfaceCapabilitiesKHR);
    INSTANCE(GetPhysicalDeviceSurfaceFormatsKHR);
    INSTANCE(GetPhysicalDeviceSurfacePresentModesKHR);
    INSTANCE(GetPhysicalDeviceFormatProperties);
    INSTANCE(GetPhysicalDeviceImageFormatProperties);
    INSTANCE(CreateDevice);
    INSTANCE(GetDeviceProcAddr);
#undef INSTANCE
#ifdef _WIN32
    VkWin32SurfaceCreateInfoKHR surface{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};surface.hwnd=static_cast<HWND>(window);surface.hinstance=GetModuleHandleA(nullptr);
    if(!Result(Vk().CreateWin32SurfaceKHR(ctx.instance,&surface,nullptr,&ctx.surface),"Win32 surface"))return false;
#else
    if (!SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(window), ctx.instance, &ctx.surface)) {
        Message(SDL_GetError()); return false;
    }
#endif
    unsigned count=0;if(!Result(Vk().EnumeratePhysicalDevices(ctx.instance,&count,nullptr),"enumerate GPUs"))return false;
    if(!count)return Failure("loader enumerated zero physical devices");
    std::vector<VkPhysicalDevice> physical(count);if(!Result(Vk().EnumeratePhysicalDevices(ctx.instance,&count,physical.data()),"enumerate GPUs"))return false;
    for(auto candidate:physical) {
        VkPhysicalDeviceProperties properties{};Vk().GetPhysicalDeviceProperties(candidate,&properties);
        ::nfs::LogInfo("Vulkan candidate: %s, API %u.%u.%u, descriptor limits sets=%u stageSamplers=%u stageUBO=%u samplers=%u UBO=%u dynamicUBO=%u",
            properties.deviceName,VK_API_VERSION_MAJOR(properties.apiVersion),VK_API_VERSION_MINOR(properties.apiVersion),VK_API_VERSION_PATCH(properties.apiVersion),
            properties.limits.maxBoundDescriptorSets,properties.limits.maxPerStageDescriptorSamplers,properties.limits.maxPerStageDescriptorUniformBuffers,
            properties.limits.maxDescriptorSetSamplers,properties.limits.maxDescriptorSetUniformBuffers,
            properties.limits.maxDescriptorSetUniformBuffersDynamic);
        if(!EligibleDeviceProperties(properties)){Message("Candidate rejected: Vulkan 1.3 or descriptor limits insufficient");continue;}
        VkPhysicalDeviceVulkan13Features version{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};features.pNext=&version;
        Vk().GetPhysicalDeviceFeatures2(candidate,&features);if(!version.dynamicRendering){Message("Candidate rejected: dynamicRendering unavailable");continue;}
        unsigned families=0;Vk().GetPhysicalDeviceQueueFamilyProperties(candidate,&families,nullptr);
        std::vector<VkQueueFamilyProperties> queues(families);Vk().GetPhysicalDeviceQueueFamilyProperties(candidate,&families,queues.data());
        for(unsigned index=0;index<families;++index) {
            VkBool32 present=VK_FALSE;
            if(!(queues[index].queueFlags&VK_QUEUE_GRAPHICS_BIT))continue;
            if(!Result(Vk().GetPhysicalDeviceSurfaceSupportKHR(candidate,index,ctx.surface,&present),"query queue presentation support"))continue;
            if(!present)continue;
            ctx.physical=candidate;ctx.family=index;ctx.properties=properties;ctx.features=features.features;
            ctx.timestampBits=queues[index].timestampValidBits;break;
        }
        if(ctx.physical)break;
        Message("Candidate rejected: no graphics queue can present to this Win32 surface");
    }
    if(!ctx.physical){Message("No Vulkan 1.3 graphics/present queue with dynamic rendering");return false;}
    name_="Vulkan 1.3 (native): ";name_+=ctx.properties.deviceName;Message(name_.c_str());
    Vk().GetPhysicalDeviceMemoryProperties(ctx.physical,&ctx.memory);
    VkPhysicalDeviceProperties2 properties2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties2.pNext=&ctx.depthResolve;
    Vk().GetPhysicalDeviceProperties2(ctx.physical,&properties2);
    const float priority=1;
    VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};queue.queueFamilyIndex=ctx.family;queue.queueCount=1;queue.pQueuePriorities=&priority;
    VkPhysicalDeviceVulkan13Features enabled13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};enabled13.dynamicRendering=VK_TRUE;
    VkPhysicalDeviceFeatures enabled{};enabled.robustBufferAccess=ctx.features.robustBufferAccess;
    enabled.occlusionQueryPrecise=ctx.features.occlusionQueryPrecise;
    enabled.samplerAnisotropy=ctx.features.samplerAnisotropy;enabled.textureCompressionBC=ctx.features.textureCompressionBC;
    enabled.fillModeNonSolid=ctx.features.fillModeNonSolid;
    enabled.depthClamp=ctx.features.depthClamp;
    enabled.multiDrawIndirect=ctx.features.multiDrawIndirect;
    enabled.drawIndirectFirstInstance=ctx.features.drawIndirectFirstInstance;
    std::array<const char*,3> deviceExtensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    unsigned deviceExtensionCount=1;
    VkPhysicalDevicePresentIdFeaturesKHR presentId{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
    VkPhysicalDevicePresentWaitFeaturesKHR presentWait{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR};
    if(captureEnabled_) {
        const auto enumerate=reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(
            Vk().GetInstanceProcAddr(ctx.instance,"vkEnumerateDeviceExtensionProperties"));
        unsigned supportedCount=0;
        if(enumerate && enumerate(ctx.physical,nullptr,&supportedCount,nullptr)==VK_SUCCESS) {
            std::vector<VkExtensionProperties> supported(supportedCount);
            if(enumerate(ctx.physical,nullptr,&supportedCount,supported.data())==VK_SUCCESS) {
                supported.resize(supportedCount);
                const auto has=[&](const char* name) {return std::any_of(supported.begin(),supported.end(),
                    [name](const auto& extension){return std::strcmp(extension.extensionName,name)==0;});};
                if(has(VK_KHR_PRESENT_ID_EXTENSION_NAME) && has(VK_KHR_PRESENT_WAIT_EXTENSION_NAME)) {
                    VkPhysicalDeviceFeatures2 observed{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
                    observed.pNext=&presentId;presentId.pNext=&presentWait;
                    Vk().GetPhysicalDeviceFeatures2(ctx.physical,&observed);
                    if(presentId.presentId && presentWait.presentWait) {
                        deviceExtensions[deviceExtensionCount++]=VK_KHR_PRESENT_ID_EXTENSION_NAME;
                        deviceExtensions[deviceExtensionCount++]=VK_KHR_PRESENT_WAIT_EXTENSION_NAME;
                        enabled13.pNext=&presentId;capturePresentWait_=true;
                    }
                }
            }
        }
    }
    VkDeviceCreateInfo device{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};device.pNext=&enabled13;device.pEnabledFeatures=&enabled;
    device.queueCreateInfoCount=1;device.pQueueCreateInfos=&queue;
    device.enabledExtensionCount=deviceExtensionCount;device.ppEnabledExtensionNames=deviceExtensions.data();
    if(!Result(Vk().CreateDevice(ctx.physical,&device,nullptr,&ctx.device),"create device"))return false;
#define DEVICE(name) Vk().name=reinterpret_cast<PFN_vk##name>(Vk().GetDeviceProcAddr(ctx.device,"vk" #name));if(!Vk().name)return Failure("missing Vulkan entry point vk" #name)
    DEVICE(DestroyDevice);
    DEVICE(GetDeviceQueue);
    DEVICE(DeviceWaitIdle);
    DEVICE(CreateSwapchainKHR);
    DEVICE(DestroySwapchainKHR);
    DEVICE(GetSwapchainImagesKHR);
    DEVICE(AcquireNextImageKHR);
    DEVICE(QueuePresentKHR);
    DEVICE(QueueSubmit);
    DEVICE(QueueWaitIdle);
    DEVICE(CreateCommandPool);
    DEVICE(DestroyCommandPool);
    DEVICE(AllocateCommandBuffers);
    DEVICE(FreeCommandBuffers);
    DEVICE(ResetCommandPool);
    DEVICE(ResetCommandBuffer);
    DEVICE(BeginCommandBuffer);
    DEVICE(EndCommandBuffer);
    DEVICE(CreateFence);
    DEVICE(DestroyFence);
    DEVICE(WaitForFences);
    DEVICE(GetFenceStatus);
    DEVICE(ResetFences);
    DEVICE(CreateSemaphore);
    DEVICE(DestroySemaphore);
    DEVICE(CreateImage);
    DEVICE(DestroyImage);
    DEVICE(GetImageMemoryRequirements);
    DEVICE(GetImageMemoryRequirements2);
    DEVICE(AllocateMemory);
    DEVICE(FreeMemory);
    DEVICE(BindImageMemory);
    DEVICE(CreateImageView);
    DEVICE(DestroyImageView);
    DEVICE(CreateBuffer);
    DEVICE(DestroyBuffer);
    DEVICE(GetBufferMemoryRequirements);
    DEVICE(BindBufferMemory);
    DEVICE(MapMemory);
    DEVICE(UnmapMemory);
    DEVICE(CreateShaderModule);
    DEVICE(DestroyShaderModule);
    DEVICE(CreateSampler);
    DEVICE(DestroySampler);
    DEVICE(CreateDescriptorSetLayout);
    DEVICE(DestroyDescriptorSetLayout);
    DEVICE(CreateDescriptorPool);
    DEVICE(DestroyDescriptorPool);
    DEVICE(AllocateDescriptorSets);
    DEVICE(UpdateDescriptorSets);
    DEVICE(CreatePipelineLayout);
    DEVICE(DestroyPipelineLayout);
    DEVICE(CreateGraphicsPipelines);
    DEVICE(DestroyPipeline);
    DEVICE(CreatePipelineCache);
    DEVICE(GetPipelineCacheData);
    DEVICE(DestroyPipelineCache);
    DEVICE(CmdPipelineBarrier);
    DEVICE(CmdCopyBuffer);
    DEVICE(CmdCopyBufferToImage);
    DEVICE(CmdCopyImageToBuffer);
    DEVICE(CmdCopyImage);
    DEVICE(CmdBlitImage);
    DEVICE(CmdResolveImage);
    DEVICE(CmdBeginRendering);
    DEVICE(CmdEndRendering);
    DEVICE(CmdClearAttachments);
    DEVICE(CmdBindPipeline);
    DEVICE(CmdBindDescriptorSets);
    DEVICE(CmdBindVertexBuffers);
    DEVICE(CmdBindIndexBuffer);
    DEVICE(CmdSetViewport);
    DEVICE(CmdSetScissor);
    DEVICE(CmdDraw);
    DEVICE(CmdDrawIndexed);
    DEVICE(CmdDrawIndirect);
    DEVICE(CmdDrawIndexedIndirect);
    DEVICE(CmdExecuteCommands);
    DEVICE(CreateQueryPool);DEVICE(DestroyQueryPool);DEVICE(CmdResetQueryPool);
    DEVICE(GetQueryPoolResults);DEVICE(CmdBeginQuery);DEVICE(CmdEndQuery);
#undef DEVICE
    if(capturePresentWait_) {
        Vk().WaitForPresentKHR=reinterpret_cast<PFN_vkWaitForPresentKHR>(Vk().GetDeviceProcAddr(ctx.device,"vkWaitForPresentKHR"));
        if(!Vk().WaitForPresentKHR)capturePresentWait_=false;
    }
    if(captureEnabled_)::nfs::LogInfo("GPU capture present-wait: enabled=%u timeout_ns=0",capturePresentWait_?1u:0u);
    if(captureEnabled_) {
#define OPTIONAL_QUERY(name) Vk().name=reinterpret_cast<PFN_vk##name>(Vk().GetDeviceProcAddr(ctx.device,"vk" #name))
        OPTIONAL_QUERY(CreateQueryPool);OPTIONAL_QUERY(DestroyQueryPool);OPTIONAL_QUERY(CmdResetQueryPool);
        OPTIONAL_QUERY(CmdWriteTimestamp);OPTIONAL_QUERY(GetQueryPoolResults);
#undef OPTIONAL_QUERY
    }
    ctx.InitializePipelineCache();
    Vk().GetDeviceQueue(ctx.device,ctx.family,0,&ctx.queue);
    VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};pool.queueFamilyIndex=ctx.family;pool.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    if(!Result(Vk().CreateCommandPool(ctx.device,&pool,nullptr,&commandPool_),"command pool"))return false;
    VkCommandBufferAllocateInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};commands.commandPool=commandPool_;commands.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;commands.commandBufferCount=1;
    if(!Result(Vk().AllocateCommandBuffers(ctx.device,&commands,&command_),"command buffer"))return false;
    VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    if(!Result(Vk().CreateFence(ctx.device,&fence,nullptr,&fence_),"frame fence") ||
       !Result(Vk().CreateSemaphore(ctx.device,&semaphore,nullptr,&available_),"acquire semaphore"))return false;
    if(!Result(Vk().AllocateCommandBuffers(ctx.device,&commands,&spareFrame_.command),"spare command buffer") ||
       !Result(Vk().CreateFence(ctx.device,&fence,nullptr,&spareFrame_.fence),"spare frame fence") ||
       !Result(Vk().CreateSemaphore(ctx.device,&semaphore,nullptr,&spareFrame_.available),"spare acquire semaphore"))return false;
    for(auto* prefixes:{&chunkPrefixes_,&spareFrame_.chunkPrefixes})
        for(auto& prefix:*prefixes)
            if(!Result(Vk().AllocateCommandBuffers(ctx.device,&commands,&prefix.command),"chunk command buffer"))return false;
    if(captureEnabled_) {
        const bool supported=ctx.timestampBits>0 && ctx.timestampBits<=64 &&
            std::isfinite(ctx.properties.limits.timestampPeriod) && ctx.properties.limits.timestampPeriod>0 &&
            Vk().CreateQueryPool && Vk().DestroyQueryPool && Vk().CmdResetQueryPool &&
            Vk().CmdWriteTimestamp && Vk().GetQueryPoolResults;
        bool created=false;
        if(supported) {
            VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
            info.queryType=VK_QUERY_TYPE_TIMESTAMP;info.queryCount=queryCount_;
            created=Vk().CreateQueryPool(ctx.device,&info,nullptr,&gpuQueries_.pool)==VK_SUCCESS &&
                Vk().CreateQueryPool(ctx.device,&info,nullptr,&spareFrame_.gpuQueries.pool)==VK_SUCCESS;
            for(auto* prefixes:{&chunkPrefixes_,&spareFrame_.chunkPrefixes})
                for(auto& prefix:*prefixes)
                    if(created)created=Vk().CreateQueryPool(ctx.device,&info,nullptr,&prefix.queries.pool)==VK_SUCCESS;
            if(!created) {
                if(gpuQueries_.pool)Vk().DestroyQueryPool(ctx.device,gpuQueries_.pool,nullptr);
                if(spareFrame_.gpuQueries.pool)Vk().DestroyQueryPool(ctx.device,spareFrame_.gpuQueries.pool,nullptr);
                gpuQueries_.pool=spareFrame_.gpuQueries.pool=VK_NULL_HANDLE;
                gpuQueries_.terminalBaselineKnown=spareFrame_.gpuQueries.terminalBaselineKnown=false;
                for(auto* prefixes:{&chunkPrefixes_,&spareFrame_.chunkPrefixes})
                    for(auto& prefix:*prefixes) {
                        if(prefix.queries.pool)Vk().DestroyQueryPool(ctx.device,prefix.queries.pool,nullptr);
                        prefix.queries.pool=VK_NULL_HANDLE;
                        prefix.queries.terminalBaselineKnown=false;
                    }
            }
        }
        ::nfs::LogInfo("GPU capture timestamps: enabled=%u supported=%u bits=%u period_ns=%.6f queries_per_context=%u commands_per_context=%u (CPU capture remains enabled)",
            created,supported,ctx.timestampBits,ctx.properties.limits.timestampPeriod,
            queryCount_*(chunkPrefixLimit_+3),chunkPrefixLimit_+3);
    }
    std::vector<VkDescriptorSetLayoutBinding> bindings;
    for(unsigned binding=0;binding<2;++binding)bindings.push_back({binding,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,1,binding==0?VK_SHADER_STAGE_VERTEX_BIT:VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
    bindings.push_back({38,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,1,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};layout.bindingCount=bindings.size();layout.pBindings=bindings.data();
    if(!Result(Vk().CreateDescriptorSetLayout(ctx.device,&layout,nullptr,&uniformDescriptorLayout_),"uniform descriptor layout"))return false;
    bindings.clear();
    for(unsigned binding=6;binding<38;++binding)bindings.push_back({binding,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,binding<22?VK_SHADER_STAGE_VERTEX_BIT:VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
    layout.bindingCount=bindings.size();layout.pBindings=bindings.data();
    if(!Result(Vk().CreateDescriptorSetLayout(ctx.device,&layout,nullptr,&descriptorLayout_),"descriptor layout"))return false;
    const VkDescriptorSetLayout layouts[]={uniformDescriptorLayout_,descriptorLayout_};
    VkPipelineLayoutCreateInfo pipeline{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pipeline.setLayoutCount=2;pipeline.pSetLayouts=layouts;
    if(!Result(Vk().CreatePipelineLayout(ctx.device,&pipeline,nullptr,&pipelineLayout_),"pipeline layout"))return false;
    if(!ctx.pipelineCachePath.empty()) {
        const bool loaded=pipelineRecipes_.Load(std::filesystem::path(ctx.pipelineCachePath));
        ::nfs::LogInfo("Vulkan pipeline recipes: loaded=%u known_variants=%u",loaded?1u:0u,static_cast<unsigned>(pipelineRecipes_.Entries().size()));
    }
    unsigned seeded=0;
    const bool seedLoaded=pipelineRecipes_.ImportSeed(ctx.PipelineRecipeSeedPath(),seeded);
    ::nfs::LogInfo("Vulkan pipeline recipe seed: loaded=%u seed_variants=%u learned_variants=%u warmup_variants=%u",
        seedLoaded?1u:0u,seeded,static_cast<unsigned>(pipelineRecipes_.Entries().size()),
        static_cast<unsigned>(pipelineRecipes_.WarmupCount()));
    pipeline_=PipelineState{};
    samplerStates_.fill(SamplerDesc{});
    initialized_=true;ctx.drain=[this](SyncReason reason){return Drain(reason);};
    // Native resources can keep the backend alive past LogShutdown. The
    // platform exit hook drains the threaded producer before this callback,
    // while logging is still alive. Present samples do not require GPU capture.
    if(captureEnabled_ || presentSamples_ || ordinaryPresentSamples_)ctx.flushCapture=[this] {
        if(captureEnabled_) {
            FlushGpuSummaries(true);
            ReportObjectVertexRejects(true);
        }
        FlushPresentSamples();
    };
    if(captureEnabled_) {
        ::nfs::LogInfo("PERF_GPU_SCHEMA v=1 context=frame,stamp,active_profile,flow ranges=expected,valid,unavailable,invalid,wrap_ambiguous,dropped kind_counts=submission,rendering,readback,present rendering_order=unknown,scene,shadow,reflection,rear_view,frontend,luminance,postprocess,transfer,present,mixed (overlapping scopes; zero requires valid count)");
    }
    if(!Resize(size,vsync))return Failure("initial swapchain/backbuffer creation failed");
    auto white=CreateImage({{1,1},Format::RGBA8});if(!white)return Failure("dummy 2D texture creation failed");
    white_.reset(static_cast<NativeImage*>(white.release()));
    const unsigned whitePixel=~0u;if(!Upload(*white_,0,0,&whitePixel,4))return Failure("dummy 2D texture upload failed");
    ImageDesc cubeDesc{{1,1},Format::RGBA8};cubeDesc.layers=6;
    auto cube=CreateImage(cubeDesc);if(!cube)return Failure("dummy cube texture creation failed");
    whiteCube_.reset(static_cast<NativeImage*>(cube.release()));
    for(unsigned face=0;face<6;++face)if(!Upload(*whiteCube_,0,face,&whitePixel,4))return Failure("dummy cube face upload failed");
    ImageDesc volumeDesc{{1,1},Format::RGBA8};volumeDesc.depth=2;
    auto volume=CreateImage(volumeDesc);if(!volume)return Failure("dummy volume texture creation failed");
    whiteVolume_.reset(static_cast<NativeImage*>(volume.release()));
    for(unsigned slice=0;slice<2;++slice)if(!Upload(*whiteVolume_,0,slice,&whitePixel,4))return Failure("dummy volume slice upload failed");
    ctx.savePipelineCache=true;
    savePipelineRecipes_=true;
    // Resources can retain this owner past normal process shutdown. Save the
    // portable recipes after producer drain, independently of capture/driver data.
    ctx.savePipelineRecipes=[this]{SavePipelineRecipes();};
    ::nfs::LogInfo("Vulkan initialization complete: %s",ctx.properties.deviceName);
    return true;
}

bool VulkanDevice::BeginFrame() {
    if(RejectOutstandingReadback())return false;
    if(!Ready() || inFrame_)return false;
    if(swapchainNeedsRecreation_) {
        if(!backBuffer_ || !RecreateSwapchain(backBuffer_->desc.size,presentationVsync_))return false;
    }
    // Preserve submission order for uploads recorded between presented frames.
    if((recording_ || (prefixPending_ && !pending_)) &&
       !Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,false,SyncReason::UploadBatch))return false;
    SwapFrames();
    if(!WaitCompletion(SyncReason::FrameReuse) || !CleanupFrame())return false;
    inFrame_=StartCommand();return inFrame_;
}

bool VulkanDevice::RecreateSwapchain(Extent size,bool vsync) {
    if(!Ready() || inFrame_ || !size.width || !size.height)return false;
    swapchainNeedsRecreation_=true;
    if(!Drain(SyncReason::Recreate))return false;
    DiscardOwnedExposureReadback();
    VkResult idle;
    {
        const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
        idle=Vk().DeviceWaitIdle(runtime_->device);
        if(captureEnabled_) {auto& s=capture_.sync[static_cast<unsigned>(SyncReason::Recreate)];
            ++s.idles;s.idleMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();}
    }
    if(!Result(idle,"resize wait"))return false;
    if(!CleanupFrame())return false;
    runtime_->LogMemory("resize");
    VkSurfaceCapabilitiesKHR caps{};
    if(!Result(Vk().GetPhysicalDeviceSurfaceCapabilitiesKHR(runtime_->physical,runtime_->surface,&caps),"surface capabilities"))return false;
    if(!(caps.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_DST_BIT))return Failure("surface lacks swapchain transfer-destination usage");
    unsigned count=0;if(!Result(Vk().GetPhysicalDeviceSurfaceFormatsKHR(runtime_->physical,runtime_->surface,&count,nullptr),"enumerate surface formats"))return false;
    if(!count)return Failure("surface exposes zero formats");
    std::vector<VkSurfaceFormatKHR> formats(count);if(!Result(Vk().GetPhysicalDeviceSurfaceFormatsKHR(runtime_->physical,runtime_->surface,&count,formats.data()),"surface formats"))return false;
    auto selected=formats.front();
    if(selected.format==VK_FORMAT_UNDEFINED)selected.format=VK_FORMAT_B8G8R8A8_UNORM;
    for(auto format:formats)if(format.format==VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR){selected=format;break;}
    if(selected.format!=VK_FORMAT_B8G8R8A8_UNORM && selected.format!=VK_FORMAT_R8G8B8A8_UNORM &&
       selected.format!=VK_FORMAT_B8G8R8A8_SRGB && selected.format!=VK_FORMAT_R8G8B8A8_SRGB)return Failure("selected surface format is not supported RGBA/BGRA");
    VkExtent2D extent=caps.currentExtent;
    if(extent.width==~0u)extent={std::clamp(size.width,caps.minImageExtent.width,caps.maxImageExtent.width),std::clamp(size.height,caps.minImageExtent.height,caps.maxImageExtent.height)};
    if(!extent.width || !extent.height)return Failure("surface has zero extent (window minimized or unavailable)");
    VkPresentModeKHR mode=VK_PRESENT_MODE_FIFO_KHR;
    if(!vsync) {
        count=0;if(!Result(Vk().GetPhysicalDeviceSurfacePresentModesKHR(runtime_->physical,runtime_->surface,&count,nullptr),"enumerate present modes"))return false;
        std::vector<VkPresentModeKHR> modes(count);if(!Result(Vk().GetPhysicalDeviceSurfacePresentModesKHR(runtime_->physical,runtime_->surface,&count,modes.data()),"present modes"))return false;
        if(std::find(modes.begin(),modes.end(),VK_PRESENT_MODE_MAILBOX_KHR)!=modes.end())mode=VK_PRESENT_MODE_MAILBOX_KHR;
        else if(std::find(modes.begin(),modes.end(),VK_PRESENT_MODE_IMMEDIATE_KHR)!=modes.end())mode=VK_PRESENT_MODE_IMMEDIATE_KHR;
        else {Message("Requested non-vsync presentation is unavailable");return false;}
    }
    unsigned imageCount=caps.minImageCount+1;if(caps.maxImageCount)imageCount=std::min(imageCount,caps.maxImageCount);
    VkCompositeAlphaFlagBitsKHR alpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if(!(caps.supportedCompositeAlpha&alpha))for(unsigned bit=1;bit<=8;bit<<=1)if(caps.supportedCompositeAlpha&bit){alpha=static_cast<VkCompositeAlphaFlagBitsKHR>(bit);break;}
    VkSwapchainCreateInfoKHR create{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};create.surface=runtime_->surface;create.minImageCount=imageCount;
    create.imageFormat=selected.format;create.imageColorSpace=selected.colorSpace;create.imageExtent=extent;create.imageArrayLayers=1;
    create.imageUsage=VK_IMAGE_USAGE_TRANSFER_DST_BIT;create.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;
    create.preTransform=caps.currentTransform;create.compositeAlpha=alpha;create.presentMode=mode;create.clipped=VK_TRUE;create.oldSwapchain=swapchain_;
    VkSwapchainKHR replacement=VK_NULL_HANDLE;
    if(!Result(Vk().CreateSwapchainKHR(runtime_->device,&create,nullptr,&replacement),"swapchain"))return false;
    if(swapchain_)Vk().DestroySwapchainKHR(runtime_->device,swapchain_,nullptr);
    swapchain_=replacement;swapFormat_=selected.format;swapSize_={extent.width,extent.height};
    count=0;if(!Result(Vk().GetSwapchainImagesKHR(runtime_->device,swapchain_,&count,nullptr),"swapchain images"))return false;
    swapImages_.resize(count);if(!Result(Vk().GetSwapchainImagesKHR(runtime_->device,swapchain_,&count,swapImages_.data()),"swapchain images"))return false;
    swapInitialized_.assign(count,false);
    // WaitIdle covers submitted rendering and outstanding presentation before
    // retiring image semaphores, including an out-of-date QueuePresent result.
    for(auto semaphore:finished_)if(semaphore)Vk().DestroySemaphore(runtime_->device,semaphore,nullptr);
    finished_.assign(count,VK_NULL_HANDLE);
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    for(auto& finished:finished_)if(!Result(Vk().CreateSemaphore(runtime_->device,&semaphore,nullptr,&finished),"present semaphore")) {
        runtime_->failed=true;return false;
    }
    presentationVsync_=vsync;swapchainNeedsRecreation_=false;
    nextPresentId_=lastQueuedPresentId_=0;
    ++swapchainGeneration_;
    ::nfs::LogInfo("Vulkan swapchain: generation=%llu vsync=%u mode=%d extent=%ux%u min_images=%u max_images=%u requested_images=%u actual_images=%u format=%d colorspace=%d",
        static_cast<unsigned long long>(swapchainGeneration_),vsync?1u:0u,static_cast<int>(mode),extent.width,extent.height,caps.minImageCount,caps.maxImageCount,
        imageCount,count,static_cast<int>(selected.format),static_cast<int>(selected.colorSpace));
    return true;
}

bool VulkanDevice::Resize(Extent size,bool vsync) {
    if(RejectOutstandingReadback())return false;
    if(!RecreateSwapchain(size,vsync))return false;
    // Mode-only changes keep render resources and existing Surface wrappers
    // alive; only the WSI extent and presentation synchronization have changed.
    if(backBuffer_ && backBuffer_->desc.size.width==size.width && backBuffer_->desc.size.height==size.height)return true;
    // Rendering resolution belongs to the caller; WSI may impose a different
    // window extent. Presentation scales between the two explicitly.
    auto image=CreateImage({size,Format::BGRA8,1,1,1,true});if(!image)return false;
    const bool bound=!colour_.image || colour_.image==backBuffer_.get();
    backBuffer_.reset(static_cast<NativeImage*>(image.release()));if(bound)colour_={backBuffer_.get()};depth_={};
    SetViewport({0,0,size.width,size.height,0,1});return true;
}

bool VulkanDevice::Present() {
    if(!Ready() || inFrame_ || !backBuffer_ || !swapchain_)return false;
    if(!recording_ && !WaitCompletion(SyncReason::Present))return false;
    unsigned index=0;VkResult acquire;
    // Capture-only probes use no positive timeout, reset no fences, and retire
    // no resources. The present-completion query can still consume host time.
    // Prefixes without a submitted tail are not covered by a frame fence.
    const int currentFence=captureEnabled_ && pending_?static_cast<int>(Vk().GetFenceStatus(runtime_->device,fence_)):0;
    const int spareFence=captureEnabled_ && spareFrame_.pending?static_cast<int>(Vk().GetFenceStatus(runtime_->device,spareFrame_.fence)):0;
    const unsigned pending=(pending_?1u:0u)|(spareFrame_.pending?2u:0u);
    const unsigned prefixes=(prefixPending_?1u:0u)|(spareFrame_.prefixPending?2u:0u);
    const bool presentQueried=capturePresentWait_ && lastQueuedPresentId_!=0;
    int presentStatus=0;double presentProbeMs=0;
    if(presentQueried) {
        const auto started=PerfClock::now();
        presentStatus=static_cast<int>(Vk().WaitForPresentKHR(runtime_->device,swapchain_,lastQueuedPresentId_,0));
        presentProbeMs=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();
        perf_.presentProbeMaxMs=std::max(perf_.presentProbeMaxMs,presentProbeMs);
    }
    const auto prefixProbe=captureEnabled_?ProbeAcquirePrefix():AcquirePrefixProbe{};
    if(captureEnabled_)perf_.prefixProbeMaxMs=std::max(perf_.prefixProbeMaxMs,prefixProbe.milliseconds);
    const auto hostBefore=captureEnabled_?ReadAcquireHostUsage():AcquireHostUsage{};
    const auto acquireStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    const bool retainSlowAcquire=presentSamples_ || ordinaryPresentSamples_;
    PerfClock::time_point timedAcquireStarted{},timedAcquireEnded{};
    {PerfTimer timer{perf_.acquireMs,&perf_.intervalAcquireMs,CollectPresentTiming()?&presentAcquireNs_:nullptr,
        retainSlowAcquire?&timedAcquireEnded:nullptr};
        if(retainSlowAcquire)timedAcquireStarted=timer.started;
        acquire=Vk().AcquireNextImageKHR(runtime_->device,swapchain_,~std::uint64_t(0),available_,VK_NULL_HANDLE,&index);}
    if(captureEnabled_) {
        const auto acquireEnded=PerfClock::now();
        const double elapsed=std::chrono::duration<double,std::milli>(acquireEnded-acquireStarted).count();
        const auto hostAfter=ReadAcquireHostUsage();
        if(elapsed>perf_.probedAcquireMs) {
            perf_.probedAcquireMs=elapsed;perf_.acquireCurrentFence=currentFence;
            perf_.acquireSpareFence=spareFence;perf_.acquirePending=pending;perf_.acquirePrefixes=prefixes;
            perf_.acquirePresentQueried=presentQueried;perf_.acquirePresentId=lastQueuedPresentId_;
            perf_.acquireSwapchainGeneration=swapchainGeneration_;
            perf_.acquirePresentStatus=presentStatus;perf_.acquirePresentProbeMs=presentProbeMs;
            perf_.acquirePrefix=prefixProbe;
            perf_.acquireHost=SubtractAcquireHostUsage(hostBefore,hostAfter);
            perf_.acquireResult=static_cast<int>(acquire);
            perf_.acquireSteadyStartNs=std::chrono::duration_cast<std::chrono::nanoseconds>(acquireStarted.time_since_epoch()).count();
            perf_.acquireSteadyEndNs=std::chrono::duration_cast<std::chrono::nanoseconds>(acquireEnded.time_since_epoch()).count();
        }
    }
    if(retainSlowAcquire)RecordSlowAcquire(acquire,index,timedAcquireStarted,timedAcquireEnded);
    if(acquire==VK_ERROR_OUT_OF_DATE_KHR) {
        // No image was acquired and the acquire semaphore was not signaled.
        // The recorded render commands can be submitted before WSI recreation.
        RequestSwapchainRecreation("acquire swap image",acquire);return true;
    }
    if(acquire!=VK_SUCCESS && acquire!=VK_SUBOPTIMAL_KHR)return Result(acquire,"acquire swap image");
    if(acquire==VK_SUBOPTIMAL_KHR)RequestSwapchainRecreation("acquire swap image",acquire);
    if(!recording_ && !StartCommand())return false;
    StopRendering();CaptureWork();
    const int presentationRange=BeginGpuRange(GpuRangeKind::Present);TagGpuRange(presentationRange);
    if(!UseImage(*backBuffer_,ImageAccess::Read,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT))return false;
    const VkImageSubresourceRange swapRange{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    const ImageBarrierScope transferDestination{VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT};
    const VkImageLayout oldLayout=swapInitialized_[index]?VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:VK_IMAGE_LAYOUT_UNDEFINED;
    Barrier(swapImages_[index],swapRange,{oldLayout,VK_PIPELINE_STAGE_TRANSFER_BIT,0},transferDestination);
    const auto sourceSize=backBuffer_->desc.size;
    if(backBuffer_->format==swapFormat_ && sourceSize.width==swapSize_.width && sourceSize.height==swapSize_.height) {
        // Equal-format, one-to-one presentation needs no sampling or format
        // conversion. Preserve the back buffer's texel bits with a transfer.
        VkImageCopy copy{};copy.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        copy.extent={sourceSize.width,sourceSize.height,1};
        Vk().CmdCopyImage(command_,backBuffer_->image,VK_IMAGE_LAYOUT_GENERAL,swapImages_[index],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
    } else {
        VkImageBlit blit{};blit.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};blit.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        blit.srcOffsets[1]={static_cast<int>(sourceSize.width),static_cast<int>(sourceSize.height),1};
        blit.dstOffsets[1]={static_cast<int>(swapSize_.width),static_cast<int>(swapSize_.height),1};
        Vk().CmdBlitImage(command_,backBuffer_->image,VK_IMAGE_LAYOUT_GENERAL,swapImages_[index],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&blit,VK_FILTER_NEAREST);
    }
    Barrier(swapImages_[index],swapRange,transferDestination,{VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0});
    EndGpuRange(presentationRange);
    // Reacquiring this image guarantees its previous present wait has consumed
    // the image's semaphore. The frame fence alone cannot guarantee that.
    const auto finished=finished_[index];
    if(!Submit(available_,finished,false,SyncReason::Present)){runtime_->failed=true;return false;}
    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};present.waitSemaphoreCount=1;present.pWaitSemaphores=&finished;
    present.swapchainCount=1;present.pSwapchains=&swapchain_;present.pImageIndices=&index;
    VkPresentIdKHR presentIds{VK_STRUCTURE_TYPE_PRESENT_ID_KHR};
    if(capturePresentWait_ && nextPresentId_!=std::numeric_limits<std::uint64_t>::max()) {
        ++nextPresentId_;presentIds.swapchainCount=1;presentIds.pPresentIds=&nextPresentId_;
        present.pNext=&presentIds;
    } else if(capturePresentWait_)lastQueuedPresentId_=0;
    VkResult result;
    PerfClock::time_point presentEnded{};
    {PerfTimer timer{perf_.presentMs,&perf_.intervalPresentMs,CollectPresentTiming()?&presentPresentNs_:nullptr,
        CollectPresentTiming()?&presentEnded:nullptr};result=Vk().QueuePresentKHR(runtime_->queue,&present);}
    if(result==VK_SUCCESS || result==VK_SUBOPTIMAL_KHR)RecordPresentSample(result,presentEnded);
    if(present.pNext && (result==VK_SUCCESS || result==VK_SUBOPTIMAL_KHR))lastQueuedPresentId_=nextPresentId_;
    swapInitialized_[index]=true;
    // Keep this submission alive until its context is reused or drained;
    // prepare the other frame without waiting for presentation here.
    if(result==VK_ERROR_OUT_OF_DATE_KHR || result==VK_SUBOPTIMAL_KHR) {
        RequestSwapchainRecreation("present",result);return true;
    }
    if(result==VK_SUCCESS){ReportPerformance();return true;}
    runtime_->failed=true;return Result(result,"present");
}

std::unique_ptr<Image> VulkanDevice::CreateImage(const ImageDesc& desc) {
    if(!Ready() || !desc.size.width || !desc.size.height || !desc.depth || !desc.levels || desc.levels>32 ||
       (desc.layers!=1 && desc.layers!=6) || (desc.layers==6 && desc.size.width!=desc.size.height) || !Samples(desc.samples))return {};
    unsigned maximum=1;for(unsigned edge=std::max({desc.size.width,desc.size.height,desc.depth});edge>1;edge>>=1)++maximum;
    const auto format=Describe(desc.format);const bool depth=format.aspect!=VK_IMAGE_ASPECT_COLOR_BIT;
    if(desc.depth>1 && (desc.layers!=1 || desc.samples!=1 || desc.target || depth))return {};
    if(desc.levels>maximum || (format.block && (!runtime_->features.textureCompressionBC || desc.target)) ||
       (desc.samples>1 && (desc.layers!=1 || desc.levels!=1 || format.block)))return {};
    const unsigned limit=desc.depth>1?runtime_->properties.limits.maxImageDimension3D:desc.layers==6?runtime_->properties.limits.maxImageDimensionCube:runtime_->properties.limits.maxImageDimension2D;
    if(desc.size.width>limit || desc.size.height>limit || desc.depth>limit)return {};
    VkFormatProperties properties{};Vk().GetPhysicalDeviceFormatProperties(runtime_->physical,format.format,&properties);
    const VkFormatFeatureFlags required=(desc.samples==1?VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT:0) | VK_FORMAT_FEATURE_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT |
        (depth?VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT:desc.target?VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT:0);
    if((properties.optimalTilingFeatures&required)!=required)return {};
    const auto sampleMask=depth?runtime_->properties.limits.framebufferDepthSampleCounts:runtime_->properties.limits.framebufferColorSampleCounts;
    if(!(sampleMask&Samples(desc.samples)))return {};
    VkImageCreateInfo create{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    create.imageType=desc.depth>1?VK_IMAGE_TYPE_3D:VK_IMAGE_TYPE_2D;create.format=format.format;create.extent={desc.size.width,desc.size.height,desc.depth};
    create.mipLevels=desc.levels;create.arrayLayers=desc.layers;create.samples=Samples(desc.samples);create.tiling=VK_IMAGE_TILING_OPTIMAL;
    // Multisampled attachments are resolved before shader sampling. Requiring
    // sampled-image support here would reject valid attachment-only MSAA modes.
    create.usage=(desc.samples==1?VK_IMAGE_USAGE_SAMPLED_BIT:0)|VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if(desc.target || depth)create.usage|=depth?VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT:VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if(desc.layers==6)create.flags|=VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    if(Srgb(format.format)!=VK_FORMAT_UNDEFINED)create.flags|=VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
    create.sharingMode=VK_SHARING_MODE_EXCLUSIVE;create.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;
    VkImageFormatProperties supported{};
    const auto query=Vk().GetPhysicalDeviceImageFormatProperties(runtime_->physical,create.format,create.imageType,create.tiling,create.usage,create.flags,&supported);
    if(query==VK_ERROR_FORMAT_NOT_SUPPORTED)return {};
    if(!Result(query,"image format capabilities") || !(supported.sampleCounts&create.samples) ||
       create.extent.width>supported.maxExtent.width || create.extent.height>supported.maxExtent.height || create.extent.depth>supported.maxExtent.depth ||
       create.mipLevels>supported.maxMipLevels || create.arrayLayers>supported.maxArrayLayers)return {};
    auto image=std::make_unique<NativeImage>(runtime_,desc);
    if(!Result(Vk().CreateImage(runtime_->device,&create,nullptr,&image->image),"create image"))return {};
    VkMemoryDedicatedRequirements dedicated{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryRequirements2 requirements{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};requirements.pNext=&dedicated;
    VkImageMemoryRequirementsInfo2 queryMemory{VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2};queryMemory.image=image->image;
    Vk().GetImageMemoryRequirements2(runtime_->device,&queryMemory,&requirements);
    image->memorySize=requirements.memoryRequirements.size;
    const unsigned memory=runtime_->Memory(requirements.memoryRequirements.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);if(memory==~0u)return {};
    if(!Result(runtime_->AllocateImageMemory(image->image,requirements.memoryRequirements,memory,
              dedicated.requiresDedicatedAllocation || dedicated.prefersDedicatedAllocation,
              image->memory,image->memoryOffset,image->memoryBlock),"allocate image") ||
       !Result(Vk().BindImageMemory(runtime_->device,image->image,image->memory,image->memoryOffset),"bind image"))return {};
    if(!Record([&](VkCommandBuffer){
        Barrier(image->image,{format.aspect,0,desc.levels,0,desc.layers},
            {VK_IMAGE_LAYOUT_UNDEFINED,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0},
            {VK_IMAGE_LAYOUT_GENERAL,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT});
    }))return {};
    return image;
}

bool VulkanDevice::Upload(Image& resource,unsigned level,unsigned layer,const void* bytes,unsigned pitch) {
    auto* image=ImageOf(&resource);if(!Ready() || !image || !bytes || (level>=image->desc.levels || layer>=(image->desc.depth>1?std::max(image->desc.depth>>level,1u):image->desc.layers)) || image->desc.samples!=1)return false;
    const auto format=Describe(image->desc.format);if(format.aspect&VK_IMAGE_ASPECT_STENCIL_BIT)return false;
    const auto size=Mip(image->desc,level);const unsigned rows=format.block?(size.height+3)/4:size.height;
    const unsigned rowBytes=format.block?((size.width+3)/4)*format.block:size.width*format.bytes;
    if(pitch<rowBytes)return false;
    const auto uploadSize=std::uint64_t{rowBytes}*rows;
    if(uploadSize>std::numeric_limits<std::size_t>::max())return false;
    const auto uploadBytes=static_cast<std::size_t>(uploadSize);
    // Vulkan requires both four-byte and texel-block alignment for bufferOffset.
    const auto alignment=std::max({4u,format.bytes,format.block});
    const auto staging=ArenaSlice(imageUploadArena_,uploadBytes,alignment,imageUploadBlockBytes_,VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    if(!staging.allocation)return false;
    auto* mapped=static_cast<std::byte*>(staging.allocation->mapped)+staging.offset;
    if(pitch==rowBytes) {
        std::memcpy(mapped,bytes,uploadBytes);
    } else {
        const auto* source=static_cast<const std::byte*>(bytes);
        for(unsigned row=0;row<rows;++row)
            std::memcpy(mapped+row*rowBytes,source+static_cast<std::size_t>(row)*pitch,rowBytes);
    }
    if(image->desc.format==Format::ARGB4444) {
        auto* words=reinterpret_cast<std::uint16_t*>(mapped);
        for(std::size_t i=0;i<static_cast<std::size_t>(size.width)*size.height;++i)words[i]=static_cast<std::uint16_t>((words[i]<<4)|(words[i]>>12));
    }
    VkBufferImageCopy region{};region.bufferOffset=staging.offset;region.imageSubresource={format.aspect,level,image->desc.depth>1?0u:layer,1};
    region.imageOffset.z=image->desc.depth>1?static_cast<int>(layer):0;region.imageExtent={size.width,size.height,1};
    const auto buffer=staging.allocation->buffer;
    if(!Record([&](VkCommandBuffer command){if(!UseImage(*image,ImageAccess::Write,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT))return;Vk().CmdCopyBufferToImage(command,buffer,image->image,VK_IMAGE_LAYOUT_GENERAL,1,&region);}))return false;
    imageUploadBytes_+=uploadBytes;
    if(!inFrame_) {
        if(imageUploadBytes_>=imageUploadBatchBytes_) {
            // Keep this batch's staging immutable while the other existing
            // frame context records the next batch. Reuse only the older
            // context after its fence has completed, as at BeginFrame.
            if(!Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,false,SyncReason::UploadBatch))return false;
            SwapFrames();
            if(!WaitCompletion(SyncReason::UploadBatch) || !CleanupFrame())return false;
        }
    }
    return true;
}

bool VulkanDevice::BeginOwnedExposureReadback(Surface surface) {
    auto* image=ImageOf(surface.image);
    if(!Ready() || !inFrame_ || pending_ || readbackTicket_.pending ||
       ownedExposure_.pending || ownedExposure_.ready ||
       chunkPrefixCount_>chunkPrefixLimit_ || !image || !Valid(surface) ||
       surface.level || surface.layer || image->desc.format!=Format::RGBA32F ||
       image->desc.size.width!=1 || image->desc.size.height!=1 ||
       image->desc.samples!=1 || image->desc.depth!=1 ||
       image->ownedWriteRevision==std::numeric_limits<std::uint64_t>::max())return false;
    // Register only a validated exposure source. Keep tracking its writes for
    // its whole lifetime, including cross-frame and other-context mutations.
    if(!image->ownedSerial) {
        if(runtime_->nextOwnedImageSerial==std::numeric_limits<std::uint64_t>::max())return false;
        image->ownedSerial=++runtime_->nextOwnedImageSerial;
    }
    const auto allocationStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    if(!ownedExposure_.fence) {
        VkFenceCreateInfo info{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        if(Vk().CreateFence(runtime_->device,&info,nullptr,&ownedExposure_.fence)!=VK_SUCCESS)return false;
    }
    if(!ownedExposure_.staging) {
        ownedExposure_.staging=AllocateBuffer(runtime_,16*1024,VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            std::numeric_limits<VkDeviceSize>::max(),false,true);
        if(!ownedExposure_.staging)return false;
    }
    if(ownedExposure_.generation==std::numeric_limits<std::uint64_t>::max())return false;
    if(!Result(Vk().ResetFences(runtime_->device,1,&ownedExposure_.fence),"reset owned exposure fence"))return false;
    ownedExposure_.aborted=false;
    ownedExposure_.started=allocationStarted;
    if(captureEnabled_) {++capture_.readbacks;ownedExposure_.counted=true;
        capture_.readbackAllocateMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-allocationStarted).count();}
    VkBufferImageCopy region{};
    region.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};region.imageExtent={1,1,1};
    const auto recordStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    const bool recorded=Record([&](VkCommandBuffer command) {
        const int range=BeginGpuRange(GpuRangeKind::Readback);TagGpuRange(range);
        if(!UseImage(*image,ImageAccess::Read,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT))return;
        Vk().CmdCopyImageToBuffer(command,image->image,VK_IMAGE_LAYOUT_GENERAL,
            ownedExposure_.staging->buffer,1,&region);
        EndGpuRange(range);
    });
    if(captureEnabled_)capture_.readbackRecordMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-recordStarted).count();
    if(!recorded || !Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,false,SyncReason::ReadbackAfter,true,ownedExposure_.fence)) {
        ownedExposure_.aborted=true;AccountOwnedExposure(false);runtime_->failed=true;return false;
    }
    ownedExposure_.identity=image;ownedExposure_.image=image->image;
    ownedExposure_.serial=image->ownedSerial;ownedExposure_.revision=image->ownedWriteRevision;
    ++ownedExposure_.generation;
    ownedExposure_.originFrame=captureFrame_.frame;
    ownedExposure_.submission=gpuQueries_.serial;
    ownedExposure_.pending=true;
    auto& next=chunkPrefixes_[chunkPrefixCount_++];
    std::swap(command_,next.command);
    if(captureEnabled_)std::swap(gpuQueries_,next.queries);
    if(!StartCommand()) {WaitOwnedExposureReadback();ownedExposure_.aborted=true;
        ownedExposure_.ready=false;AccountOwnedExposure(false);runtime_->failed=true;return false;}
    return true;
}

bool VulkanDevice::WaitOwnedExposureReadback() {
    if(ownedExposure_.aborted)return false;
    if(!ownedExposure_.pending)return ownedExposure_.ready;
    const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    auto result=Vk().WaitForFences(runtime_->device,1,&ownedExposure_.fence,VK_TRUE,~std::uint64_t(0));
    if(captureEnabled_) {
        const auto ms=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();
        auto& sync=capture_.sync[static_cast<unsigned>(SyncReason::ReadbackAfter)];
        ++sync.waits;sync.waitMs+=ms;
        ::nfs::LogInfo("GPU owned exposure wait: caller_frame=%llu pending_frame=%llu submission=%llu generation=%llu cpu=%.6f ms",
            static_cast<unsigned long long>(captureFrame_.frame),static_cast<unsigned long long>(ownedExposure_.originFrame),
            static_cast<unsigned long long>(ownedExposure_.submission),static_cast<unsigned long long>(ownedExposure_.generation),ms);
    }
    if(!Result(result,"wait owned exposure fence")) {
        ownedExposure_.aborted=true;AccountOwnedExposure(false);runtime_->failed=true;return false;
    }
    ownedExposure_.pending=false;ownedExposure_.ready=true;
    return true;
}

void VulkanDevice::DiscardOwnedExposureReadback() {
    // A submitted failed wait retains its staging until shutdown idle.
    if(ownedExposure_.pending && !WaitOwnedExposureReadback())return;
    AccountOwnedExposure(false);
    ownedExposure_.ready=false;
    ownedExposure_.identity=nullptr;ownedExposure_.image=VK_NULL_HANDLE;
    ownedExposure_.serial=ownedExposure_.revision=0;
}

bool VulkanDevice::BeginReadback(Surface surface,void* bytes,unsigned pitch) {
    if(!bytes)return pitch==16 && BeginOwnedExposureReadback(surface);
    if(ownedExposure_.pending && !WaitOwnedExposureReadback())return false;
    if(ownedExposure_.ready)DiscardOwnedExposureReadback();
    if(readbackTicket_.pending)return false;
    auto* image=ImageOf(surface.image);
    if(!Ready() || !image || !bytes || !Valid(surface))return false;
    readbackTicket_.aborted=false;
    // Restrict the ticket to the unconverted HDR measurement. All other reads
    // retain their synchronous format, resolve, pitch and failure behaviour.
    if(!inFrame_ || pending_ || chunkPrefixCount_>chunkPrefixLimit_ ||
       image->desc.format!=Format::BGRA8 || image->desc.samples!=1 ||
       image->desc.depth!=1 || surface.level!=0 || surface.layer!=0 ||
       image->desc.size.width!=64 || image->desc.size.height!=64 || pitch!=256)
        return Readback(surface,bytes,pitch);
    const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    if(!readbackTicket_.fence) {
        VkFenceCreateInfo info{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        if(Vk().CreateFence(runtime_->device,&info,nullptr,&readbackTicket_.fence)!=VK_SUCCESS)
            return Readback(surface,bytes,pitch);
    }
    if(!readbackTicket_.staging) {
        readbackTicket_.staging=AllocateBuffer(runtime_,64*64*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            std::numeric_limits<VkDeviceSize>::max(),false,true);
        if(!readbackTicket_.staging)return Readback(surface,bytes,pitch);
    }
    if(!Result(Vk().ResetFences(runtime_->device,1,&readbackTicket_.fence),"reset readback fence"))return false;
    if(captureEnabled_) {
        ++capture_.readbacks;
        readbackTicket_.counted=true;readbackTicket_.started=started;
        capture_.readbackAllocateMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();
        const auto now=PerfClock::now();
        if(readbackSamples_ || now-lastReadbackSample_>=std::chrono::seconds(1)) {
            ::nfs::LogInfo("GPU capture readback request: frame=%llu stamp=%u profile=%u pass=%s size=64x64 format=0 samples=1 level=0 layer=0 pitch=256 mode=ticket",
                static_cast<unsigned long long>(captureFrame_.frame),captureFrame_.renderStamp,captureFrame_.profile,
                PassName(static_cast<unsigned>(capturePass_)));
            if(readbackSamples_)--readbackSamples_;
            lastReadbackSample_=now;
        }
    }
    VkBufferImageCopy region{};region.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};region.imageExtent={64,64,1};
    const auto recordStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    const bool recorded=Record([&](VkCommandBuffer command) {
        const int range=BeginGpuRange(GpuRangeKind::Readback);TagGpuRange(range);
        if(!UseImage(*image,ImageAccess::Read,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT))return;
        Vk().CmdCopyImageToBuffer(command,image->image,VK_IMAGE_LAYOUT_GENERAL,readbackTicket_.staging->buffer,1,&region);
        EndGpuRange(range);
    });
    if(captureEnabled_)capture_.readbackRecordMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-recordStarted).count();
    // Every resource referenced by the prefix remains in its frame context.
    // Only the dedicated, otherwise unused primary is reset below.
    if(!recorded || !Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,false,SyncReason::ReadbackAfter,true,readbackTicket_.fence)) {
        AccountReadbackTicket(false);
        runtime_->failed=true;return false;
    }
    readbackTicket_.destination=bytes;readbackTicket_.pitch=pitch;
    readbackTicket_.querySlot=chunkPrefixCount_;
    readbackTicket_.pending=true;
    auto& next=chunkPrefixes_[chunkPrefixCount_++];
    std::swap(command_,next.command);
    if(captureEnabled_)std::swap(gpuQueries_,next.queries);
    if(!StartCommand()) { FinishReadback();runtime_->failed=true;return false; }
    return true;
}

bool VulkanDevice::FinishReadback() {
    if(ownedExposure_.pending || ownedExposure_.ready)return WaitOwnedExposureReadback();
    return FinishReadbackTicket(false);
}

bool VulkanDevice::FinishReadbackTicket(bool discard) {
    if(discard)RejectOutstandingReadback();
    if(!readbackTicket_.pending)return discard || !readbackTicket_.aborted;
    // Queue independent work first. The frame fence covers it and all prefixes;
    // the CPU only waits for the earlier copy's dedicated fence here.
    bool submitted=Ready() && chunkPrefixCount_<chunkPrefixes_.size() &&
        Submit(VK_NULL_HANDLE,VK_NULL_HANDLE,false,SyncReason::ReadbackAfter,true);
    if(submitted) {
        auto& next=chunkPrefixes_[chunkPrefixCount_++];
        std::swap(command_,next.command);
        if(captureEnabled_)std::swap(gpuQueries_,next.queries);
        submitted=StartCommand();
    }
    if(!submitted)runtime_->failed=true;
    const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    const auto result=Vk().WaitForFences(runtime_->device,1,&readbackTicket_.fence,VK_TRUE,~std::uint64_t(0));
    RecordWait(SyncReason::ReadbackAfter,chunkPrefixes_[readbackTicket_.querySlot].queries,started,false);
    if(!Result(result,"wait readback fence")) {
        // Poison the device and retain staging/commands until shutdown idle.
        // Never retain the caller's stack address across an error return.
        readbackTicket_.destination=nullptr;
        readbackTicket_.aborted=true;
        AccountReadbackTicket(false);
        runtime_->failed=true;return false;
    }
    readbackTicket_.pending=false;
    auto* destination=readbackTicket_.destination;
    readbackTicket_.destination=nullptr;
    if(!submitted){readbackTicket_.aborted=true;AccountReadbackTicket(false);return false;}
    if(!destination || readbackTicket_.aborted) {
        AccountReadbackTicket(false);
        return discard;
    }
    const auto copyStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    for(unsigned row=0;row<64;++row)
        std::memcpy(static_cast<std::byte*>(destination)+static_cast<std::size_t>(row)*readbackTicket_.pitch,
            static_cast<std::byte*>(readbackTicket_.staging->mapped)+row*256,256);
    readbackTicket_.destination=nullptr;
    if(captureEnabled_) {
        capture_.readbackBytes+=64*64*4;
        capture_.readbackCopyMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-copyStarted).count();
    }
    AccountReadbackTicket(true);
    return true;
}

bool VulkanDevice::Readback(Surface surface,void* bytes,unsigned pitch) {
    if((ownedExposure_.pending || ownedExposure_.ready) &&
       (surface.image==ownedExposure_.identity || !runtime_->images.contains(ownedExposure_.identity) ||
        ownedExposure_.identity->ownedSerial!=ownedExposure_.serial ||
        ownedExposure_.identity->ownedWriteRevision!=ownedExposure_.revision)) {
        auto* image=ImageOf(surface.image);
        const bool exact=Ready() && bytes && pitch==16 && Valid(surface) && image &&
            surface.level==0 && surface.layer==0 && image==ownedExposure_.identity &&
            image->image==ownedExposure_.image && image->ownedSerial==ownedExposure_.serial &&
            image->ownedWriteRevision==ownedExposure_.revision &&
            image->ownedWriteRevision!=std::numeric_limits<std::uint64_t>::max();
        if(!WaitOwnedExposureReadback())return false;
        if(exact) {
            const auto started=captureEnabled_?PerfClock::now():PerfClock::time_point{};
            std::memcpy(bytes,ownedExposure_.staging->mapped,16);
            ownedExposure_.ready=false;
            if(captureEnabled_) {capture_.readbackBytes+=16;capture_.readbackCopyMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();}
            AccountOwnedExposure(true);
            return true;
        }
        DiscardOwnedExposureReadback();
    }
    bool success=false;
    struct ReadbackTimer {
        VulkanDevice& owner;
        bool outer;
        bool& success;
        PerfClock::time_point started;
        ~ReadbackTimer() {
            --owner.readbackDepth_;
            if(outer && owner.captureEnabled_) {
                ++owner.capture_.readbacks;owner.capture_.readbackFailures+=!success;
                owner.capture_.readbackMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-started).count();
            }
        }
    } timer{*this,readbackDepth_++==0,success,captureEnabled_?PerfClock::now():PerfClock::time_point{}};
    auto* image=ImageOf(surface.image);if(!Ready() || !image || !bytes || !Valid(surface))return false;
    if(captureEnabled_ && timer.outer) {
        const auto now=PerfClock::now();
        if(readbackSamples_ || now-lastReadbackSample_>=std::chrono::seconds(1)) {
            const auto size=Mip(image->desc,surface.level);
            ::nfs::LogInfo("GPU capture readback request: frame=%llu stamp=%u profile=%u pass=%s size=%ux%u format=%u samples=%u level=%u layer=%u pitch=%u",
                static_cast<unsigned long long>(captureFrame_.frame),captureFrame_.renderStamp,captureFrame_.profile,
                PassName(static_cast<unsigned>(capturePass_)),size.width,size.height,static_cast<unsigned>(image->desc.format),
                image->desc.samples,surface.level,surface.layer,pitch);
            if(readbackSamples_)--readbackSamples_;
            lastReadbackSample_=now;
        }
    }
    if(image->desc.samples>1) {
        if(Describe(image->desc.format).aspect!=VK_IMAGE_ASPECT_COLOR_BIT)return false;
        auto desc=image->desc;desc.samples=1;auto resolved=CreateImage(desc);
        success=resolved && Copy(surface,nullptr,{resolved.get()},nullptr,false) && Readback({resolved.get()},bytes,pitch);
        return success;
    }
    const auto format=Describe(image->desc.format);if(format.aspect&VK_IMAGE_ASPECT_STENCIL_BIT)return false;
    const auto size=Mip(image->desc,surface.level);const unsigned rows=format.block?(size.height+3)/4:size.height;
    const unsigned rowBytes=format.block?((size.width+3)/4)*format.block:size.width*format.bytes;
    if(pitch<rowBytes) {
        char message[160];std::snprintf(message,sizeof(message),"Readback pitch %u is smaller than row %u for %ux%u image",pitch,rowBytes,size.width,size.height);Message(message);return false;
    }
    const auto allocateStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    const auto readbackBytes=static_cast<std::size_t>(rowBytes)*rows;
    Allocation* staging=nullptr;
    if(readbackBytes<=readbackCacheBytes_) {
        if(!readbackCache_)readbackCache_=AllocateBuffer(runtime_,readbackCacheBytes_,VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            std::numeric_limits<VkDeviceSize>::max(),false,true);
        staging=readbackCache_.get();
    } else {
        transientReadback_=AllocateBuffer(runtime_,readbackBytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            std::numeric_limits<VkDeviceSize>::max(),false,true);
        staging=transientReadback_.get();
    }
    if(captureEnabled_)capture_.readbackAllocateMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-allocateStarted).count();
    if(!staging)return false;
    VkBufferImageCopy region{};region.imageSubresource={format.aspect,surface.level,surface.layer,1};region.imageExtent={size.width,size.height,1};
    const auto recordStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    const bool recorded=Record([&](VkCommandBuffer command){
        const int range=BeginGpuRange(GpuRangeKind::Readback);TagGpuRange(range);
        if(!UseImage(*image,ImageAccess::Read,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT))return;
        Vk().CmdCopyImageToBuffer(command,image->image,VK_IMAGE_LAYOUT_GENERAL,staging->buffer,1,&region);
        EndGpuRange(range);
    });
    if(captureEnabled_)capture_.readbackRecordMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-recordStarted).count();
    if(!recorded || !Drain(SyncReason::ReadbackAfter)) {
        // Failed submission may still reference staging. Retain it until the
        // device's shutdown wait and prevent any later readback from replacing it.
        runtime_->failed=true;
        return false;
    }
    const auto copyStarted=captureEnabled_?PerfClock::now():PerfClock::time_point{};
    if(image->desc.format==Format::ARGB4444) {
        auto* words=static_cast<std::uint16_t*>(staging->mapped);
        for(std::size_t i=0;i<static_cast<std::size_t>(size.width)*size.height;++i)words[i]=static_cast<std::uint16_t>((words[i]>>4)|(words[i]<<12));
    }
    for(unsigned row=0;row<rows;++row)std::memcpy(static_cast<std::byte*>(bytes)+static_cast<std::size_t>(row)*pitch,static_cast<std::byte*>(staging->mapped)+row*rowBytes,rowBytes);
    if(captureEnabled_) {
        capture_.readbackBytes+=static_cast<std::uint64_t>(rowBytes)*rows;
        capture_.readbackCopyMs+=std::chrono::duration<double,std::milli>(PerfClock::now()-copyStarted).count();
    }
    transientReadback_.reset();
    success=true;
    return true;
}

bool VulkanDevice::Copy(Surface source,const Rect* from,Surface destination,const Rect* to,bool linear) {
    if(!Ready() || !Valid(source) || !Valid(destination) || (source.image==destination.image && source.level==destination.level && source.layer==destination.layer))return false;
    auto* a=ImageOf(source.image);auto* b=ImageOf(destination.image);
    const auto af=Describe(a->desc.format),bf=Describe(b->desc.format);
    const auto as=Mip(a->desc,source.level),bs=Mip(b->desc,destination.level);
    Rect ar=from?*from:Rect{0,0,static_cast<int>(as.width),static_cast<int>(as.height)};
    Rect br=to?*to:Rect{0,0,static_cast<int>(bs.width),static_cast<int>(bs.height)};
    auto valid=[](Rect r,Extent e){return r.left>=0 && r.top>=0 && r.right>r.left && r.bottom>r.top && r.right<=static_cast<int>(e.width) && r.bottom<=static_cast<int>(e.height);};
    if(!valid(ar,as) || !valid(br,bs) || af.aspect!=bf.aspect)return false;
    const bool equalSize=ar.right-ar.left==br.right-br.left && ar.bottom-ar.top==br.bottom-br.top;
    const bool depth=af.aspect!=VK_IMAGE_ASPECT_COLOR_BIT;
    if((depth || af.block || bf.block) && (!equalSize || a->format!=b->format || linear))return false;
    if((a->desc.samples>1 || b->desc.samples>1) && (!equalSize || linear || a->format!=b->format))return false;
    if(a->desc.samples!=b->desc.samples && !(a->desc.samples>1 && b->desc.samples==1))return false;
    // Copy dependency scopes share the existing kind-2 readback aggregate.
    const auto reportCopy=[&](int range,const char* operation) {
        if(range<0 || nextSubmission_==std::numeric_limits<std::uint64_t>::max())return;
        const auto device=shaderDictionary_?shaderDictionary_->device:0;
        ::nfs::LogInfo("PERF_GPU_COPY v=1 device=%llu device_known=%u predicted_submission=%llu state=recorded_unsubmitted ordinal=%u operation=%s src_size=%u,%u src_samples=%u src_format=%u src_level=%u src_layer=%u src_rect=%d,%d,%d,%d dst_size=%u,%u dst_samples=%u dst_format=%u dst_level=%u dst_layer=%u dst_rect=%d,%d,%d,%d filter=%s io=record_inline",
            static_cast<unsigned long long>(device),static_cast<unsigned>(device!=0),
            static_cast<unsigned long long>(nextSubmission_+1),static_cast<unsigned>(range),operation,
            as.width,as.height,a->desc.samples,static_cast<unsigned>(a->desc.format),source.level,source.layer,
            ar.left,ar.top,ar.right,ar.bottom,bs.width,bs.height,b->desc.samples,
            static_cast<unsigned>(b->desc.format),destination.level,destination.layer,
            br.left,br.top,br.right,br.bottom,linear?"linear":"nearest");
    };
    // Copying the exactly known endpoint clear need not read every MSAA sample.
    // Restrict this path to full D24S8 MSAA8 copies. A cached
    // destination view avoids any new allocation/failure path; otherwise fall back.
    if(depth && a!=b && a->image!=b->image && !a->external && !b->external && a->depthOneStencilZero &&
       a->desc.format==Format::Depth24Stencil8 && b->desc.format==Format::Depth24Stencil8 &&
       a->desc.samples==8 && b->desc.samples==8 && a->desc.depth==1 && b->desc.depth==1 &&
       a->desc.levels==1 && b->desc.levels==1 && a->desc.layers==1 && b->desc.layers==1 &&
       source.level==0 && source.layer==0 && destination.level==0 && destination.layer==0 &&
       !linear && as.width==bs.width && as.height==bs.height && !ar.left && !ar.top && !br.left && !br.top &&
       ar.right==static_cast<int>(as.width) && ar.bottom==static_cast<int>(as.height) &&
       br.right==static_cast<int>(bs.width) && br.bottom==static_cast<int>(bs.height)) {
        const auto cached=b->surfaces.find({0,0,0});
        if(cached!=b->surfaces.end() && cached->second) {
            const auto view=cached->second;
            return Record([&](VkCommandBuffer command) {
                // Retain the conservative source dependency and failure ordering.
                if(!UseImage(*a,ImageAccess::Read,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT) ||
                   !UseImage(*b,ImageAccess::Write,depthStages_,depthMask_))return;
                VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
                attachment.imageView=view;attachment.imageLayout=VK_IMAGE_LAYOUT_GENERAL;
                attachment.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;attachment.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
                attachment.clearValue.depthStencil={1.0f,0};
                VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
                info.renderArea.extent={as.width,as.height};info.layerCount=1;
                info.pDepthAttachment=&attachment;info.pStencilAttachment=&attachment;
                const int range=captureEnabled_?BeginGpuRange(GpuRangeKind::Readback):-1;TagGpuRange(range);
                Vk().CmdBeginRendering(command,&info);Vk().CmdEndRendering(command);
                EndGpuRange(range);reportCopy(range,"depth_clear_copy");
                b->depthOneStencilZero=true;
                pipelineDirty_=true;boundPipeline_=VK_NULL_HANDLE;
                boundViewportValid_=boundScissorValid_=false;
                renderingAttachments_=0;secondaryRendering_=false;
            });
        }
    }
    if(depth && a->desc.samples!=b->desc.samples) {
        // Depth cannot use vkCmdResolveImage. Resolve attachment SAMPLE_ZERO
        // preserves the original multisample image and its stencil samples.
        const bool stencil=(af.aspect&VK_IMAGE_ASPECT_STENCIL_BIT)!=0;
        if(as.width!=bs.width || as.height!=bs.height || ar.left || ar.top || br.left || br.top ||
           ar.right!=static_cast<int>(as.width) || ar.bottom!=static_cast<int>(as.height) ||
           br.right!=static_cast<int>(bs.width) || br.bottom!=static_cast<int>(bs.height) ||
           !(runtime_->depthResolve.supportedDepthResolveModes&VK_RESOLVE_MODE_SAMPLE_ZERO_BIT) ||
           (stencil && !(runtime_->depthResolve.supportedStencilResolveModes&VK_RESOLVE_MODE_SAMPLE_ZERO_BIT)))return false;
        const auto sourceView=a->View(source.level,source.layer,false);
        const auto destinationView=b->View(destination.level,destination.layer,false);
        if(!sourceView || !destinationView)return false;
        return Record([&](VkCommandBuffer command) {
            // LOAD/STORE preserves every source sample. Track STORE conservatively
            // as a write, so subsequent sampling and copies receive a dependency.
            if(!UseImage(*a,ImageAccess::Write,depthStages_,depthMask_) ||
               !UseImage(*b,ImageAccess::Write,depthStages_,depthMask_))return;
            VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
            attachment.imageView=sourceView;attachment.imageLayout=VK_IMAGE_LAYOUT_GENERAL;
            attachment.resolveMode=VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
            attachment.resolveImageView=destinationView;attachment.resolveImageLayout=VK_IMAGE_LAYOUT_GENERAL;
            attachment.loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;attachment.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
            info.renderArea.extent={as.width,as.height};info.layerCount=1;
            info.pDepthAttachment=&attachment;
            if(stencil)info.pStencilAttachment=&attachment;
            const int range=captureEnabled_?BeginGpuRange(GpuRangeKind::Readback):-1;TagGpuRange(range);
            Vk().CmdBeginRendering(command,&info);
            Vk().CmdEndRendering(command);
            EndGpuRange(range);reportCopy(range,"depth_resolve");
            // This independent rendering scope must not reuse a prior draw's
            // pipeline/viewport assumptions when ordinary rendering resumes.
            pipelineDirty_=true;boundPipeline_=VK_NULL_HANDLE;
            boundViewportValid_=boundScissorValid_=false;
            renderingAttachments_=0;secondaryRendering_=false;
        });
    }
    if(af.block) {
        const auto aligned=[](Rect r,Extent e){return r.left%4==0 && r.top%4==0 && (r.right%4==0 || r.right==static_cast<int>(e.width)) && (r.bottom%4==0 || r.bottom==static_cast<int>(e.height));};
        if(!aligned(ar,as) || !aligned(br,bs))return false;
    }
    const bool direct=(a->format==b->format && equalSize && !linear);
    if(!direct && a->desc.samples==1 && b->desc.samples==1) {
        VkFormatProperties ap{},bp{};Vk().GetPhysicalDeviceFormatProperties(runtime_->physical,a->format,&ap);Vk().GetPhysicalDeviceFormatProperties(runtime_->physical,b->format,&bp);
        if(!(ap.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_SRC_BIT) || !(bp.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_DST_BIT) ||
           (linear && !(ap.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)))return false;
    }
    return Record([&](VkCommandBuffer command){
        // A same-image copy between distinct subresources still has a write;
        // keep its complete history as Write rather than treating its source separately.
        if(a!=b && !UseImage(*a,ImageAccess::Read,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT))return;
        if(!UseImage(*b,ImageAccess::Write,VK_PIPELINE_STAGE_TRANSFER_BIT,
                     VK_ACCESS_TRANSFER_WRITE_BIT|(a==b?VK_ACCESS_TRANSFER_READ_BIT:0)))return;
        const int range=captureEnabled_?BeginGpuRange(GpuRangeKind::Readback):-1;TagGpuRange(range);
        if(a->desc.samples!=b->desc.samples) {
            VkImageResolve resolve{};resolve.srcSubresource={af.aspect,source.level,source.layer,1};resolve.dstSubresource={bf.aspect,destination.level,destination.layer,1};
            resolve.srcOffset={ar.left,ar.top,0};resolve.dstOffset={br.left,br.top,0};resolve.extent={static_cast<unsigned>(ar.right-ar.left),static_cast<unsigned>(ar.bottom-ar.top),1};
            Vk().CmdResolveImage(command,a->image,VK_IMAGE_LAYOUT_GENERAL,b->image,VK_IMAGE_LAYOUT_GENERAL,1,&resolve);
        } else if(direct) {
            // Copy all present aspects together, including packed depth/stencil.
            VkImageCopy copy{};copy.srcSubresource={af.aspect,source.level,source.layer,1};copy.dstSubresource={af.aspect,destination.level,destination.layer,1};
            copy.srcOffset={ar.left,ar.top,0};copy.dstOffset={br.left,br.top,0};copy.extent={static_cast<unsigned>(ar.right-ar.left),static_cast<unsigned>(ar.bottom-ar.top),1};
            Vk().CmdCopyImage(command,a->image,VK_IMAGE_LAYOUT_GENERAL,b->image,VK_IMAGE_LAYOUT_GENERAL,1,&copy);
        } else {
            VkImageBlit blit{};blit.srcSubresource={af.aspect,source.level,source.layer,1};blit.dstSubresource={bf.aspect,destination.level,destination.layer,1};
            blit.srcOffsets[0]={ar.left,ar.top,0};blit.srcOffsets[1]={ar.right,ar.bottom,1};blit.dstOffsets[0]={br.left,br.top,0};blit.dstOffsets[1]={br.right,br.bottom,1};
            Vk().CmdBlitImage(command,a->image,VK_IMAGE_LAYOUT_GENERAL,b->image,VK_IMAGE_LAYOUT_GENERAL,1,&blit,linear?VK_FILTER_LINEAR:VK_FILTER_NEAREST);
        }
        EndGpuRange(range);reportCopy(range,a->desc.samples!=b->desc.samples?"color_resolve":direct?"copy":"blit");
    });
}

bool VulkanDevice::BeginRendering(unsigned clearFlags,bool secondary) {
    if(occlusionActive_)secondary=false;
    // Bound legacy depth is inactive when both tests are disabled. Clears
    // select attachments independently of the current draw test state.
    const unsigned attachments=clearFlags?((clearFlags&1u?1u:0u)|(clearFlags&6u?2u:0u)):
        (1u|((pipeline_.depth.test || pipeline_.stencil.enabled)?2u:0u)|(auxiliaryColour_.image?4u:0u));
    if(rendering_ && renderingAttachments_==attachments && secondaryRendering_==secondary)return true;
    StopRendering();
    if(runtime_->failed)return false;
    auto* boundColour=ImageOf(colour_.image);auto* boundDepth=ImageOf(depth_.image);
    auto* colour=attachments&1u?boundColour:nullptr;
    auto* depth=attachments&2u?boundDepth:nullptr;
    auto* auxiliary=attachments&4u?ImageOf(auxiliaryColour_.image):nullptr;
    if((!boundColour && !boundDepth) || (colour && (!Valid(colour_) || !colour->desc.target)) || (depth && !Valid(depth_)))return Reject("rendering attachments invalid");
    const auto size=Mip(boundColour?boundColour->desc:boundDepth->desc,boundColour?colour_.level:depth_.level);
    if(depth && (Mip(depth->desc,depth_.level).width<size.width || Mip(depth->desc,depth_.level).height<size.height || (colour && colour->desc.samples!=depth->desc.samples)))return Reject("rendering depth extent/sample mismatch",clearFlags,pipeline_.depth.test,pipeline_.stencil.enabled,attachments);
    VkRenderingAttachmentInfo colourAttachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    if(colour) {
        colourAttachment.imageView=colour->View(colour_.level,colour_.layer,pipeline_.blend.srgbWrite!=0);if(!colourAttachment.imageView)return Reject("rendering colour view",194,pipeline_.blend.srgbWrite);
        colourAttachment.imageLayout=VK_IMAGE_LAYOUT_GENERAL;colourAttachment.loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;colourAttachment.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
    }
    VkRenderingAttachmentInfo depthAttachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    if(depth) {
        depthAttachment.imageView=depth->View(depth_.level,depth_.layer,false);if(!depthAttachment.imageView)return Reject("rendering depth view");
        depthAttachment.imageLayout=VK_IMAGE_LAYOUT_GENERAL;depthAttachment.loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;depthAttachment.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
    }
    std::array<VkRenderingAttachmentInfo,2> colourAttachments{colourAttachment,{}};
    if(attachments&4u) {
        if(!colour || depth || !auxiliary || !Valid(auxiliaryColour_) ||
           !auxiliary->desc.target || auxiliary->desc.format!=Format::BGRA8 ||
           auxiliary->desc.samples!=1 || colour->desc.format!=Format::BGRA8 || colour->desc.samples!=1 ||
           auxiliary->desc.size.width!=size.width || auxiliary->desc.size.height!=size.height)
            return Reject("rendering auxiliary colour invalid");
        auto& extra=colourAttachments[1];extra.sType=VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        extra.imageView=auxiliary->View(auxiliaryColour_.level,auxiliaryColour_.layer,false);
        if(!extra.imageView)return Reject("rendering auxiliary colour view");
        extra.imageLayout=VK_IMAGE_LAYOUT_GENERAL;extra.loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;
        extra.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
    }
    VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};info.renderArea.extent={size.width,size.height};info.layerCount=1;
    if(secondary)info.flags=VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
    if(colour){info.colorAttachmentCount=auxiliary?2u:1u;info.pColorAttachments=colourAttachments.data();}
    if(depth){info.pDepthAttachment=&depthAttachment;if(depth->desc.format==Format::Depth24Stencil8)info.pStencilAttachment=&depthAttachment;}
    // LOAD/STORE, blending, depth tests and clears participate in attachment writes.
    // Consecutive draws remain ordered inside this rendering instance. A restarted
    // instance needs a dependency for the preceding STORE and the following LOAD.
    constexpr VkPipelineStageFlags colourStages=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    constexpr VkAccessFlags colourMask=VK_ACCESS_COLOR_ATTACHMENT_READ_BIT|VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    if(colour && depth && colour!=depth && colour->image!=depth->image) {
        const std::array<VkImageMemoryBarrier,2> barriers{ImageDependency(*colour,colourMask),ImageDependency(*depth,depthMask_)};
        Vk().CmdPipelineBarrier(command_,colour->accessStages|depth->accessStages,
                                ImageDestinationStages(*colour,colourStages)|ImageDestinationStages(*depth,depthStages_),
                                0,0,nullptr,0,nullptr,barriers.size(),barriers.data());
        ++perf_.barriers;
        RememberImageAccess(*colour,ImageAccess::Write,colourStages,colourMask);
        RememberImageAccess(*depth,ImageAccess::Write,depthStages_,depthMask_);
    } else {
        if(colour && !UseImage(*colour,ImageAccess::Write,colourStages,colourMask))return false;
        if(depth && !UseImage(*depth,ImageAccess::Write,depthStages_,depthMask_))return false;
    }
    if(auxiliary && !UseImage(*auxiliary,ImageAccess::Write,colourStages,colourMask))return false;
    renderingColourFormats_={colour?(pipeline_.blend.srgbWrite?Srgb(colour->format):colour->format):VK_FORMAT_UNDEFINED,
        auxiliary?auxiliary->format:VK_FORMAT_UNDEFINED};
    renderingDepthFormat_=depth?depth->format:VK_FORMAT_UNDEFINED;
    renderingSamples_=Samples(colour?colour->desc.samples:depth?depth->desc.samples:1);
    secondaryRendering_=secondary;
    gpuQueries_.renderingRange=BeginGpuRange(GpuRangeKind::Rendering);
    if(gpuQueries_.renderingRange>=0) {
        auto& range=gpuQueries_.ranges[static_cast<unsigned>(gpuQueries_.renderingRange)];
        range.targetWidth=size.width;range.targetHeight=size.height;
        range.targetSamples=static_cast<unsigned>(renderingSamples_);
    }
    renderingBegun_=!secondary;
    if(secondary) {
        // These pointers must outlive preparation, including queued draws and
        // a failed secondary allocation before the first actual begin.
        drawColourAttachments_=colourAttachments;drawDepthAttachment_=depthAttachment;
        drawRenderingInfo_=info;
        drawRenderingInfo_.pColorAttachments=colour?drawColourAttachments_.data():nullptr;
        drawRenderingInfo_.pDepthAttachment=depth?&drawDepthAttachment_:nullptr;
        drawRenderingInfo_.pStencilAttachment=info.pStencilAttachment?&drawDepthAttachment_:nullptr;
    } else Vk().CmdBeginRendering(command_,&info);
    rendering_=true;renderingAttachments_=attachments;return true;
}

bool VulkanDevice::Clear(unsigned flags,unsigned colour,float depth,unsigned stencil) {
    return ClearRectangles({},flags,colour,depth,stencil);
}

bool VulkanDevice::ClearRectangles(std::span<const Rect> rectangles,unsigned flags,unsigned colour,float depth,unsigned stencil) {
    if(!Ready() || flags&~7u || ((flags&1u) && !Valid(colour_)) || ((flags&6u) && !Valid(depth_)) ||
       ((flags&4u) && depth_.image->desc.format!=Format::Depth24Stencil8))return false;
    if(!flags)return true;
    if((colour_.image && !Valid(colour_)) || (depth_.image && !Valid(depth_)))return false;
    const auto size=Mip(colour_.image?colour_.image->desc:depth_.image->desc,colour_.image?colour_.level:depth_.level);
    const VkClearRect fullRect{{{0,0},{size.width,size.height}},0,1};
    std::vector<VkClearRect> regions;
    for(const Rect rect:rectangles) {
        if(rect.left<0 || rect.top<0 || rect.right<rect.left || rect.bottom<rect.top ||
           rect.right>static_cast<int>(size.width) || rect.bottom>static_cast<int>(size.height))return false;
        if(rect.right==rect.left || rect.bottom==rect.top)continue;
        regions.push_back({{{rect.left,rect.top},{static_cast<unsigned>(rect.right-rect.left),static_cast<unsigned>(rect.bottom-rect.top)}},0,1});
    }
    if(!rectangles.empty() && regions.empty())return true;
    if((flags&6u) && (Mip(depth_.image->desc,depth_.level).width<size.width ||
       Mip(depth_.image->desc,depth_.level).height<size.height))return false;
    // A deferred or partial clear must not retain an older full-clear witness.
    if(flags&6u)ImageOf(depth_.image)->depthOneStencilZero=false;
    if(!recording_) {
        // Validate requested attachments; mismatched MSAA is split below.
        auto* target=flags&1u?ImageOf(colour_.image):nullptr;auto* depthTarget=flags&6u?ImageOf(depth_.image):nullptr;
        if((!target && !depthTarget) || (target && !target->desc.target))return false;
        if(depthTarget && (Mip(depthTarget->desc,depth_.level).width<size.width ||
           Mip(depthTarget->desc,depth_.level).height<size.height))return false;
        if((target && !target->View(colour_.level,colour_.layer,pipeline_.blend.srgbWrite!=0)) ||
           (depthTarget && !depthTarget->View(depth_.level,depth_.layer,false)))return false;
        deferredClears_.push_back({colour_,depth_,flags,colour,stencil,pipeline_.blend.srgbWrite,depth,
            std::vector<Rect>(rectangles.begin(),rectangles.end())});
        return true;
    }
    // Vulkan requires matching sample counts within one rendering instance.
    if((flags&1u) && (flags&6u) && colour_.image->desc.samples!=depth_.image->desc.samples)
        return ClearRectangles(rectangles,flags&1u,colour,depth,stencil) &&
               ClearRectangles(rectangles,flags&6u,colour,depth,stencil);
    if(!BeginRendering(flags))return false;
    std::array<VkClearAttachment,2> attachments{};unsigned count=0;
    if(flags&1u) {auto& a=attachments[count++];a.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT;a.colorAttachment=0;
        a.clearValue.color.float32[0]=((colour>>16)&255)/255.f;a.clearValue.color.float32[1]=((colour>>8)&255)/255.f;
        a.clearValue.color.float32[2]=(colour&255)/255.f;a.clearValue.color.float32[3]=((colour>>24)&255)/255.f;}
    if(flags&6u) {auto& a=attachments[count++];if(flags&2u)a.aspectMask|=VK_IMAGE_ASPECT_DEPTH_BIT;if(flags&4u)a.aspectMask|=VK_IMAGE_ASPECT_STENCIL_BIT;a.clearValue.depthStencil={depth,stencil};}
    if(count) {
        CaptureWork();
        Vk().CmdClearAttachments(command_,count,attachments.data(),
            rectangles.empty()?1u:static_cast<unsigned>(regions.size()),rectangles.empty()?&fullRect:regions.data());
        if((flags&6u)==6u && rectangles.empty() && depth_.level==0 && depth_.layer==0 &&
           std::bit_cast<std::uint32_t>(depth)==0x3f800000u && stencil==0) {
            auto* image=ImageOf(depth_.image);
            if(!image->external && image->desc.format==Format::Depth24Stencil8 &&
               image->desc.depth==1 && image->desc.levels==1 && image->desc.layers==1 &&
               size.width==image->desc.size.width && size.height==image->desc.size.height)
                image->depthOneStencilZero=true;
        }
    }
    return true;
}

VkSampler VulkanDevice::Sampler(unsigned slot,bool depth) {
    auto values=samplerStates_[slot];
    if(slot>=16 && depth) {values.magFilter=values.minFilter=Filter::Nearest;values.mipFilter=MipFilter::None;values.anisotropy=1;}
    const auto key=SamplerWords(values);
    if(auto found=samplers_.find(key);found!=samplers_.end())return found->second;
    if(!ValidSampler(values)){Reject("invalid sampler descriptor",slot,slot);return VK_NULL_HANDLE;}
    VkSamplerCreateInfo create{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    create.magFilter=values.magFilter==Filter::Nearest?VK_FILTER_NEAREST:VK_FILTER_LINEAR;
    create.minFilter=values.minFilter==Filter::Nearest?VK_FILTER_NEAREST:VK_FILTER_LINEAR;
    create.mipmapMode=values.mipFilter==MipFilter::Linear?VK_SAMPLER_MIPMAP_MODE_LINEAR:VK_SAMPLER_MIPMAP_MODE_NEAREST;
    create.addressModeU=ApiAddress(values.addressU);create.addressModeV=ApiAddress(values.addressV);create.addressModeW=ApiAddress(values.addressW);
    create.mipLodBias=values.lodBias;
    if(std::abs(values.lodBias)>runtime_->properties.limits.maxSamplerLodBias){Reject("sampler LOD bias",slot,slot,std::bit_cast<unsigned>(values.lodBias));return VK_NULL_HANDLE;}
    create.minLod=static_cast<float>(values.minimumLod);create.maxLod=values.mipFilter!=MipFilter::None?VK_LOD_CLAMP_NONE:create.minLod;
    create.anisotropyEnable=values.magFilter==Filter::Anisotropic || values.minFilter==Filter::Anisotropic;
    if(create.anisotropyEnable && !runtime_->features.samplerAnisotropy){Reject("sampler anisotropy unavailable",slot,slot);return VK_NULL_HANDLE;}
    create.maxAnisotropy=std::clamp(static_cast<float>(values.anisotropy),1.f,runtime_->properties.limits.maxSamplerAnisotropy);
    if(values.borderColour==0)create.borderColor=VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    else if(values.borderColour==0xff000000u)create.borderColor=VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
    else if(values.borderColour==0xffffffffu)create.borderColor=VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    else if(values.addressU==AddressMode::Border || values.addressV==AddressMode::Border || values.addressW==AddressMode::Border){Reject("sampler border colour",slot,slot,values.borderColour);return VK_NULL_HANDLE;}
    VkSampler sampler=VK_NULL_HANDLE;
    if(!Result(Vk().CreateSampler(runtime_->device,&create,nullptr,&sampler),"sampler"))return VK_NULL_HANDLE;
    samplers_.emplace(key,sampler);return sampler;
}

VkDescriptorSet VulkanDevice::UniformDescriptor(const std::array<VkDescriptorBufferInfo,3>& buffers) {
    auto& key=descriptorKey_;key.clear();key.reserve(8);
    key.push_back(runtime_->uniformAllocationEpoch);
    for(const auto& buffer:buffers)key.push_back(std::bit_cast<std::uint64_t>(buffer.buffer));
    // Preserve the fixed-range key; only larger raw VS banks need a fifth word.
    if(buffers[0].range!=4096)key.push_back(buffers[0].range);
    const auto hash=RenderKeyHash{}(key);
    auto set=uniformDescriptorCache_.Find(key,hash);
    if(!set) {
        ++perf_.descriptorMisses;++perf_.uniformDescriptorMisses;
        set=AllocateDescriptor(true);if(!set)return VK_NULL_HANDLE;
        std::array<VkWriteDescriptorSet,3> writes{};
        for(unsigned index=0;index<buffers.size();++index) {
            auto& write=writes[index];write.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write.dstSet=set;write.dstBinding=index==2?38:index;
            write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
            write.pBufferInfo=&buffers[index];
        }
        Vk().UpdateDescriptorSets(runtime_->device,writes.size(),writes.data(),0,nullptr);
        uniformDescriptorCache_.Insert(key,hash,set);
    } else {
        ++perf_.descriptorHits;++perf_.uniformDescriptorHits;
    }
    return set;
}

VkDescriptorSet VulkanDevice::Descriptors() {
    std::optional<PerfTimer> timer;
    if(captureEnabled_)timer.emplace(perf_.descriptorsMs);
    if(descriptorResourceEpoch_!=runtime_->descriptorResourceEpoch) {
        descriptorResourceEpoch_=runtime_->descriptorResourceEpoch;
        lastDescriptor_=VK_NULL_HANDLE;descriptorBindingsDirty_=true;
        uniformDescriptor_=VK_NULL_HANDLE;
    }
    const bool bindingsUnchanged=lastDescriptor_ && !descriptorBindingsDirty_;
    const unsigned vertexBytes=vertex_->uniformBytes;
    const unsigned fragmentBytes=fragment_->uniformBytes;
    const std::array<VkDeviceSize,3> uniformSizes{vertex_->objectZeroCopy?RawObjectBankBytes():4096u,4096,64};
    // Dependencies are processed by Prepare on every draw. If shader/image/
    // sampler bindings and uniform contents are unchanged, the previous set
    // and its dynamic offsets still name exactly the same immutable slices.
    if(bindingsUnchanged && lastDescriptorBuffers_[0].range==uniformSizes[0] &&
       cachedConstantVersions_==constantVersions_ &&
       cachedUniformLengths_[0]>=vertexBytes && cachedUniformLengths_[1]>=fragmentBytes &&
       std::memcmp(cachedUniformBytes_.data()+8192,parameters_.data(),sizeof(parameters_))==0) {
        ++perf_.descriptorHits;++perf_.descriptorFastHits;perf_.reused+=8256;
        return lastDescriptor_;
    }
    // A failed preparation must not make the previous set eligible for reuse.
    descriptorBindingsDirty_=true;
    const std::uint32_t sampledMask=vertex_->sampledMask|fragment_->sampledMask;
    if(!bindingsUnchanged) {
        unsigned shadowDepth=0,shadowFilters=0;
        for(unsigned slot=16;slot<32;++slot) {
            const unsigned bit=1u<<(slot-16);
            if(sampledMask&(1u<<slot)) {
                SampledImage(slot);
                if(sampledCache_[slot].depth)shadowDepth|=bit;
            }
            if(samplerStates_[slot].magFilter!=Filter::Nearest)shadowFilters|=bit;
            if(samplerStates_[slot].minFilter!=Filter::Nearest)shadowFilters|=bit<<16;
        }
        parameters_[3][2]=std::bit_cast<float>(shadowDepth);
        parameters_[3][3]=std::bit_cast<float>(shadowFilters);
    }
    const auto alignment=runtime_->properties.limits.minUniformBufferOffsetAlignment;
    if(!alignment || alignment>std::numeric_limits<std::size_t>::max())return VK_NULL_HANDLE;
    // Compact material blocks for vertex/fragment, followed by draw parameters.
    constexpr std::array<std::size_t,3> shadowOffsets{0,4096,8192};
    bool sameUniformBuffers=uniformDescriptor_!=VK_NULL_HANDLE &&
        lastDescriptorBuffers_[0].range==uniformSizes[0];
    for(unsigned index=0;index<3;++index) {
        const auto bytes=static_cast<std::size_t>(index==0?vertexBytes:index==1?fragmentBytes:uniformSizes[index]);
        const void* source=index==2?static_cast<const void*>(parameters_.data()):ConstantBytes(index);
        auto& uniform=cachedUniforms_[index];
        auto* shadow=cachedUniformBytes_.data()+shadowOffsets[index];
        const bool unchangedVersion=index<2 && cachedConstantVersions_[index]==constantVersions_[index];
        if(uniform.allocation && cachedUniformLengths_[index]>=bytes &&
           (index!=0 || uniformSizes[0]==4096 || (uniform.offset<=uniform.allocation->size &&
            uniformSizes[0]<=uniform.allocation->size-uniform.offset)) &&
           (unchangedVersion || std::memcmp(shadow,source,bytes)==0)) {
            perf_.reused+=bytes;
            // A newer version may have changed bytes outside this shader's
            // prefix. Do not certify that stale tail when a later shader grows.
            if(!unchangedVersion)cachedUniformLengths_[index]=static_cast<unsigned>(bytes);
            if(index<2)cachedConstantVersions_[index]=constantVersions_[index];
            // Published slices were validated before publication and remain
            // immutable through command restarts until CleanupFrame clears them.
            continue;
        }
        // A changed block gets a new slice: earlier descriptor sets still
        // reference their original contents, including across Drain calls.
        // FS and draw-parameter uploads must not separate adjacent immutable
        // VS slices used directly by the object shader's instance array.
        auto& arena=index==0?vertexUniformArena_:uniformArena_;
        const auto updated=ArenaSlice(arena,bytes,static_cast<std::size_t>(alignment),
                                      4u*1024*1024,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,uniformSizes[index]);
        if(!updated.allocation){Reject("uniform allocation",index,bytes);return VK_NULL_HANDLE;}
        if(updated.offset>std::numeric_limits<std::uint32_t>::max() || static_cast<std::size_t>(updated.offset)%static_cast<std::size_t>(alignment) ||
           updated.offset>updated.allocation->size || uniformSizes[index]>updated.allocation->size-updated.offset) {
            Reject("dynamic uniform range",index,updated.offset,uniformSizes[index]);return VK_NULL_HANDLE;
        }
        std::memcpy(static_cast<std::byte*>(updated.allocation->mapped)+updated.offset,source,bytes);
        std::memcpy(shadow,source,bytes);
        uniform=updated;perf_.uploaded+=bytes;
        cachedUniformLengths_[index]=static_cast<unsigned>(bytes);
        if(index<2)cachedConstantVersions_[index]=constantVersions_[index];
        // Bind-time offsets select immutable slices without rewriting descriptors.
        // Dynamic offsets follow ascending bindings: 0, 1, then 38.
        dynamicOffsets_[index]=static_cast<std::uint32_t>(uniform.offset);
        if(uniform.allocation->buffer!=lastDescriptorBuffers_[index].buffer) {
            sameUniformBuffers=false;
            // Keep a later bank/allocation failure from reusing the old set
            // with this already published slice on the next preparation attempt.
            uniformDescriptor_=VK_NULL_HANDLE;
        }
    }
    if(!sameUniformBuffers) {
        // Only a changed backing buffer or an invalidated descriptor needs
        // complete descriptor inputs. Unchanged banks retain their exact offsets.
        std::array<VkDescriptorBufferInfo,3> buffers;
        for(unsigned index=0;index<buffers.size();++index) {
            const auto& uniform=cachedUniforms_[index];
            buffers[index]={uniform.allocation->buffer,0,uniformSizes[index]};
            dynamicOffsets_[index]=static_cast<std::uint32_t>(uniform.offset);
        }
        uniformDescriptor_=UniformDescriptor(buffers);
        if(!uniformDescriptor_)return VK_NULL_HANDLE;
        lastDescriptorBuffers_=buffers;
    }
    // New constants normally occupy another slice of the same arena buffer.
    // Only bind-time offsets change; no image/key/descriptor work is needed.
    if(bindingsUnchanged) {
        descriptorBindingsDirty_=false;
        ++perf_.descriptorHits;++perf_.descriptorOffsetHits;
        return lastDescriptor_;
    }
    // Only usedMask slots are populated, inspected, written or published.
    std::array<VkDescriptorImageInfo,32> images;
    std::uint32_t usedMask=0;
    for(auto pending=sampledMask;pending;pending&=pending-1) {
        const unsigned slot=std::countr_zero(pending);
        // Undeclared shader bindings need no descriptor write. Keep fallback
        // images and validation for every binding that either shader uses.
        const bool cube=vertex_->cube[slot] || fragment_->cube[slot];
        const bool volume=vertex_->volume[slot] || fragment_->volume[slot];
        auto* image=SampledImage(slot);
        auto& cached=sampledCache_[slot];
        if(!cached.descriptorValid) {
            if(!image){Reject("sampled image missing",slot,slot);return VK_NULL_HANDLE;}
            if(image->desc.samples!=1){Reject("sampled image multisampled (slot,samples)",slot,slot,image->desc.samples);return VK_NULL_HANDLE;}
            if((image->desc.layers==6)!=cube || (image->desc.depth>1)!=volume){Reject("sampled image dimension (slot,shaderCube,imageLayers)",slot,slot,cube,image->desc.layers);return VK_NULL_HANDLE;}
            const auto view=image->SampleView(samplerStates_[slot].srgb);
            const auto saved=samplerStates_[slot];
            const auto sampler=Sampler(slot,cached.depth);
            if(!view){Reject("sampled image view (slot,sRGB,format)",slot,slot,saved.srgb,static_cast<unsigned>(image->desc.format));return VK_NULL_HANDLE;}
            if(!sampler){Reject("sampler creation",slot,slot);return VK_NULL_HANDLE;}
            cached.descriptor={sampler,view,VK_IMAGE_LAYOUT_GENERAL};
            cached.descriptorValid=true;
        }
        images[slot]=cached.descriptor;
        usedMask|=1u<<slot;
    }
    // Reuse only an immutable set whose complete descriptor contents match.
    // Image dependencies run on every draw; descriptor validation is repeated
    // whenever its image, shader dimension or sampler state changes.
    bool same=lastDescriptor_ && usedMask==lastDescriptorMask_;
    for(auto pending=usedMask;same && pending;pending&=pending-1) {
        const unsigned i=std::countr_zero(pending);
        same=images[i].imageView==lastDescriptorImages_[i].imageView &&
             images[i].sampler==lastDescriptorImages_[i].sampler &&
             images[i].imageLayout==lastDescriptorImages_[i].imageLayout;
    }
    if(same){++perf_.descriptorHits;descriptorBindingsDirty_=false;return lastDescriptor_;}
    auto& key=descriptorKey_;
    key.clear();key.reserve(1+1+32*2);
    // Vulkan handles may be reused after destruction. Old descriptor sets must
    // never be mistaken for bindings of a newly created object at that handle.
    key.push_back(runtime_->descriptorResourceEpoch);
    key.push_back(usedMask);
    for(auto pending=usedMask;pending;pending&=pending-1) {
        const unsigned i=std::countr_zero(pending);
        key.push_back(std::bit_cast<std::uint64_t>(images[i].imageView));
        key.push_back(std::bit_cast<std::uint64_t>(images[i].sampler));
    }
    const auto keyHash=RenderKeyHash{}(key);
    if(const auto found=descriptorCache_.Find(key,keyHash)) {
        ++perf_.descriptorHits;
        lastDescriptor_=found;lastDescriptorMask_=usedMask;
        for(auto pending=usedMask;pending;pending&=pending-1) {
            const unsigned slot=std::countr_zero(pending);
            lastDescriptorImages_[slot]=images[slot];
        }
        descriptorBindingsDirty_=false;
        return lastDescriptor_;
    }
    ++perf_.descriptorMisses;
    // A set is updated at most once between CleanupFrame calls, even if a
    // mid-frame Drain submits and restarts the single command buffer.
    const auto set=AllocateDescriptor(false);if(!set)return VK_NULL_HANDLE;
    // Most draws reuse a set. Construct write records only on an actual miss.
    std::array<VkWriteDescriptorSet,32> writes{};
    unsigned count=0;
    for(auto pending=usedMask;pending;pending&=pending-1) {
        const unsigned slot=std::countr_zero(pending);
        auto& write=writes[count++];write.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet=set;write.dstBinding=6+slot;
        write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;write.pImageInfo=&images[slot];
    }
    Vk().UpdateDescriptorSets(runtime_->device,count,writes.data(),0,nullptr);
    lastDescriptor_=set;lastDescriptorMask_=usedMask;
    for(auto pending=usedMask;pending;pending&=pending-1) {
        const unsigned slot=std::countr_zero(pending);
        lastDescriptorImages_[slot]=images[slot];
    }
    // Keep the lookup bounded; cached sets remain immutable across frames.
    descriptorCache_.Insert(key,keyHash,set);
    descriptorBindingsDirty_=false;
    return set;
}

VkFormat VertexFormat(const VertexAttribute& attribute) {
    const unsigned count=attribute.components;if(!count || count>4)return VK_FORMAT_UNDEFINED;
    if(attribute.bgra)return count==4 && attribute.type==VertexAttribute::Type::Byte && attribute.normalized?VK_FORMAT_B8G8R8A8_UNORM:VK_FORMAT_UNDEFINED;
    static constexpr VkFormat floats[]={VK_FORMAT_R32_SFLOAT,VK_FORMAT_R32G32_SFLOAT,VK_FORMAT_R32G32B32_SFLOAT,VK_FORMAT_R32G32B32A32_SFLOAT};
    static constexpr VkFormat halves[]={VK_FORMAT_R16_SFLOAT,VK_FORMAT_R16G16_SFLOAT,VK_FORMAT_R16G16B16_SFLOAT,VK_FORMAT_R16G16B16A16_SFLOAT};
    static constexpr VkFormat bytes[]={VK_FORMAT_R8_USCALED,VK_FORMAT_R8G8_USCALED,VK_FORMAT_R8G8B8_USCALED,VK_FORMAT_R8G8B8A8_USCALED};
    static constexpr VkFormat byteNorm[]={VK_FORMAT_R8_UNORM,VK_FORMAT_R8G8_UNORM,VK_FORMAT_R8G8B8_UNORM,VK_FORMAT_R8G8B8A8_UNORM};
    static constexpr VkFormat shorts[]={VK_FORMAT_R16_SSCALED,VK_FORMAT_R16G16_SSCALED,VK_FORMAT_R16G16B16_SSCALED,VK_FORMAT_R16G16B16A16_SSCALED};
    static constexpr VkFormat shortNorm[]={VK_FORMAT_R16_SNORM,VK_FORMAT_R16G16_SNORM,VK_FORMAT_R16G16B16_SNORM,VK_FORMAT_R16G16B16A16_SNORM};
    switch(attribute.type) {
        case VertexAttribute::Type::Float:return floats[count-1];case VertexAttribute::Type::Half:return halves[count-1];
        case VertexAttribute::Type::Byte:return attribute.normalized?byteNorm[count-1]:bytes[count-1];
        case VertexAttribute::Type::Short:return attribute.normalized?shortNorm[count-1]:shorts[count-1];
    }
    return VK_FORMAT_UNDEFINED;
}

NativeShader* VulkanDevice::ParticleAlpha0Fragment() {
    if(runtime_->failed)return nullptr;
    if(particleAlpha0Unavailable_ ||
       !vertex_->particleAlpha0VertexInput || !fragment_->particleAlpha0FragmentInput ||
       fragment_->uniformBytes!=80 || auxiliaryColour_.image ||
       pipeline_.blend.srgbWrite || pipeline_.blend.colourMask!=15 ||
       !pipeline_.raster.multisample || pipeline_.raster.sampleMask!=0xffffffffu ||
       !pipeline_.blend.enabled || pipeline_.blend.source!=BlendFactor::SourceAlpha ||
       (pipeline_.blend.destination!=BlendFactor::InverseSourceAlpha &&
        pipeline_.blend.destination!=BlendFactor::One) ||
       pipeline_.blend.operation!=BlendOperation::Add || pipeline_.blend.separateAlpha ||
       pipeline_.depth.write || pipeline_.stencil.enabled || pipeline_.fragment.alphaTest ||
       (std::bit_cast<std::uint32_t>(parameters_[0][0])&0x7fffffffu)!=0)
        return fragment_;
    auto* target=ImageOf(colour_.image);
    if(!target || target->desc.format!=Format::BGRA8 || target->desc.samples!=8 ||
       target->format!=VK_FORMAT_B8G8R8A8_UNORM || colour_.level!=0 || colour_.layer!=0)
        return fragment_;
    auto* shadow=ImageOf(textures_[19]);
    if(!shadow || shadow->desc.format!=Format::Depth24Stencil8 || shadow->desc.samples!=1)
        return fragment_;
    // This backend fixes alphaToCoverageEnable and sampleShadingEnable to false.
    // CreateShader gives this module a distinct live serial and full-content recipe hash.
    if(!particleAlpha0Shader_) {
        particleAlpha0Creating_=true;
        particleAlpha0Shader_=CreateShader({Stage::Fragment,assets::XboxParticleCode(assets::XboxParticleModule::Alpha0Fragment),80});
        particleAlpha0Creating_=false;
        if(!particleAlpha0Shader_) {
            particleAlpha0Unavailable_=true;
            return runtime_->failed?nullptr:fragment_;
        }
    }
    auto* specialized=ShaderOf(particleAlpha0Shader_.get());
    if(!specialized)return nullptr;
    if(specialized->uniformBytes!=fragment_->uniformBytes ||
       specialized->sampledMask!=fragment_->sampledMask ||
       specialized->cubeMask!=fragment_->cubeMask || specialized->volumeMask!=fragment_->volumeMask) {
        particleAlpha0Unavailable_=true;return runtime_->failed?nullptr:fragment_;
    }
    return specialized;
}

VkPipeline VulkanDevice::Pipeline(Primitive primitive) {
    auto* effectiveFragment=ParticleAlpha0Fragment();if(!effectiveFragment)return VK_NULL_HANDLE;
    auto* colour=ImageOf(colour_.image);auto* depth=(pipeline_.depth.test || pipeline_.stencil.enabled)?ImageOf(depth_.image):nullptr;
    const VkFormat colourFormat=colour?(pipeline_.blend.srgbWrite?Srgb(colour->format):colour->format):VK_FORMAT_UNDEFINED;
    const VkFormat depthFormat=depth?depth->format:VK_FORMAT_UNDEFINED;
    const VkFormat auxiliaryFormat=auxiliaryColour_.image?VK_FORMAT_B8G8R8A8_UNORM:VK_FORMAT_UNDEFINED;
    const auto samples=Samples(colour?colour->desc.samples:depth?depth->desc.samples:1);
    if(colour && !colourFormat){Reject("pipeline colour format (sRGB,format)",0,pipeline_.blend.srgbWrite,colour->format);return VK_NULL_HANDLE;}
    const std::array<std::uint64_t,7> signature{vertex_->serial,effectiveFragment->serial,static_cast<unsigned>(primitive),
        static_cast<unsigned>(colourFormat),static_cast<unsigned>(depthFormat),static_cast<unsigned>(samples),
        static_cast<unsigned>(auxiliaryFormat)};
    if(!pipelineDirty_ && lastPipeline_ && signature==pipelineSignature_) {
        ++perf_.pipelineFastHits;return lastPipeline_;
    }
    // Failed preparation must never validate a partially rebuilt key.
    pipelineDirty_=true;
    const auto remember=[&](VkPipeline pipeline) {
        pipelineSignature_=signature;pipelineDirty_=false;
        if(pipeline && effectiveFragment!=fragment_ && !particleAlpha0Announced_) {
            ::nfs::platform::render::detail::ScopedNativeFpEnvironment floatingPoint;
            const int savedErrno=errno;
            ::nfs::LogInfo("Vulkan particle alpha0 selected: effective_hash=%llu effective_serial=%llu generic_serial=%llu vertex_serial=%llu colour_format=%u samples=%u colour_mask=15 sample_mask=ffffffff blend_src=SrcAlpha blend_dst=%u blend_op=Add separate_alpha=0 depth_write=0 stencil=0 alpha_test=0 a2c=0 sample_shading=0 shadow_format=D24S8 shadow_samples=1 (first successful pipeline per device)",
                static_cast<unsigned long long>(effectiveFragment->contentHash),
                static_cast<unsigned long long>(effectiveFragment->serial),
                static_cast<unsigned long long>(fragment_->serial),
                static_cast<unsigned long long>(vertex_->serial),static_cast<unsigned>(colourFormat),
                static_cast<unsigned>(samples),static_cast<unsigned>(pipeline_.blend.destination));
            errno=savedErrno;
            particleAlpha0Announced_=true;
        }
        return pipeline;
    };
    auto& key=pipelineKey_;
    key.assign(signature.begin(),signature.end());
    // Only state baked into VkGraphicsPipeline belongs in this key. Fog,
    // alpha test and other shader parameters are uploaded per draw.
    const auto words=PipelineKeyWords(pipeline_);
    key.insert(key.end(),words.begin(),words.end());
    auto& attributes=pipelineAttributes_;
    auto& bindings=pipelineBindings_;
    // Input validation depends on layout and strides, independently of shaders
    // and raster state. Reuse the validated descriptions across pipeline changes.
    if(pipelineInputDirty_) {
        attributes.clear();pipelineInputKey_.clear();
        bindings.clear();
        std::array<bool,16> used{};
        for(const auto& attribute:attributes_) {
            if(attribute.stream>=16 || attribute.location>=runtime_->properties.limits.maxVertexInputAttributes || attribute.offset>runtime_->properties.limits.maxVertexInputAttributeOffset){Reject("vertex attribute limits (stream,location,offset)",attribute.location,attribute.stream,attribute.location,attribute.offset);return VK_NULL_HANDLE;}
            auto format=VertexFormat(attribute);
            if(attribute.bgra && format && !NativeBGRA())format=VK_FORMAT_R8G8B8A8_UNORM;
            if(!format){Reject("vertex format (components,type,normalized)",attribute.location,attribute.components,static_cast<unsigned>(attribute.type),attribute.normalized);return VK_NULL_HANDLE;}
            const auto& properties=runtime_->FormatProperties(format);
            if(!(properties.bufferFeatures&VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT)){Reject("vertex format unsupported by GPU",attribute.location,format);return VK_NULL_HANDLE;}
            attributes.push_back({attribute.location,attribute.stream,format,attribute.offset});
            pipelineInputKey_.insert(pipelineInputKey_.end(),{attribute.location,attribute.stream,static_cast<unsigned>(format),attribute.offset,strides_[attribute.stream]});
            if(!used[attribute.stream]) {
                if(strides_[attribute.stream]>runtime_->properties.limits.maxVertexInputBindingStride){Reject("vertex stride limit (stream,stride,limit)",attribute.stream,attribute.stream,strides_[attribute.stream],runtime_->properties.limits.maxVertexInputBindingStride);return VK_NULL_HANDLE;}
                bindings.push_back({attribute.stream,strides_[attribute.stream],VK_VERTEX_INPUT_RATE_VERTEX});used[attribute.stream]=true;
            }
        }
        pipelineInputDirty_=false;
    }
    key.insert(key.end(),pipelineInputKey_.begin(),pipelineInputKey_.end());
    if(lastPipelineKey_ && key==*lastPipelineKey_)return remember(lastPipeline_);
    if(auto found=pipelines_.find(key);found!=pipelines_.end()) {
        lastPipelineKey_=&found->first;lastPipeline_=found->second;return remember(lastPipeline_);
    }
    detail::VulkanPipelineRecipe recipe;
    recipe.vertexHash=vertex_->contentHash;recipe.fragmentHash=effectiveFragment->contentHash;
    recipe.primitive=static_cast<unsigned>(primitive);recipe.colourFormat=colourFormat;
    recipe.depthFormat=depthFormat;recipe.samples=static_cast<unsigned>(samples);
    recipe.auxiliaryColourFormat=auxiliaryFormat;
    recipe.pipeline=pipeline_;
    recipe.attributes=attributes;recipe.bindings=bindings;
    const auto stableKey=RecipeKey(recipe);
    VkPipeline pipeline=VK_NULL_HANDLE;
    std::uint64_t creationNs=0;
    if(const auto found=warmedPipelines_.find(stableKey);found!=warmedPipelines_.end()) {
        pipeline=found->second;warmedPipelines_.erase(found);
        // A duplicate hash can select another live shader pair at the next
        // warmup. Reconsider every recipe that could share this stable key.
        InvalidatePrewarmRecipes(0,recipe.vertexHash);
    } else pipeline=BuildPipeline(recipe,vertex_->module,effectiveFragment->module,pipelineRecipes_.Full()?&creationNs:nullptr);
    if(!pipeline)return VK_NULL_HANDLE;
    if(pipelineRecipes_.Append(recipe,creationNs))savePipelineRecipes_=true;
    const auto inserted=pipelines_.emplace(key,pipeline).first;
    lastPipelineKey_=&inserted->first;lastPipeline_=pipeline;
    runtime_->pipelineCount=pipelines_.size();return remember(pipeline);
}

std::vector<std::uint64_t> VulkanDevice::RecipeKey(const detail::VulkanPipelineRecipe& recipe) const {
    std::vector<std::uint64_t> key{recipe.vertexHash,recipe.fragmentHash,recipe.primitive,
        recipe.colourFormat,recipe.depthFormat,recipe.samples,recipe.auxiliaryColourFormat};
    for(auto word:PipelineKeyWords(recipe.pipeline))key.push_back(word);
    for(const auto& a:recipe.attributes) {
        key.insert(key.end(),{a.location,a.binding,static_cast<unsigned>(a.format),a.offset});
        const auto found=std::find_if(recipe.bindings.begin(),recipe.bindings.end(),
            [&](const auto& b){return b.binding==a.binding;});
        key.push_back(found==recipe.bindings.end()?0:found->stride);
    }
    return key;
}

void VulkanDevice::InvalidatePrewarmRecipes(unsigned stage,std::uint64_t hash) {
    const auto found=prewarmDependencies_[stage].find(hash);
    if(found!=prewarmDependencies_[stage].end())
        for(const auto index:found->second.indices)prewarmRecipes_[index].pending=true;
}

void VulkanDevice::WarmPipelines() {
    if(!pipelineLayout_)return;
    const auto recipeCount=pipelineRecipes_.WarmupCount();
    while(prewarmIndexedRecipes_<recipeCount) {
        const auto index=prewarmIndexedRecipes_;
        const auto& recipe=pipelineRecipes_.WarmupRecipe(index);
        if(prewarmRecipes_.size()==index)prewarmRecipes_.push_back({RecipeKey(recipe),true});
        // Publish the indexed count only after both dependency lists exist.
        // If preparation unwinds, an already-added edge is not duplicated.
        for(unsigned stage=0;stage<2;++stage) {
            auto& indices=prewarmDependencies_[stage][stage?recipe.fragmentHash:recipe.vertexHash].indices;
            if(indices.empty() || indices.back()!=index)indices.push_back(index);
        }
        ++prewarmIndexedRecipes_;
    }
    if(!recipeCount)return;

    // Insertion may rehash the registry and change the last duplicate even for
    // an unrelated hash. Resolve its exact iteration order once per trigger,
    // rather than once per recipe. Reset ALL scratch before reading any of it,
    // including after a previous warmup unwound. No other path reads current.
    for(auto& dependencies:prewarmDependencies_)
        for(auto& [hash,dependency]:dependencies)dependency.current=nullptr;
    for(const auto pointer:runtime_->shaders) {
        auto* shader=static_cast<NativeShader*>(const_cast<void*>(pointer));
        unsigned stage;
        if(shader->stage==Stage::Vertex)stage=0;
        else if(shader->stage==Stage::Fragment)stage=1;
        else continue;
        const auto found=prewarmDependencies_[stage].find(shader->contentHash);
        if(found!=prewarmDependencies_[stage].end())found->second.current=shader;
    }
    for(auto& dependencies:prewarmDependencies_) {
        for(auto& [hash,dependency]:dependencies) {
            const bool hasShader=dependency.current!=nullptr;
            if(hasShader!=dependency.hadShader || (hasShader && dependency.current->serial!=dependency.serial))
                for(const auto index:dependency.indices)prewarmRecipes_[index].pending=true;
            dependency.hadShader=hasShader;
            if(hasShader)dependency.serial=dependency.current->serial;
        }
    }

    // Only the driver call runs concurrently. Packets stay in place, and all
    // borrowed recipe arrays/modules remain owner-held until the group joins.
    constexpr unsigned maximumBatch=8;
    struct WarmBatch {
        PFN_vkCreateGraphicsPipelines createPipeline;
        VkDevice device;
        VkPipelineCache cache;
        std::array<PreparedPipeline,maximumBatch> packets;
        std::array<std::size_t,maximumBatch> indices{};
        std::array<VkPipeline,maximumBatch> pipelines{};
        std::array<VkResult,maximumBatch> results{};
        VkPipelineCreationFeedback feedback{};
        VkPipelineCreationFeedbackCreateInfo feedbackInfo{VK_STRUCTURE_TYPE_PIPELINE_CREATION_FEEDBACK_CREATE_INFO};
        unsigned count=0;
        WarmBatch(PFN_vkCreateGraphicsPipelines create,VkDevice device,VkPipelineCache cache)
            : createPipeline(create),device(device),cache(cache) {}
    } batch{Vk().CreateGraphicsPipelines,runtime_->device,runtime_->pipelineCache};
    std::optional<platform::ComputeTaskGroup> group;
    unsigned warmed=0;
    const auto create=[](void* context,unsigned index) {
        auto& batch=*static_cast<WarmBatch*>(context);
        batch.results[index]=batch.createPipeline(batch.device,batch.cache,1,
            &batch.packets[index].create,nullptr,&batch.pipelines[index]);
    };
    bool parallel=false;
    const auto flush=[&](bool alreadyCreated=false) {
        if(!batch.count)return;
        bool submitted=false,complete=alreadyCreated;
        if(!alreadyCreated && parallel && batch.count>1) {
            if(!group)group.emplace();
            if(*group && group->ParticipantCount()>1) {
                submitted=group->Submit(batch.count,create,&batch);
                if(submitted)complete=group->Wait();
            }
        }
        // Submit false admits no callbacks. A cancelled submitted batch is
        // joined but never replayed; every recipe remains pending instead.
        if(!alreadyCreated && !submitted) {
            for(unsigned i=0;i<batch.count;++i)create(&batch,i);
            complete=true;
        }
        for(unsigned i=0;i<batch.count;++i) {
            auto& pipeline=batch.pipelines[i];
            if(complete && Result(batch.results[i],"graphics pipeline") && pipeline) {
                auto& prepared=prewarmRecipes_[batch.indices[i]];
                if(warmedPipelines_.emplace(prepared.key,pipeline).second) {
                    pipeline=VK_NULL_HANDLE;
                    ++warmed;
                }
                prepared.pending=false;
            }
            // Errors may return partial nonnull outputs. Never leak these
            // or an uncommitted duplicate, and keep failed recipes pending.
            if(pipeline) {
                Vk().DestroyPipeline(runtime_->device,pipeline,nullptr);
                pipeline=VK_NULL_HANDLE;
            }
        }
        batch.count=0;
    };
    std::size_t nextIndex=0;
    const auto prepareNext=[&] {
        while(nextIndex<recipeCount) {
            const auto index=nextIndex++;
            auto& prepared=prewarmRecipes_[index];
            if(!prepared.pending)continue;
            const auto& recipe=pipelineRecipes_.WarmupRecipe(index);
            const auto& key=prepared.key;
            if(batch.count==maximumBatch)flush();
            // A repeated stable key observes the earlier result before deciding
            // whether it needs a build, preserving the original first success.
            for(unsigned i=0;i<batch.count;++i) {
                if(prewarmRecipes_[batch.indices[i]].key==key) {flush();break;}
            }
            if(warmedPipelines_.contains(key)){prepared.pending=false;continue;}
            NativeShader* vertex=prewarmDependencies_[0].find(recipe.vertexHash)->second.current;
            NativeShader* fragment=prewarmDependencies_[1].find(recipe.fragmentHash)->second.current;
            if(!vertex || !fragment || !vertex->module || !fragment->module) {
                prepared.pending=false;continue;
            }
            // Already-used variants need no duplicate warmed pipeline.
            auto liveKey=key;liveKey[0]=vertex->serial;liveKey[1]=fragment->serial;
            if(pipelines_.contains(liveKey)){prepared.pending=false;continue;}
            if(!PreparePipeline(recipe,vertex->module,fragment->module,batch.packets[batch.count]))continue;
            batch.indices[batch.count]=index;
            batch.results[batch.count]=VK_NOT_READY;
            ++batch.count;
            return true;
        }
        return false;
    };
    const auto run=[&] {
        // Probe the trigger's first real creation without repeating driver work.
        // Invalid feedback and cache-ready/short work retain scalar behavior.
        auto& packet=batch.packets[0];
        batch.feedbackInfo.pNext=packet.create.pNext;
        batch.feedbackInfo.pPipelineCreationFeedback=&batch.feedback;
        packet.create.pNext=&batch.feedbackInfo;
        create(&batch,0);
        packet.create.pNext=batch.feedbackInfo.pNext;
        parallel=batch.results[0]==VK_SUCCESS && batch.pipelines[0] &&
            (batch.feedback.flags&VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT) &&
            !(batch.feedback.flags&VK_PIPELINE_CREATION_FEEDBACK_APPLICATION_PIPELINE_CACHE_HIT_BIT) &&
            batch.feedback.duration>=1000000;
        flush(true);
        while(prepareNext())if(!parallel)flush();
        flush();
    };
    struct Invocation {
        const decltype(run)* operation;
        std::optional<platform::ComputeTaskGroup>* group;
        WarmBatch* batch;
        VulkanDevice* owner;
    } call{&run,&group,&batch,this};
    // Eligibility/preparation owns no pipeline or group. Scan each recipe once;
    // a fully warmed trigger needs no native cleanup boundary or driver call.
    if(prepareNext())::nfs::platform::RunWithRuntimeCleanup([](void* context) {
        (*static_cast<Invocation*>(context)->operation)();
    },[](void* context) {
        auto& call=*static_cast<Invocation*>(context);
        // Join before destroying private handles or letting packets/modules go.
        if(*call.group) {
            (*call.group)->Cancel();
            call.group->reset();
        }
        for(auto& pipeline:call.batch->pipelines)if(pipeline) {
            call.owner->Vk().DestroyPipeline(call.owner->runtime_->device,pipeline,nullptr);
            pipeline=VK_NULL_HANDLE;
        }
    },&call);
    for(auto& dependencies:prewarmDependencies_)
        for(auto& [hash,dependency]:dependencies)dependency.current=nullptr;
    if(warmed)::nfs::LogInfo("Vulkan pipeline prewarm: created %u known variants during shader loading",warmed);
}

bool VulkanDevice::PreparePipeline(const detail::VulkanPipelineRecipe& recipe,VkShaderModule vertex,VkShaderModule fragment,PreparedPipeline& prepared) {
    const auto& state=recipe.pipeline;
    const auto& attributes=recipe.attributes;const auto& bindings=recipe.bindings;
    const auto primitive=static_cast<Primitive>(recipe.primitive);
    const auto colourFormat=static_cast<VkFormat>(recipe.colourFormat),depthFormat=static_cast<VkFormat>(recipe.depthFormat);
    const auto samples=static_cast<VkSampleCountFlagBits>(recipe.samples);
    const auto auxiliaryFormat=static_cast<VkFormat>(recipe.auxiliaryColourFormat);
    const auto& limits=runtime_->properties.limits;
    // Cached recipes are optional hints, not a way around live input validation.
    // The current vertex contract has no instance-rate streams, and the live
    // pipeline key intentionally contains only per-vertex binding strides.
    if(auxiliaryFormat!=VK_FORMAT_UNDEFINED && (limits.maxColorAttachments<2 || limits.maxFragmentOutputAttachments<2 ||
       auxiliaryFormat!=VK_FORMAT_B8G8R8A8_UNORM || colourFormat!=auxiliaryFormat ||
       depthFormat!=VK_FORMAT_UNDEFINED || samples!=VK_SAMPLE_COUNT_1_BIT || state.blend.srgbWrite))return false;
    if(attributes.size()>limits.maxVertexInputAttributes || bindings.size()>limits.maxVertexInputBindings)return false;
    for(const auto& binding:bindings)
        if(binding.binding>=16 || binding.inputRate!=VK_VERTEX_INPUT_RATE_VERTEX ||
           binding.stride>limits.maxVertexInputBindingStride)return false;
    for(const auto& attribute:attributes)
        if(attribute.location>=limits.maxVertexInputAttributes || attribute.offset>limits.maxVertexInputAttributeOffset ||
           !(runtime_->FormatProperties(attribute.format).bufferFeatures&VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT))return false;
    if((colourFormat!=VK_FORMAT_UNDEFINED && !(limits.framebufferColorSampleCounts&samples)) ||
       (depthFormat!=VK_FORMAT_UNDEFINED && !(limits.framebufferDepthSampleCounts&samples)))return false;
    if(state.raster.fill!=FillMode::Solid && !runtime_->features.fillModeNonSolid){Reject("non-solid fill unavailable",0,static_cast<unsigned>(state.raster.fill));return false;}
    if(state.raster.depthClamp && !runtime_->features.depthClamp){Reject("depth clamp unavailable",0,1);return false;}
    auto& stages=prepared.stages;
    stages={VkPipelineShaderStageCreateInfo{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,vertex,"main",nullptr},
        VkPipelineShaderStageCreateInfo{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,fragment,"main",nullptr}};
    auto& input=prepared.input;input={VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};input.vertexAttributeDescriptionCount=attributes.size();input.pVertexAttributeDescriptions=attributes.data();input.vertexBindingDescriptionCount=bindings.size();input.pVertexBindingDescriptions=bindings.data();
    auto& assembly=prepared.assembly;assembly={VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};assembly.topology=Topology(primitive);
    auto& viewport=prepared.viewport;viewport={VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};viewport.viewportCount=1;viewport.scissorCount=1;
    auto& raster=prepared.raster;raster={VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};raster.polygonMode=state.raster.fill==FillMode::Points?VK_POLYGON_MODE_POINT:state.raster.fill==FillMode::Wireframe?VK_POLYGON_MODE_LINE:VK_POLYGON_MODE_FILL;
    raster.cullMode=state.raster.cull==CullMode::None?VK_CULL_MODE_NONE:VK_CULL_MODE_BACK_BIT;
    // The negative-height viewport matches the game's upper-left convention;
    // its cull state names the winding to discard, opposite the front winding.
    raster.frontFace=state.raster.cull==CullMode::Clockwise?VK_FRONT_FACE_COUNTER_CLOCKWISE:VK_FRONT_FACE_CLOCKWISE;
    raster.lineWidth=1;
    raster.depthClampEnable=state.raster.depthClamp;
    const float slope=state.raster.slopeBias,bias=state.raster.depthBias;
    raster.depthBiasEnable=slope!=0 || bias!=0;raster.depthBiasSlopeFactor=slope;
    raster.depthBiasConstantFactor=bias*(depthFormat==VK_FORMAT_D16_UNORM?65536.f:16777216.f);
    auto& sampleMask=prepared.sampleMask;sampleMask={state.raster.sampleMask,~0u};
    auto& multisample=prepared.multisample;multisample={VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};multisample.rasterizationSamples=samples;multisample.pSampleMask=sampleMask.data();
    auto& ds=prepared.depthStencil;ds={VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=depthFormat!=VK_FORMAT_UNDEFINED && state.depth.test;ds.depthWriteEnable=depthFormat!=VK_FORMAT_UNDEFINED && state.depth.write;ds.depthCompareOp=ApiCompare(state.depth.compare);ds.stencilTestEnable=depthFormat!=VK_FORMAT_UNDEFINED && state.stencil.enabled;
    ds.front={ApiStencil(state.stencil.front.fail),ApiStencil(state.stencil.front.pass),ApiStencil(state.stencil.front.depthFail),ApiCompare(state.stencil.front.compare),state.stencil.readMask,state.stencil.writeMask,state.stencil.reference};
    ds.back=state.stencil.twoSided?VkStencilOpState{ApiStencil(state.stencil.back.fail),ApiStencil(state.stencil.back.pass),ApiStencil(state.stencil.back.depthFail),ApiCompare(state.stencil.back.compare),state.stencil.readMask,state.stencil.writeMask,state.stencil.reference}:ds.front;
    VkPipelineColorBlendAttachmentState attachment{};attachment.blendEnable=state.blend.enabled;attachment.srcColorBlendFactor=ApiBlend(state.blend.source);attachment.dstColorBlendFactor=ApiBlend(state.blend.destination);attachment.colorBlendOp=ApiBlendOperation(state.blend.operation);
    attachment.srcAlphaBlendFactor=ApiBlend(state.blend.separateAlpha?state.blend.alphaSource:state.blend.source);attachment.dstAlphaBlendFactor=ApiBlend(state.blend.separateAlpha?state.blend.alphaDestination:state.blend.destination);attachment.alphaBlendOp=ApiBlendOperation(state.blend.separateAlpha?state.blend.alphaOperation:state.blend.operation);attachment.colorWriteMask=state.blend.colourMask&15u;
    auto& attachments=prepared.attachments;attachments={attachment,attachment};
    auto& blend=prepared.blend;blend={VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount=auxiliaryFormat!=VK_FORMAT_UNDEFINED?2u:colourFormat!=VK_FORMAT_UNDEFINED?1u:0u;
    blend.pAttachments=attachments.data();
    blend.blendConstants[0]=((state.blend.constantColour>>16)&255)/255.f;blend.blendConstants[1]=((state.blend.constantColour>>8)&255)/255.f;blend.blendConstants[2]=(state.blend.constantColour&255)/255.f;blend.blendConstants[3]=((state.blend.constantColour>>24)&255)/255.f;
    auto& dynamicStates=prepared.dynamicStates;dynamicStates={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};
    auto& dynamic=prepared.dynamic;dynamic={VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dynamic.dynamicStateCount=2;dynamic.pDynamicStates=dynamicStates.data();
    auto& colourFormats=prepared.colourFormats;colourFormats={colourFormat,auxiliaryFormat};
    auto& rendering=prepared.rendering;rendering={VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rendering.colorAttachmentCount=blend.attachmentCount;rendering.pColorAttachmentFormats=colourFormats.data();
    rendering.depthAttachmentFormat=depthFormat;rendering.stencilAttachmentFormat=depthFormat==VK_FORMAT_D24_UNORM_S8_UINT?depthFormat:VK_FORMAT_UNDEFINED;
    auto& create=prepared.create;create={VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};create.pNext=&rendering;create.stageCount=2;create.pStages=stages.data();
    create.pVertexInputState=&input;create.pInputAssemblyState=&assembly;create.pViewportState=&viewport;create.pRasterizationState=&raster;create.pMultisampleState=&multisample;
    create.pDepthStencilState=&ds;create.pColorBlendState=&blend;create.pDynamicState=&dynamic;create.layout=pipelineLayout_;
    return true;
}

VkPipeline VulkanDevice::BuildPipeline(const detail::VulkanPipelineRecipe& recipe,VkShaderModule vertex,VkShaderModule fragment,std::uint64_t* creationNs) {
    PreparedPipeline prepared;
    if(!PreparePipeline(recipe,vertex,fragment,prepared))return VK_NULL_HANDLE;
    VkPipeline pipeline=VK_NULL_HANDLE;
    const auto begin=creationNs?PipelineCreationTimestamp():0;
    const auto result=Vk().CreateGraphicsPipelines(runtime_->device,runtime_->pipelineCache,1,&prepared.create,nullptr,&pipeline);
    if(creationNs) {
        const auto end=PipelineCreationTimestamp();
        *creationNs=begin && end>=begin?end-begin:0;
    }
    if(!Result(result,"graphics pipeline")) {
        if(pipeline)Vk().DestroyPipeline(runtime_->device,pipeline,nullptr);
        return VK_NULL_HANDLE;
    }
    return pipeline;
}

bool VulkanDevice::Prepare(Primitive primitive,unsigned first,unsigned count) {
    if(!Ready())return Reject("device not ready");
    if(!inFrame_ || !recording_)return Reject("frame/command inactive",0,inFrame_,recording_);
    if(invalid_)return Reject("invalid resource/state latch");
    if(sampledImageEpoch_!=runtime_->imageEpoch) {
        sampledCache_={};descriptorBindingsDirty_=true;
        sampledImageEpoch_=runtime_->imageEpoch;
    }
    if(preparedRevision_!=preparationRevision_ || preparedResourceEpoch_!=runtime_->resourceEpoch ||
       preparedPrimitive_!=primitive) {
    if(!ShaderOf(vertex_) || !ShaderOf(fragment_))return Reject("shader missing");
    if(vertex_->stage!=Stage::Vertex || fragment_->stage!=Stage::Fragment)return Reject("shader stages",0,static_cast<unsigned>(vertex_->stage),static_cast<unsigned>(fragment_->stage));
    if(!viewport_.width || !viewport_.height)return Reject("empty viewport");
    if(!pipelineValid_)return Reject("unsupported pipeline descriptor");
    if(primitive==Primitive::Points && pipeline_.raster.pointSize!=1.f)
        return Reject("point size needs shader output",0,std::bit_cast<unsigned>(pipeline_.raster.pointSize));
    if((colour_.image && !Valid(colour_)) || (depth_.image && !Valid(depth_)))return Reject("invalid attachment subresource");
    if(depth_.image && depth_.image->desc.format!=Format::Depth24Stencil8 && pipeline_.stencil.enabled)return Reject("stencil enabled without D24S8",52,pipeline_.stencil.enabled);
    if(colour_.image && colour_.image->desc.samples>1 && !pipeline_.raster.multisample)return Reject("multisample disabled on MSAA target",161,pipeline_.raster.multisample);
    for(auto pending=vertex_->sampledMask|fragment_->sampledMask;pending;pending&=pending-1) {
        const unsigned slot=std::countr_zero(pending);
        auto* image=SampledImage(slot);
        if(!image)return Reject("sampled image missing",slot,slot);
        // SampleView spans the entire image: different attachment mips/faces do
        // not make feedback safe. Include the actual fallback images as well.
        if(image==colour_.image || image==auxiliaryColour_.image ||
           ((pipeline_.depth.test || pipeline_.stencil.enabled) && image==depth_.image))return Reject("attachment feedback loop",slot,slot);
    }
    for(auto pending=vertexStreamsMask_;pending;pending&=pending-1) {
        const unsigned stream=std::countr_zero(pending);
        if(!BufferOf(streams_[stream]))return Reject("vertex buffer missing",stream,stream);
        if(!strides_[stream] || offsets_[stream]>=streams_[stream]->size)
            return Reject("vertex stream bounds (stride,offset,size)",stream,strides_[stream],offsets_[stream],streams_[stream]->size);
    }
    preparedRevision_=preparationRevision_;preparedResourceEpoch_=runtime_->resourceEpoch;
    preparedPrimitive_=primitive;
    }
    // Transfers must finish recording before dynamic rendering begins. Each
    // stream keeps its own cache slot, including shared vertex/index buffers.
    for(auto pending=vertexStreamsMask_;pending;pending&=pending-1) {
        const unsigned stream=std::countr_zero(pending);
        // All pipeline bindings use VK_VERTEX_INPUT_RATE_VERTEX. Keep original
        // first/base and binding offsets; only trim a proven native prefix.
        std::size_t prefix=0;
        const auto size=streams_[stream]->size,start=static_cast<std::size_t>(offsets_[stream]);
        const auto extent=vertexAttributeEnds_[stream];
        const std::uint64_t last=static_cast<std::uint64_t>(first)+count-1u;
        if(count && streams_[stream]->version!=streams_[stream]->completedVersion &&
           (boundedVertexStreamsMask_&(1u<<stream)) && strides_[stream] &&
           last<=static_cast<unsigned>(std::numeric_limits<int>::max()) && start<=size && extent<=size-start &&
           last<=(size-start-extent)/strides_[stream])
            prefix=start+static_cast<std::size_t>(last)*strides_[stream]+extent;
        const auto* snapshot=Snapshot(*streams_[stream],stream,prefix);if(!snapshot)return false;
        const auto buffer=snapshot->allocation->buffer;
        const VkDeviceSize offset=snapshot->offset+offsets_[stream];
        if(boundVertexBuffers_[stream]!=buffer || boundVertexOffsets_[stream]!=offset) {
            boundVertexBuffers_[stream]=buffer;boundVertexOffsets_[stream]=offset;
        }
    }
    // Read/read only accumulates stage/access bits. Once every declared slot
    // has been processed, unchanged bindings need no per-image work until a
    // write, resource change or preparation/command restart invalidates it.
    const auto vertexSampledMask=vertex_->sampledMask,fragmentSampledMask=fragment_->sampledMask;
    const auto sampledMask=vertexSampledMask|fragmentSampledMask;
    const auto readRevision=preparationRevision_,readResources=runtime_->resourceEpoch,
               readWrites=runtime_->imageWriteEpoch;
    if(sampledMask && (runtime_->failed || sampledReadRevision_!=readRevision || sampledReadResourceEpoch_!=readResources ||
       sampledReadWriteEpoch_!=readWrites || readWrites==std::numeric_limits<std::uint64_t>::max())) {
        for(auto pending=sampledMask;pending;pending&=pending-1) {
            const unsigned slot=std::countr_zero(pending),bit=1u<<slot;
            const VkPipelineStageFlags stages=(vertexSampledMask&bit?VK_PIPELINE_STAGE_VERTEX_SHADER_BIT:0)|
                                              (fragmentSampledMask&bit?VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT:0);
            if(!UseImage(*sampledCache_[slot].image,ImageAccess::Read,stages,VK_ACCESS_SHADER_READ_BIT))return false;
        }
        // Keep the input epochs: a reentrant flush or allocation that changed
        // them during preparation must force the original path next time.
        sampledReadRevision_=readRevision;sampledReadResourceEpoch_=readResources;
        sampledReadWriteEpoch_=readWrites;
    }
    const auto descriptor=Descriptors();if(!descriptor)return Reject("descriptor preparation");
    const auto pipeline=Pipeline(primitive);if(!pipeline)return Reject("pipeline preparation");
    if(!BeginRendering(0,true))return false;
    if(boundPipeline_!=pipeline) {
        boundPipeline_=pipeline;
    }
    if(boundDescriptor_!=descriptor) {
        boundDescriptor_=descriptor;
    }
    const auto size=Mip(colour_.image?colour_.image->desc:depth_.image->desc,colour_.image?colour_.level:depth_.level);
    VkRect2D scissor{{0,0},{size.width,size.height}};
#if defined(__x86_64__)
    const auto control=NativeFpMode::Capture().WithoutStatus();
    const bool exceptionsMasked=control.ExceptionsMasked();
#else
    unsigned short control;
    asm volatile("fnstcw %0" : "=m"(control));
    const bool exceptionsMasked=(control&0x3fu)==0x3fu;
#endif
    // Batches retain caller precision/rounding. Unmasked callers must still
    // execute every original FP operation, including any pending exception.
    if(!boundViewportValid_ || boundViewportControl_!=control || !exceptionsMasked) {
        VkViewport viewport{static_cast<float>(viewport_.x),static_cast<float>(viewport_.y+viewport_.height),static_cast<float>(viewport_.width),-static_cast<float>(viewport_.height),viewport_.nearDepth,viewport_.farDepth};
        const std::array<std::uint32_t,6> viewportBits{
            std::bit_cast<std::uint32_t>(viewport.x),std::bit_cast<std::uint32_t>(viewport.y),
            std::bit_cast<std::uint32_t>(viewport.width),std::bit_cast<std::uint32_t>(viewport.height),
            std::bit_cast<std::uint32_t>(viewport.minDepth),std::bit_cast<std::uint32_t>(viewport.maxDepth)};
        if(!boundViewportValid_ || boundViewportBits_!=viewportBits) {
            boundViewportBits_=viewportBits;boundViewportValid_=true;
        }
        boundViewportControl_=control;
    }
    if(!boundScissorValid_ || boundScissor_.offset.x!=scissor.offset.x || boundScissor_.offset.y!=scissor.offset.y ||
       boundScissor_.extent.width!=scissor.extent.width || boundScissor_.extent.height!=scissor.extent.height) {
        boundScissor_=scissor;boundScissorValid_=true;
    }
    return true;
}

void VulkanDevice::SetPipelineState(const PipelineState& state) {
    if(PipelineWords(pipeline_)==PipelineWords(state))return;
    if(pipeline_.blend.srgbWrite!=state.blend.srgbWrite ||
       (pipeline_.depth.test || pipeline_.stencil.enabled)!=(state.depth.test || state.stencil.enabled))StopRendering();
    if(PipelineKeyWords(pipeline_)!=PipelineKeyWords(state))pipelineDirty_=true;
    pipeline_=state;++preparationRevision_;
    pipelineValid_=ValidPipeline(state) && !state.raster.pointScale && !state.raster.scissor && !state.raster.clipPlanes;
    const auto& p=state.fragment;
    parameters_[0]={static_cast<float>(p.alphaTest),static_cast<float>(p.alphaReference&255u),static_cast<float>(p.alphaCompare),static_cast<float>(p.fogEnabled)};
    const auto c=p.fogColour;
    parameters_[1]={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,((c>>24)&255)/255.f};
    parameters_[2]={p.fogStart,p.fogEnd,p.fogDensity,static_cast<float>(p.fogMode)};
}

VulkanCapabilities QueryCapabilities() {
    Runtime ctx;
    ctx.library=OpenLoader();if(!ctx.library)return {};
    auto& vk=ctx.vk;
    vk.GetInstanceProcAddr=reinterpret_cast<PFN_vkGetInstanceProcAddr>(LoaderSymbol(ctx.library,"vkGetInstanceProcAddr"));
    if(!vk.GetInstanceProcAddr)return {};
    vk.CreateInstance=reinterpret_cast<PFN_vkCreateInstance>(vk.GetInstanceProcAddr(VK_NULL_HANDLE,"vkCreateInstance"));
    if(!vk.CreateInstance)return {};
    vk.DestroyInstance=reinterpret_cast<PFN_vkDestroyInstance>(LoaderSymbol(ctx.library,"vkDestroyInstance"));
    if(!vk.DestroyInstance)return {};
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.pApplicationName="Rockport capability query";app.apiVersion=VK_API_VERSION_1_3;
    const auto extensions=SurfaceExtensions(ctx);
    if (extensions.empty()) return {};
    VkInstanceCreateInfo create{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};create.pApplicationInfo=&app;
    create.enabledExtensionCount=extensions.size();create.ppEnabledExtensionNames=extensions.data();
    if(vk.CreateInstance(&create,nullptr,&ctx.instance)!=VK_SUCCESS)return {};
#define QUERY_INSTANCE(name) vk.name=reinterpret_cast<PFN_vk##name>(vk.GetInstanceProcAddr(ctx.instance,"vk" #name));if(!vk.name)return {}
    QUERY_INSTANCE(EnumeratePhysicalDevices);
    QUERY_INSTANCE(GetPhysicalDeviceProperties);
    QUERY_INSTANCE(GetPhysicalDeviceImageFormatProperties);
    QUERY_INSTANCE(GetPhysicalDeviceFeatures2);
    QUERY_INSTANCE(GetPhysicalDeviceQueueFamilyProperties);
#undef QUERY_INSTANCE
    #ifdef _WIN32
    const auto presentation=reinterpret_cast<PFN_vkGetPhysicalDeviceWin32PresentationSupportKHR>(
        vk.GetInstanceProcAddr(ctx.instance,"vkGetPhysicalDeviceWin32PresentationSupportKHR"));
    #else
    const auto presentation = [](VkPhysicalDevice, unsigned) { return true; };
    #endif
    const auto enumerateExtensions=reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(
        vk.GetInstanceProcAddr(ctx.instance,"vkEnumerateDeviceExtensionProperties"));
#ifdef _WIN32
    if(!presentation)return {};
#endif
    if(!enumerateExtensions)return {};
    unsigned count=0;
    if(vk.EnumeratePhysicalDevices(ctx.instance,&count,nullptr)!=VK_SUCCESS || !count)return {};
    std::vector<VkPhysicalDevice> devices(count);
    if(vk.EnumeratePhysicalDevices(ctx.instance,&count,devices.data())!=VK_SUCCESS)return {};
    devices.resize(count);
    VulkanCapabilities result{std::numeric_limits<unsigned>::max(),~0u,~0u};bool found=false;
    for(auto device:devices) {
        VkPhysicalDeviceProperties properties{};vk.GetPhysicalDeviceProperties(device,&properties);
        if(!EligibleDeviceProperties(properties))continue;
        VkPhysicalDeviceVulkan13Features version{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};features.pNext=&version;
        vk.GetPhysicalDeviceFeatures2(device,&features);if(!version.dynamicRendering)continue;
        unsigned extensionCount=0;
        if(enumerateExtensions(device,nullptr,&extensionCount,nullptr)!=VK_SUCCESS)return {};
        std::vector<VkExtensionProperties> supported(extensionCount);
        if(enumerateExtensions(device,nullptr,&extensionCount,supported.empty()?nullptr:supported.data())!=VK_SUCCESS)return {};
        supported.resize(extensionCount);
        if(std::none_of(supported.begin(),supported.end(),[](const auto& extension) {
            return std::strcmp(extension.extensionName,VK_KHR_SWAPCHAIN_EXTENSION_NAME)==0;
        }))continue;
        unsigned familyCount=0;vk.GetPhysicalDeviceQueueFamilyProperties(device,&familyCount,nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vk.GetPhysicalDeviceQueueFamilyProperties(device,&familyCount,families.empty()?nullptr:families.data());
        bool canPresent=false;
        for(unsigned family=0;family<familyCount;++family)
            if(families[family].queueCount && (families[family].queueFlags&VK_QUEUE_GRAPHICS_BIT) && presentation(device,family)) {
                canPresent=true;break;
            }
        if(!canPresent)continue;
        if (!found) { result.vendorId = properties.vendorID; result.deviceId = properties.deviceID; }
        // No surface is available yet. Include every Win32-present-capable GPU
        // so selecting a different eligible adapter cannot overstate the limit.
        unsigned limit=1;
        if(features.features.samplerAnisotropy && properties.limits.maxSamplerAnisotropy>=1.f) {
            const double maximum=properties.limits.maxSamplerAnisotropy;
            limit=maximum>=std::numeric_limits<unsigned>::max()?std::numeric_limits<unsigned>::max():static_cast<unsigned>(maximum);
        }
        const auto sampleCounts=[&](VkFormat format,VkImageUsageFlags usage,VkImageCreateFlags flags,VkSampleCountFlags limits) {
            VkImageFormatProperties image{};
            const auto status=vk.GetPhysicalDeviceImageFormatProperties(device,format,VK_IMAGE_TYPE_2D,
                VK_IMAGE_TILING_OPTIMAL,usage,flags,&image);
            if(status!=VK_SUCCESS)return 1u;
            const auto counts=static_cast<unsigned>(image.sampleCounts&limits);
            return counts?counts:1u;
        };
        constexpr VkImageUsageFlags transfer=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        const unsigned color=sampleCounts(VK_FORMAT_B8G8R8A8_UNORM,transfer|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT,properties.limits.framebufferColorSampleCounts);
        const unsigned depth=sampleCounts(VK_FORMAT_D24_UNORM_S8_UINT,transfer|VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
            0,properties.limits.framebufferDepthSampleCounts&properties.limits.framebufferStencilSampleCounts);
        result.maxAnisotropy=std::min(result.maxAnisotropy,limit);
        result.colorSampleCounts&=color;result.depthSampleCounts&=depth;found=true;
    }
    return found?result:VulkanCapabilities{};
}

}  // namespace

VulkanCapabilities QueryVulkanCapabilities() {
    static const VulkanCapabilities capabilities=[] {
        ::nfs::platform::render::detail::ScopedNativeFpEnvironment floatingPoint;
        const auto result=QueryCapabilities();
        ::nfs::LogInfo("Vulkan capability query: MaxAnisotropy=%u colorSampleCounts=0x%x depthSampleCounts=0x%x (conservative eligible-device intersection)",
            result.maxAnisotropy,result.colorSampleCounts,result.depthSampleCounts);
        return result;
    }();
    return capabilities;
}

unsigned QueryVulkanMaxAnisotropy() {
    return QueryVulkanCapabilities().maxAnisotropy;
}

void FlushVulkanPipelineCaches() {
    DrainThreadedDevices();
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment floatingPoint;
    // Normal exit runs on the rendering thread after its last pipeline creation.
    // Cache data is CPU-side; GPU commands can finish independently of this save.
    auto& runtimes=LiveVulkanRuntimes();
    std::erase_if(runtimes,[](const auto& runtime){return runtime.expired();});
    for(const auto& entry:runtimes)if(auto runtime=entry.lock()) {
        if(runtime->flushCapture)runtime->flushCapture();
        if(runtime->savePipelineRecipes)runtime->savePipelineRecipes();
        runtime->SavePipelineCache();
    }
}

#ifndef _WIN32
void FinishVulkanPresentation() {
    // FlushVulkanPipelineCaches has already drained every threaded producer;
    // terminal exit cannot enqueue any further work.
    // Resource objects may retain the device until process exit. Its native
    // surface must nevertheless leave the layer before SDL disconnects Wayland.
    auto& runtimes=LiveVulkanRuntimes();
    std::erase_if(runtimes,[](const auto& runtime){return runtime.expired();});
    for(const auto& entry:runtimes)if(auto runtime=entry.lock()) {
        if(runtime->finishPresentation)runtime->finishPresentation();
        else if(runtime->device && runtime->vk.DeviceWaitIdle)
            runtime->vk.DeviceWaitIdle(runtime->device);
        runtime->ReleaseSurface();
    }
}
#endif

std::unique_ptr<Device> CreateVulkanDevice() {
    return std::make_unique<VulkanDevice>();
}

}  // namespace nfs::platform::render::gpu
