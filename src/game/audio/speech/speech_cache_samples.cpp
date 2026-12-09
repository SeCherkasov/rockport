#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/original_data/shared/damping_budget_scale.h"
#include "game/audio/speech/speech_cache_detail.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/audio/speech/speech_sample_load_request.h"

namespace nfs::sweep28 {
unsigned NFS_THISCALL SlotFind_705980(void*, unsigned, unsigned);
bool NFS_THISCALL SlotInsert_708b70(void*, unsigned, unsigned, void*);
}
namespace nfs::sweep29 { long long NFS_STDCALL InterleaveBits_6fff90(int, int); }
namespace nfs::audio {
void NFS_THISCALL Reserve_7029c0(void*, unsigned);
unsigned char NFS_THISCALL Insert_70b2b0(void*, unsigned, unsigned, void*);
using namespace cachedetail;
namespace {

// The held vtable is loaded before PUSH; the virtual target is read with
// that word pending. The key's second word is reloaded after the callback.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned SourceOffset(void* source, const void* key) {
    unsigned value;
    asm volatile("mov %[key],%%eax\n\tmov (%%eax),%%edx\n\t"
                 "mov %[source],%%ecx\n\tmov (%%ecx),%%eax\n\t"
                 "push %%edx\n\tcall *28(%%eax)"
      : "=a"(value)
      : [key] "m"(key), [source] "m"(source)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return value + Word(key, 4);
}

// The entry is already on the native stack while the folded key is made.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void InsertLoading(SpeechCache* self, void* entry, const void* key) {
    asm volatile("mov %[key],%%ecx\n\tmov 4(%%ecx),%%eax\n\tmov (%%ecx),%%edx\n\t"
                 "push %[entry]\n\tpush %%eax\n\tpush %%edx\n\tmov %[self],%%ecx\n\t"
                 "call %P[fold]\n\tpush %%edx\n\tpush %%eax\n\t"
                 "mov %[self],%%ecx\n\tadd $28,%%ecx\n\tcall %P[insert]"
      : : [key] "m"(key), [entry] "m"(entry), [self] "m"(self),
          [fold] "i"(&sweep29::InterleaveBits_6fff90), [insert] "i"(&Insert_70b2b0)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}


}

unsigned SpeechCache::Budget(volatile unsigned* publishHash, unsigned hash) {
    // Native MOV32 sign capture and separate FILD32 both read +20.
    const int sign = static_cast<int>(Word(this, 0x20));
    long double value;
    asm volatile("fildl %[capacity]" : "=t"(value) : [capacity] "m"(capacity) : "memory");
    if (publishHash != nullptr) *publishHash = hash;
    if (sign < 0) value += NFS_OBJ(sharedUnsigned32WrapFloat);
    return static_cast<unsigned>(math::IntegerConversion::ToInt64(
        value * NFS_OBJ(sharedAngularDampingAndSpeechBudgetScale)));
}

void* SpeechCache::MakeEntry(volatile unsigned* arguments) {
    const void* const key = reinterpret_cast<const void*>(arguments[0]);
    const unsigned hashKey = At<unsigned short>(key, 0xc);
    const unsigned hash = ::nfs::attrib::SpeechHashIDMap::Lookup(hashKey);
    unsigned pass = 0;
    void* entry = nullptr;
    auto attempt = [&](unsigned budget) {
        if (used <= budget) {
            const unsigned flag = arguments[1];
            const unsigned currentHash = arguments[0];
            entry = Speech_SpeechSampleData::Create(key, currentHash, flag);
        }
    };
    attempt(Budget(arguments, hash));
    while (entry == nullptr) {
        if (static_cast<short>(pass) < 0) break;
        switch (static_cast<short>(pass)) {
        case 0: ReleaseIdleSamples(); break;
        case 1: ReleaseUnusedSamples(); break;
        case 2: ReleaseLowUseSamples(); break;
        case 3: ReleaseCachedSamples(); break;
        default: pass = ~0u; continue;
        }
        ++pass;
        attempt(Budget());
    }
    return entry;
}

Speech_SpeechSampleData* SpeechCache::FindSample(unsigned long long folded) {
    if (folded == 0) return nullptr;
    void* const table = const_cast<unsigned char**>(&slots);
    const unsigned index = sweep28::SlotFind_705980(
        table, static_cast<unsigned>(folded), static_cast<unsigned>(folded >> 32));
    if (index >= capacity) return nullptr;
    auto* const slot = SpeechCacheSlotAt(slots, index);
    void* const entry = reinterpret_cast<void*>(Word(slot, 8));
    if (entry == slot || entry == nullptr) return nullptr;
    return static_cast<Speech_SpeechSampleData*>(entry);
}

void* SpeechCache::Fetch(const volatile unsigned* arguments) {
    const void* const key = reinterpret_cast<const void*>(arguments[1]);
    const unsigned second = Word(key, 4);
    const unsigned first = Word(key);
    const unsigned long long folded = static_cast<unsigned long long>(
        sweep29::InterleaveBits_6fff90(first, second));
    void* const table = const_cast<unsigned char**>(&slots);
    if (auto* const found = FindSample(folded)) return found;
    auto* const sample = static_cast<Speech_SpeechSampleData*>(MakeEntry_70e880(this, key, 0));
    void* source = reinterpret_cast<void*>(arguments[0]);
    asm volatile("" : "+r"(source) : : "memory");
    sample->PrepareForCache();
    At<unsigned>(sample, 0x28) = SourceOffset(source, key);
    sweep28::SlotInsert_708b70(table, static_cast<unsigned>(folded),
                               static_cast<unsigned>(folded >> 32), sample);
    if ((slotFlags & ~1u) > 200) Reserve_7029c0(table, capacity);
    return sample;
}

void* SpeechCache::Load(volatile unsigned* arguments) {
    const void* const key = reinterpret_cast<const void*>(arguments[1]);
    // FCOMP mask41 accepts less/equal/unordered and rejects ordered greater.
    if (static_cast<long double>(static_cast<int>(Word(key, 8))) > NFS_OBJ(rdata_008B2594)) return nullptr;
    void* const sample = MakeEntry_70e880(this, key, 1);
    if (sample == nullptr) return nullptr;
    InsertLoading(this, sample, key);
    void* const source = reinterpret_cast<void*>(arguments[0]);
    const unsigned offset = SourceOffset(source, key);
    SpeechSampleLoadRequest::Queue(
        static_cast<Speech_SpeechSampleData*>(sample), source, offset, arguments[1]);
    return sample;
}
}
