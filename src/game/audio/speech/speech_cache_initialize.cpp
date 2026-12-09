#include "game/memory/runtime_memory.h"
#include "game/audio/speech/speech_cache_pool.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_cache_detail.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"

#include <cstddef>

namespace nfs::memory {
void* HeapAlloc(unsigned, unsigned);
int HeapFindFreePool();
unsigned HeapLargestFreeBlock(unsigned);
}
namespace nfs::attrib { void NFS_THISCALL Speech_Cache_DebugPrintAllocations(void*); }
namespace nfs::audio {
constinit volatile unsigned char SpeechCache::diagnosticsEnabled_ = 0;

void NFS_THISCALL Reserve_7029c0(void*, unsigned);
using namespace cachedetail;
namespace {
using InitPool = void(int, void*, unsigned, const char*);
using AllocateRaw = void*(unsigned);
using CreatePool = void*(int, int, const char*, int);
using CountFree = int(int);

template<class First, class Second>
struct PoolArguments {
    First* first;
    Second* second;
    unsigned pool;
    unsigned name;
};

// 70F535..566: two heap arguments remain through pool discovery, four pool
// arguments and the final allocation word. Publications occur inside packet.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AllocateCacheAndList(SpeechCache* self, unsigned bytes) {
    using Arguments = PoolArguments<InitPool, AllocateRaw>;
    const Arguments args{CodeAt<InitPool>(0x00465240), CodeAt<AllocateRaw>(0x00652ad0),
        SpeechCachePoolAddress(), NFS_AT(rdata_008B2578)};
    void* list;
    asm volatile(
      "push $0\n\tpush %%edi\n\tmov %%edi,12(%%esi)\n\t"
      "call %P[heap]\n\tmov %%eax,8(%%esi)\n\tcall %P[find]\n\t"
      "push %c[name](%[base])\n\tmov %c[pool](%[base]),%%edx\n\tmov %%eax,(%%edx)\n\t"
      "mov 8(%%esi),%%ecx\n\tpush %%edi\n\tpush %%ecx\n\tpush %%eax\n\t"
      "call *%c[initialize](%[base])\n\tpush $12\n\tcall *%c[allocate](%[base])\n\tadd $28,%%esp"
      : "=a"(list), "+S"(self), "+D"(bytes)
      : [heap] "i"(&memory::HeapAlloc), [find] "i"(&memory::HeapFindFreePool),
        [base] "b"(&args), [name] "i"(offsetof(Arguments, name)),
        [pool] "i"(offsetof(Arguments, pool)),
        [initialize] "i"(offsetof(Arguments, first)), [allocate] "i"(offsetof(Arguments, second))
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return list;
}

struct ListCredit { SpeechCache* self; void* list; volatile unsigned* incoming; volatile bool owns; };
void ConstructSpeakerList(void* payload) {
    auto& credit = *static_cast<ListCredit*>(payload);
    if (credit.list != nullptr) {
        At<void*>(credit.list, 4) = containers::NodeList::CreateSentinel(12);
        At<unsigned>(credit.list, 8) = 0;
    }
    credit.self->speakers = credit.list;
    credit.owns = false;
}
void ReleaseUnconstructedList(void* payload) {
    auto& credit = *static_cast<ListCredit*>(payload);
    if (!credit.owns) return;
    // Init's credit0 action releases the runtime allocation from its fresh
    // incoming word; the unread source-name and zero metadata are discarded.
    ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*credit.incoming));
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void InitializeSamplePool(SpeechCache* self) {
    using Arguments = PoolArguments<CreatePool, CountFree>;
    const Arguments args{CodeAt<CreatePool>(0x004662e0), CodeAt<CountFree>(0x00464050),
        SpeechCachePoolAddress(), NFS_AT(rdata_008B2558)};
    asm volatile(
      "mov %c[pool](%[base]),%%eax\n\tpush (%%eax)\n\tpush %c[name](%[base])\n\tpush $160\n\tpush $128\n\t"
      "call *%c[create](%[base])\n\tmov %%eax,20(%%esi)\n\tandl $-2,20(%%eax)\n\t"
      "mov %c[pool](%[base]),%%eax\n\tpush (%%eax)\n\tcall *%c[count](%[base])\n\tadd $20,%%esp\n\t"
      "push $100\n\tlea 28(%%esi),%%ecx\n\tmov %%eax,16(%%esi)\n\tcall %P[reserve]"
      : "+S"(self)
      : [base] "b"(&args), [pool] "i"(offsetof(Arguments, pool)),
        [name] "i"(offsetof(Arguments, name)), [create] "i"(offsetof(Arguments, first)),
        [count] "i"(offsetof(Arguments, second)), [reserve] "i"(&Reserve_7029c0)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

void SpeechCache::Initialize(volatile unsigned& bytesWord) {
    if (Global<volatile int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0 || heap != nullptr) return;
    const unsigned bytes = bytesWord;
    void* list = AllocateCacheAndList(this, bytes);
    // 70F569 overlays the physical incoming size word with the raw list.
    bytesWord = reinterpret_cast<unsigned>(list);
    ListCredit credit{this, list, &bytesWord, true};
    platform::RunWithRuntimeCleanup(ConstructSpeakerList, ReleaseUnconstructedList, &credit);
    InitializeSamplePool(this);
}

void* SpeechCache::Allocate(const volatile unsigned& bytesWord) {
    const int largest = static_cast<int>(memory::HeapLargestFreeBlock(
        Global<volatile unsigned>(SpeechCachePoolAddress())));
    const int bytes = static_cast<int>(bytesWord);
    if (bytes > largest) {
        if (DiagnosticsEnabled())
            attrib::Speech_Cache_DebugPrintAllocations(this);
        return nullptr;
    }
    return memory::HeapAlloc(static_cast<unsigned>(bytes),
        (Global<volatile unsigned>(SpeechCachePoolAddress()) & 15u) + 0x1000u);
}
}
