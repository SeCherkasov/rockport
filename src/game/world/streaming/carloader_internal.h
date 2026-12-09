#pragma once

#include "game/world/streaming/carloader.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/world/legacy/loadedrideinfo.h"
#include "game/world/legacy/loadedskin.h"
#include "game/world/legacy/wheelloadrecord.h"
#include "game/file/archives/resource_file.h"
#include "game/file/async/deferred_callback_queue.h"
#include "game/file/bfile_system.h"
#include "game/memory/pools/slotpool.h"
#include "game/string/string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstdlib>
#include <new>
#include "platform/runtime_cleanup.h"

namespace nfs::memory {
unsigned bGetMallocSize(const void*);
unsigned HeapTotalFree(unsigned);
unsigned HeapLargestFreeBlock(unsigned);
void HeapFree(void*);
void* HeapAlloc(unsigned,unsigned);
int bCountFreeSlots(const void*);
}

namespace nfs::file {
void eFixupReplacementTextureTables();
}

namespace nfs::world {
long double FrameBudget_65c770();
}

// External providers below retain their established ABI.
namespace nfs::world::carloader_detail {

template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
inline void EmptyHead(void*& next, void*& previous) {
    void* const head = &next;
    next = head;
    previous = head;
}
inline float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
inline void* Member(void* base,unsigned offset) { return static_cast<unsigned char*>(base)+offset; }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline unsigned PoolWord() { return *reinterpret_cast<const unsigned*>(NFS_AT(carStreamingHeapWord)); }
inline int TotalFree() { return memory::HeapTotalFree(PoolWord()); }
inline int LargestFree() { return memory::HeapLargestFreeBlock((PoolWord() & 0xfu)|0x2000u); }
inline void MarkIfOne(void* node) {
    auto* const slot = static_cast<WheelSlotRuntimePrefix*>(node);
    if (slot != nullptr && slot->field_0e == 1) slot->field_0e = 2;
}
struct Link { Link* next; Link* prev; };
constexpr int kScratchSlots=0x57;
constexpr unsigned kTexturesPath=::nfs::copy::at::rdata_008B5208;
constexpr unsigned kPrevinylPath=::nfs::copy::at::rdata_008B51F0;
constexpr unsigned kVinylsPath=::nfs::copy::at::rdata_008B51DC;
constexpr unsigned kInfoSize=0x380,kFirstArray=0,kFirstCount=0x2b8,kSecondArray=0x15c,kSecondCount=0x2bc;
using CollectAllocations = int(unsigned source, void** table, int bytes);
using GatherAllocations = int NFS_THISCALL(void* self, int id, void** table, int from);
using AllocationPool = unsigned(unsigned block);
using DescribeCar = void* NFS_THISCALL(void* record, void* buffer, int room);
using ReportCar = void(void* first, void* second);
using TryQueueResourceBatch = int NFS_THISCALL(void* self, void** items, int count,
                                    void* heap, int flag);
using QueueResourceBatch = void(void** items, int count, void* callback, void* context,
                     void* heap);
using HeapFreeSpace = int(void* heap);
using AllocatePoolMemory = void*(int size, int kind);
using DestroyHeap = void(void* heap);
using ChooseHeap = void*();
using ConstructHeap = void(void* heap, void* base, int size, const char* name);
using SelectHeap = void(void* heap, int flag);
using NotifyTracker = void NFS_THISCALL(void* self, int size, int flag);
using ReportWheel = void(void* subject, int what);
using NotifySkin = void(void* what);
using LoadCompletion = void(unsigned word);
}
