#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/banks/stream_bank_detail.h"
#include "game/audio/legacy/audiomem.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
void NFS_THISCALL Destroy_4f5bc0(void*);
using namespace streamdetail;
namespace {
void RestoreBase(void* p) { Destroy_4f5bc0(p); }
void ReleaseMembers(void* p) { static_cast<StreamBank*>(p)->ReleaseStripes(); }

// Native holds the table before PUSH1, but reads slot zero with that word
// already present. Stable EBP addresses also anchor unwind across RET4.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DeleteStripeObject(void* object, unsigned table) {
    asm volatile(
        "mov %[object],%%ecx\n\t"
        "mov %[table],%%edx\n\t"
        "push $1\n\t"
        "call *(%%edx)"
        : : [object] "m"(object), [table] "m"(table)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

StreamBank* StreamBank::Construct() {
    auto& self = *static_cast<volatile StreamBank*>(this);
    self.nodeReading = 0;
    self.owner = nullptr;
    self.source = nullptr;
    self.unk_0c = nullptr;
    self.readings = nullptr;
    self.unk_04 = 0;
    self.armed = 0;
    Global<volatile unsigned>(NFS_AT(bss_009142D8)) = 0;
    Global<volatile unsigned>(NFS_AT(bss_009142DC)) = 0;
    self.unk_24 = 0;
    self.reverbNode = nullptr;
    self.sourceNode = nullptr;
    self.record7 = nullptr;
    At<unsigned>(this, 0x3c) = 0;
    self.wantedMode = 0;
    self.vtable = OwnTable();
    self.settings = nullptr;
    for (unsigned i = 0; i != 2; ++i) {
        auto& stripe = self.stripes[i];
        stripe.decoder = nullptr;
        stripe.stream = nullptr;
        stripe.block = nullptr;
        stripe.unk_0c = 0;
        stripe.unk_10 = 0;
        stripe.index = -1;
    }
    self.parameterSource = nullptr;
    self.unk_4c = 0;
    self.unk_50 = 0;
    self.mode = nullptr;
    return this;
}

void StreamBank::ReleaseStripes() {
    for (unsigned i = 0;; ++i) {
        const int count = At<int>(At<void*>(this, 0x18), 0xa8);
        if (!((count == 1 && i < 1) || (count == 2 && i < 2))) break;
        void* const stripe = &stripes[i];
        void* const stream = At<void*>(stripe, 4);
        if (stream != nullptr && At<unsigned>(stream, 0x24) != 0) {
            ::nfs::audio::AudioLibraryMutex::Enter();
            ::nfs::audio::StreamCallbackRegistry::Reset(At<int>(stream, 0x1c));
            ::nfs::audio::AudioLibraryMutex::Leave();
            At<unsigned>(stream, 0x24) = 0;
        }
        void* const second = At<void*>(stripe, 4);
        if (second != nullptr) DeleteStripeObject(second, Table(second));
        void* const first = At<void*>(stripe);
        At<void*>(stripe, 4) = nullptr;
        if (first != nullptr) DeleteStripeObject(first, Table(first));
        void* const block = At<void*>(stripe, 8);
        At<void*>(stripe) = nullptr;
        if (block != nullptr) AudioFree(kPool, block);
        At<void*>(stripe, 8) = nullptr;
    }
}

void StreamBank::Destroy() {
    At<unsigned>(this) = OwnTable();
    // Native credit0 / funclet86D6C0: base teardown also runs on unwind.
    platform::RunWithRuntimeCleanup(ReleaseMembers, RestoreBase, this);
    RestoreBase(this);
}

StreamBank* StreamBank::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        AudioFree(kPool, this);
    return this;
}

void StreamBank::BindRecord(void* record) {
    using Description = void* NFS_THISCALL(void*);
    void* const descriptor = reinterpret_cast<Description*>(
        At<unsigned>(reinterpret_cast<void*>(Table(record)), 4))(record);
    const unsigned kind = (At<unsigned>(descriptor) >> 4) & 0xfffu;
    switch (kind) {
    case 2: At<void*>(this, 0x48) = record; break;
    case 4: At<void*>(this, 0x38) = record; break;
    case 5: At<void*>(this, 0x40) = record; break;
    case 6: At<void*>(this, 0x44) = record; break;
    case 7: At<void*>(this, 0x34) = record; break;
    default: break;
    }
}

void StreamBank::Start() {
    void* const callback = At<void*>(this, 0x10);
    if (callback != nullptr) At<unsigned>(callback, 0x3c) = 1;
    reinterpret_cast<Plain*>(At<unsigned>(reinterpret_cast<void*>(Table(this)), 0x34))(this);
    At<unsigned char>(this, 8) = 1;
}
}
