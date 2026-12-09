#include "game/audio/speech/speech_module.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int FindTaggedEntry_6ff490(void* bank, const unsigned* group,
                         const unsigned* item, void* result);
int Pack_6ff560(void** out, unsigned* entries, int count, void* owner);

namespace {
// Both module slot +8 bodies use this exact borrowed base prefix. Keep the
// shared algorithm here; their published bank words and enable gates differ.
struct __attribute__((may_alias)) BankTableFields {
    unsigned char unk_00[0x10];
    unsigned* entries;
    unsigned char unk_14[0xc];
    void* packed;
    int count;
};
static_assert(offsetof(BankTableFields, entries) == 0x10);
static_assert(offsetof(BankTableFields, packed) == 0x20);
static_assert(offsetof(BankTableFields, count) == 0x24);

void* ReadBank(unsigned address) {
    return *reinterpret_cast<void* const volatile*>(address);
}
void ClearBank(unsigned address) {
    *reinterpret_cast<void* volatile*>(address) = nullptr;
}

// The existing provider remains void. Tail forwarding preserves its complete
// physical EAX, argument cell and cdecl return without inventing a C++ reply.
__attribute__((naked, noipa)) unsigned FreeBankReply(void*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&memory::HeapFree) : "memory");
}

__attribute__((noipa, force_align_arg_pointer))
unsigned LoadBankTable(void* owner, unsigned bankWord) {
    auto& fields = *static_cast<volatile BankTableFields*>(owner);
    volatile unsigned group = 1;
    const unsigned bytes = static_cast<unsigned>(fields.count) * 12u;
    fields.entries = static_cast<unsigned*>(AudioAlloc(
        kPool, bytes, reinterpret_cast<const char*>(NFS_AT(rdata_008B1D6C)), 0));

    int count = fields.count;
    unsigned ordinal = 0;
    volatile unsigned item = 0;
    while (__builtin_bit_cast(int, ordinal) < count) {
        // Table and bank are fetched again for each provider call. The same
        // two key cells survive every iteration; only item is reset from
        // the independent loop ordinal after the call.
        unsigned* const entries = fields.entries;
        const unsigned entry = reinterpret_cast<unsigned>(entries) + ordinal * 12u;
        void* const bank = ReadBank(bankWord);
        FindTaggedEntry_6ff490(bank, const_cast<const unsigned*>(&group),
                              const_cast<const unsigned*>(&item),
                              reinterpret_cast<void*>(entry));
        count = fields.count;
        ++ordinal;
        item = ordinal;
    }

    // The native loop's last count load does not supply Pack: count and table
    // are both freshly read, in that order, and owner is its fourth argument.
    const int packedCount = fields.count;
    unsigned* const packedEntries = fields.entries;
    auto** const packed = reinterpret_cast<void**>(
        reinterpret_cast<unsigned>(owner) + 0x20u);
    Pack_6ff560(packed, packedEntries, packedCount, owner);
    const unsigned reply = FreeBankReply(ReadBank(bankWord));
    ClearBank(bankWord);
    return reply;
}
}  // namespace

unsigned SpeechModule::LoadBanks() {
    if (*reinterpret_cast<const volatile unsigned*>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) == 0)
        return 0;
    return LoadBankTable(this, NFS_AT(bss_00992284));
}

unsigned SpeechController::LoadBanks() {
    return LoadBankTable(this, NFS_AT(bss_00992270));
}

// These are separate table identities; each returns a full DWORD and
// consumes its unused request word (RET4).
unsigned NFS_THISCALL SpeechController::BankTableSlot14(SpeechController*, unsigned) {
    return 1;
}
unsigned NFS_THISCALL SpeechModule::BankTableSlot14(SpeechModule*, unsigned) {
    return 1;
}

unsigned NFS_THISCALL SpeechModule::LoadBanksEntry(SpeechModule* self) {
    return self->LoadBanks();
}
unsigned NFS_THISCALL SpeechController::LoadBanksEntry(SpeechController* self) {
    return self->LoadBanks();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006ffb70, nfs::audio::SpeechModule::LoadBanksEntry);
NFS_DIAGNOSTIC_CODE(0x006ffb70, nfs::audio::SpeechModule::LoadBanksEntry);
NFS_BIND_CODE(0x006ff800, nfs::audio::SpeechController::LoadBanksEntry);
NFS_DIAGNOSTIC_CODE(0x006ff800, nfs::audio::SpeechController::LoadBanksEntry);

NFS_BIND_CODE(0x006ff8c0, nfs::audio::SpeechController::BankTableSlot14);
NFS_DIAGNOSTIC_CODE(0x006ff8c0, nfs::audio::SpeechController::BankTableSlot14);

NFS_BIND_CODE(0x006ffc40, nfs::audio::SpeechModule::BankTableSlot14);
NFS_DIAGNOSTIC_CODE(0x006ffc40, nfs::audio::SpeechModule::BankTableSlot14);
