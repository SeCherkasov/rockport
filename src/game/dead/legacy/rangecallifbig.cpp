#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/original_data/location.h"
#include "game/car/original_data/objects.h"
#include "game/input/original_data/objects.h"
#include "game/containers/record_range32.h"
#include "game/containers/key_heap_ordering.h"
#include "game/containers/ordered_tree_copy.h"
#include "core/hook.h"
#include "game/sim/effect.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/camera/original_data/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::shape3 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The sub-object at +0x5c carries its own vtable; slot four is called with one
// value fetched through the global and four constants around it.
template <unsigned Field, unsigned Second, unsigned Fourth, unsigned Fifth>
void NFS_THISCALL PlayWithGlobalCue(void* self) {
    unsigned cue = At<unsigned>(
        At<void*>(*reinterpret_cast<void**>(NFS_AT_INT(bss_0091CF90)), 0x10), Field);
    void* sub = static_cast<unsigned char*>(self) + 0x5c;
    void** vtable = *reinterpret_cast<void***>(sub);
    using Fn = void (NFS_THISCALL *)(void*, unsigned, unsigned, unsigned,
                                     unsigned, unsigned);
    reinterpret_cast<Fn>(vtable[4])(sub, Fifth, Fourth, Second, cue,
                                    0x43200000u);
}

// A name and a text are registered, with an uninitialised byte for the answer.
// The original leaves that byte alone too: `push ecx` only makes room for it.
template <unsigned Target, auto Name, auto Text, unsigned Kind,
          unsigned Extra>
unsigned RegisterFlag() {
    unsigned char slot;
    if constexpr (Target == 0x00713b20u) {
        return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        Kind, reinterpret_cast<const void*>(&slot),
        static_cast<unsigned>(Text.Address()), static_cast<unsigned>(Name.Address()), reinterpret_cast<void*>(Extra)));
    } else {
        return CodeAt<unsigned(unsigned, void*, unsigned, unsigned,
                               unsigned)>(Target)(Kind, &slot, Text.Address(), Name.Address(),
                                                  Extra);
    }
}


// The head of a singly linked list is walked until the key matches, and the
// handler stored beside it is called with the second argument.
template <auto Head>
unsigned FindAndCall(void* key, void* arg) {
    void* node = *reinterpret_cast<void**>(Head.Address());
    while (node != nullptr) {
        if (At<void*>(node, 0) == key) {
            return reinterpret_cast<unsigned (*)(void*)>(At<void*>(node, 4))(
                arg);
        }
        node = At<void*>(node, 8);
    }
    return 0u;
}

// count * 3 << Shift bytes out of the small-block pool, and nothing at all for
// a count of zero. The tail jump of the original returns the pool's answer.
template <unsigned Shift>
void* NFS_STDCALL AllocTriple(unsigned count, unsigned) {
    if (count == 0) {
        return nullptr;
    }
    return nfs::memory::PoolAlloc((count * 3u) << Shift, nullptr);
}

// Two of the three arguments go into the base call and the third is kept in a
// field. Which is which differs between copies, so the three positions are
// parameters: the original reads them off three different stack offsets.
template <unsigned Target, auto Vtable, unsigned Field, unsigned Left,
          unsigned Right, unsigned Kept>
void* NFS_THISCALL ConstructThenKeep(void* self, void* a, void* b, void* c) {
    void* in[3] = {a, b, c};
    if constexpr (Target == 0x006eea40u) {
        ::nfs::sim::SimEffect::Initialize(self, in[Left],
                                       reinterpret_cast<unsigned>(in[Right]));
    } else {
        CodeAt<void NFS_THISCALL(void*, void*, void*)>(Target)(
            self, in[Left], in[Right]);
    }
    At<unsigned>(self, 0) = Vtable.Address();
    At<void*>(self, Field) = in[Kept];
    return self;
}

// count * 3 << Shift bytes out of the pool, under a name the pool never reads
template <unsigned Shift, auto Tag>
void* NFS_STDCALL AllocTripleTagged(unsigned count) {
    return nfs::memory::PoolAlloc((count * 3u) << Shift,
                                  reinterpret_cast<const char*>(Tag.Address()));
}

// a1..a3 forwarded on, one constant appended
template <unsigned Target, unsigned Fourth>
unsigned ForwardFour(void* a, void* b, void* c) {
    return CodeAt<unsigned(void*, void*, void*, unsigned)>(Target)(
        a, b, c, Fourth);
}

// count * Size bytes back to the pool
template <unsigned Size>
void NFS_STDCALL FreeCount(void* block, unsigned count) {
    if (block == nullptr) {
        return;
    }
    nfs::memory::PoolFree(block, count * Size, nullptr);
}

}  // namespace nfs::shape3

namespace {

NFS_BIND_CODE(0x0040c220, nfs::shape3::FreeCount<0x44u>);
NFS_DIAGNOSTIC_CODE(0x0040c220, nfs::shape3::FreeCount<0x44u>);
NFS_BIND_CODE(0x0040c2b0, nfs::shape3::FreeCount<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x0040c2b0, nfs::shape3::FreeCount<0x1cu>);
NFS_BIND_CODE(0x0040cfe0, nfs::shape3::AllocTriple<0x2u>);
NFS_DIAGNOSTIC_CODE(0x0040cfe0, nfs::shape3::AllocTriple<0x2u>);
NFS_BIND_CODE(0x00452ff0, nfs::shape3::AllocTripleTagged<0x2u, NFS_COPY_LOCATION(stlPoolTag)>);
NFS_DIAGNOSTIC_CODE(0x00452ff0, nfs::shape3::AllocTripleTagged<0x2u, NFS_COPY_LOCATION(stlPoolTag)>);
NFS_BIND_CODE(0x004b6fe0, nfs::shape3::FreeCount<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x004b6fe0, nfs::shape3::FreeCount<0x2cu>);
NFS_BIND_CODE(0x0050f7e0, nfs::shape3::PlayWithGlobalCue<0x2cu, 0x3f800000u, 0x41700000u, 0xc1700000u>);
NFS_DIAGNOSTIC_CODE(0x0050f7e0, nfs::shape3::PlayWithGlobalCue<0x2cu, 0x3f800000u, 0x41700000u, 0xc1700000u>);
NFS_BIND_CODE(0x0050f850, nfs::shape3::PlayWithGlobalCue<0x30u, 0x3f800000u, 0x41700000u, 0xc1700000u>);
NFS_DIAGNOSTIC_CODE(0x0050f850, nfs::shape3::PlayWithGlobalCue<0x30u, 0x3f800000u, 0x41700000u, 0xc1700000u>);
NFS_BIND_CODE(0x0050f8c0, nfs::shape3::PlayWithGlobalCue<0x28u, 0x3c4ccccdu, 0x3f900000u, 0x3f800000u>);
NFS_DIAGNOSTIC_CODE(0x0050f8c0, nfs::shape3::PlayWithGlobalCue<0x28u, 0x3c4ccccdu, 0x3f900000u, 0x3f800000u>);
NFS_BIND_CODE(0x00609100, nfs::shape3::FreeCount<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00609100, nfs::shape3::FreeCount<0x1cu>);
NFS_BIND_CODE(0x00629260, nfs::shape3::FreeCount<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00629260, nfs::shape3::FreeCount<0x1cu>);

}  // namespace
