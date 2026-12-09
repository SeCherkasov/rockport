#include "game/world/streaming/carloader.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/file/archives/stream_pack_loader_state.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
// Only the request prefix used by this operation; not an allocation-size claim.
struct CarLoadRequest {
    unsigned char unk_00[8];
    unsigned slot;
    unsigned char unk_0c[12];
    unsigned streamState;
};
static_assert(offsetof(CarLoadRequest, slot) == 8);
static_assert(offsetof(CarLoadRequest, streamState) == 0x18);

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
unsigned ReadWord(unsigned address) {
    const unsigned value = *reinterpret_cast<const volatile Word*>(address);
    asm volatile("" : : : "memory");
    return value;
}
void StoreWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
void* CurrentSink() { return reinterpret_cast<void*>(ReadWord(NFS_AT(carStreamingHeapWord))); }

int AcceptLoadProgress(CarLoader* loader) {
    using Accept = int NFS_THISCALL(CarLoader*, unsigned);
    return CodeAt<Accept>(0x00759f00u)(loader, 1u);
}
void PublishLoading(CarLoader* loader, CarLoadRequest* request) {
    StoreWord(Address(request) + offsetof(CarLoadRequest, streamState), 1u);
    StoreWord(Address(loader) + offsetof(CarLoader, pendingState), 1u);
}
}  // namespace

// Uninitialized native workspace. Open owns its initialization; neither the
// pump nor the completion stage shifts its base or adds a header.
struct CarStreamWorkspace {
    unsigned char bytes[0xc80];

    void* Open(CarLoadRequest* request) {
        using OpenStream = void* NFS_THISCALL(CarLoadRequest*, void*, unsigned);
        return CodeAt<OpenStream>(0x00752b60u)(request, bytes, 0x320u);
    }
    int Advance(void* stream) {
        using Step = int NFS_THISCALL(void*, void*, void*, void*, unsigned);
        void* const sink = CurrentSink();
        return CodeAt<Step>(0x005087a0u)(
            file::StreamPackLoaderState::Solid(), bytes, stream, sink, 1u);
    }
    void DeferCompletion(void* stream, CarLoadRequest* request) {
        using Finish = void(void*, void*, const void*, CarLoadRequest*, void*);
        // The sink is sampled after both state stores, including on an accept
        // refusal. The native callback and the held stream/request are unchanged.
        void* const sink = CurrentSink();
        CodeAt<Finish>(0x00508ae0u)(bytes, stream,
            CodeAddress<const void*>(0x0073ab20u), request, sink);
    }
};
static_assert(sizeof(CarStreamWorkspace) == 0xc80);

int CarLoader::LoadCarIncoming(CarLoader* loader, CarLoadRequest* request,
    CarStreamWorkspace* workspace, const unsigned char* requestTable) {
    const unsigned slot = ReadWord(Address(request) + offsetof(CarLoadRequest, slot));
    const unsigned state = ReadWord(Address(requestTable) + slot * 0xd0u + 0x94u);
    if (state == 2u) {
        StoreWord(Address(request) + offsetof(CarLoadRequest, streamState), 2u);
        return 0;
    }

    void* const stream = workspace->Open(request);
    // Always attempt the first step. An accept refusal stops further pumping,
    // but still publishes loading and queues completion, just like exhaustion.
    while (workspace->Advance(stream) != 0) {
        if (AcceptLoadProgress(loader) == 0) break;
    }
    PublishLoading(loader, request);
    workspace->DeferCompletion(stream, request);
    return 1;
}

// Preserve the published workspace at original ESP-0xC80, with saved EBX/ESI/
// EDI immediately below it. S4 is captured once; no outgoing call rewrites it.
// The worker realigns its own calls without moving this native storage.
__attribute__((naked, noinline)) int NFS_THISCALL CarLoader::LoadCar(CarLoader*, CarLoadRequest*) {
    asm volatile(
        "movl %c1,%%edx\n\t"
        "subl $0xc80,%%esp\n\t.cfi_adjust_cfa_offset 3200\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-3208\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-3212\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-3216\n\t"
        "movl 0xc90(%%esp),%%edi\n\tmovl %%ecx,%%ebx\n\t"
        "leal 12(%%esp),%%eax\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 16(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "addl $0xc80,%%esp\n\t.cfi_adjust_cfa_offset -3200\n\tret $4"
        : : "i"(&CarLoader::LoadCarIncoming), "i"(NFS_AT(bss_009B09D8)) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0075b460, nfs::world::CarLoader::LoadCar);
NFS_DIAGNOSTIC_CODE(0x0075b460, nfs::world::CarLoader::LoadCar);
