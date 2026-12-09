#include "game/net/parameters/time_parameter.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/memory/allocation/network_heap.h"
#include "game/memory/allocation/heap.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::sweep49 {
void* Create_844340(int slots);
}
namespace nfs::net {
void* Alloc_851950();


struct __attribute__((packed, may_alias)) QueueCreationArguments {
    const char* volatile version;
    void* volatile first;
    void* volatile second;
};
static_assert(sizeof(QueueCreationArguments) == 12);
namespace {
constexpr unsigned kAllocationBytes = 0x20f8;
constexpr int kVersionCapacity = 0x100;
constexpr auto kKeyVersion = NFS_DATA_LOCATION(rdata_008B6DA0);
constexpr auto kKeySdkVersion = NFS_DATA_LOCATION(rdata_008C6980);
constexpr auto kKeyBuildDate = NFS_DATA_LOCATION(rdata_008C6968);
constexpr auto kVersionFormat = NFS_DATA_LOCATION(rdata_008C6988);
constexpr auto kBuildDate = NFS_DATA_LOCATION(rdata_008C6974);

// The accepted allocator has no formal arguments; preserve the original
// caller-owned capacity word without inventing a different provider signature.
__attribute__((naked, noipa)) void* AllocateEndpoint([[maybe_unused]] unsigned capacity) {
    asm volatile("jmp %P[allocate]" :: [allocate] "i" (&Alloc_851950));
}

void BuildVersionFields(SessionRequestQueue* self, const char* version,
                        char (&spelled)[0x20]) {
    char* const fields = self->versionFields;
    if (::nfs::str::bytes::Find(version, '=') != nullptr) {
        ::nfs::str::bytes::CopyTerminated(fields, kVersionCapacity, version);
    } else {
        PutEscapedParameter(fields, kVersionCapacity,
            reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kKeyVersion)), version);
    }
    ::nfs::str::format::PrintfFormatter::PrintBuffer(spelled,
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kVersionFormat)), 0x33, 0x39, 0x33, 0x30);
    PutEscapedParameter(fields, kVersionCapacity,
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kKeySdkVersion)), spelled);
    PutEscapedParameter(fields, kVersionCapacity,
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kKeyBuildDate)),
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kBuildDate)));
}

void AttachContextsAndDefaults(SessionRequestQueue* self,
                               const QueueCreationArguments* arguments) {
    void* const table = ::nfs::sweep49::Create_844340(0x80);
    // The public cells can overlap the object. Hold first before publishing
    // the table, then read second and publish it before the held first word.
    void* const first = arguments->first;
    self->table = table;
    void* const second = arguments->second;
    self->unk_1d2c = second;
    self->unk_1d28 = first;
    self->unk_002c = 0x1d4c0;
    self->unk_0030 = 0xea60;
    self->unk_0034 = 0x7530;
}

// Only this DWORD beyond the established prefix is proved by construction.
// The allocation remains 20F8 bytes; the prefix itself is still 1D38 bytes.
struct __attribute__((packed, may_alias)) CreationStamp { volatile unsigned value; };
void PublishCreationStamp(SessionRequestQueue* self, unsigned stamp) {
    auto* const cell = reinterpret_cast<CreationStamp*>(reinterpret_cast<unsigned>(self) + 0x1d3cu);
    cell->value = stamp;
}
}  // namespace

SessionRequestQueue* SessionRequestQueue::CreateBorrowed(const QueueCreationArguments* arguments) {
    char spelled[0x20];
    auto* const self = static_cast<SessionRequestQueue*>(::nfs::memory::AllocateNetworkBlock(kAllocationBytes));
    if (self == nullptr) return nullptr;

    // Capture version after allocation, before clearing the entire allocation.
    // The remaining public arguments are deliberately not captured here.
    const char* const version = arguments->version;
    ::nfs::ZeroWordsBlock(self, kAllocationBytes / 4u);
    if (version != nullptr) BuildVersionFields(self, version, spelled);

    void* const endpoint = AllocateEndpoint(0x2000);
    self->endpoint = reinterpret_cast<unsigned>(endpoint);
    if (endpoint == nullptr) {
        ::nfs::memory::HeapFree(self);
        return nullptr;
    }

    // A null table is published too: native construction has no failure gate
    // after table allocation, and no additional rollback policy is introduced.
    AttachContextsAndDefaults(self, arguments);
    for (HandlerSlot& slot : self->handlers) slot.kind = -1;
    (void)SessionChannelSlots::Allocate(self);
    (void)Reset(self, 0, 0);
    const unsigned stamp = TimeParameter::ParseEpoch(nullptr, 0);
    PublishCreationStamp(self, stamp);
    return self;
}

SessionRequestQueue* SessionRequestQueue::Create(const char*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionRequestQueue::CreateBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00841800, nfs::net::SessionRequestQueue::Create);
NFS_DIAGNOSTIC_CODE(0x00841800, nfs::net::SessionRequestQueue::Create);
