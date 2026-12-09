#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "game/thread/semaphore.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {
using GroupAllocator = void*(unsigned);
using RelocatedWord = unsigned __attribute__((may_alias));

void* volatile* ResidentGroups() {
    auto* groups = static_cast<void* volatile*>(ResidentBankSlots());
    __asm__("" : "+r"(groups));
    return groups;
}
volatile AudioGroup* SelectedGroup() {
    return *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress());
}
thread::Semaphore* RegistrySemaphore() {
    return *reinterpret_cast<thread::Semaphore* volatile*>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
}
bool RegistryEnabled() {
    return *reinterpret_cast<volatile unsigned char*>(::nfs::audio::kAudioGroupRegistryOpen.Address()) != 0;
}

struct AvailableGroup {
    unsigned slot = ResidentBankCount;
    unsigned sameKind = 0;
    bool incompatibleHeader = false;
};
AvailableGroup FindAvailableGroup(const volatile AudioGroupHeader* image, unsigned kind) {
    AvailableGroup result;
    for (unsigned slot = 0; slot < ResidentBankCount; ++slot) {
        const volatile AudioGroup* const resident = static_cast<AudioGroup*>(ResidentGroups()[slot]);
        if (resident == nullptr) {
            if (result.slot == ResidentBankCount) result.slot = slot;
            continue;
        }
        const volatile AudioGroupHeader* const other = resident->header;
        if (other->kind != kind) continue;
        const unsigned short wantedWord = image->compatibilityWord;
        const unsigned short loadedWord = other->compatibilityWord;
        if (wantedWord != loadedWord) {
            result.incompatibleHeader = true;
            break;
        }
        ++result.sameKind;
    }
    return result;
}

void ClearAllocatedGroup(void* block) {
    void* destination = block;
    unsigned words = 0x441;
    // Preserve the existing increasing DWORD fill of the allocated 0x1104 bytes.
    __asm__ volatile("rep stosl"
        : "+D"(destination), "+c"(words) : "a"(0u) : "memory");
}
void BindImageSections(AudioGroupHeader* image) {
    for (unsigned section = 0; section < 9; ++section) {
        volatile AudioGroup* const group = SelectedGroup();
        const volatile AudioGroupHeader* const source = group->header;
        const unsigned offset = source->sectionOffsets[section];
        const unsigned relocated = reinterpret_cast<unsigned>(image) + offset;
        // The nine consecutive relocated words begin at recordOffsets and
        // include the already typed record/name/value pointers.
        auto* const output = reinterpret_cast<volatile RelocatedWord*>(
            reinterpret_cast<unsigned>(group) + offsetof(AudioGroup, recordOffsets) + section * 4u);
        *output = relocated;
    }
}
void InitializeActiveSlots() {
    for (unsigned slot = 0; slot < 16; ++slot) {
        SelectedGroup()->activeSlots[slot] = 0;
    }
    SelectedGroup()->firstParameter = 0x32;
    SelectedGroup()->secondParameter = 0xa;
}
} // namespace

int AudioGroupRegistry::InstallBankIncoming(volatile unsigned* input) {
    if (!RegistryEnabled()) {
        AudioRuntimeSession::OpenRegistry();
        if (!RegistryEnabled()) return -18;
    }
    thread::Semaphore* const gate = RegistrySemaphore();
    volatile unsigned deadline = 0;
    if (thread::Semaphore::WaitUntil(gate, &deadline) != 0) return -18;

    // Neither the image word nor its kind is borrowed before startup/wait.
    auto* const image = reinterpret_cast<AudioGroupHeader*>(input[0]);
    const unsigned kind = image->kind;
    const AvailableGroup available = FindAvailableGroup(image, kind);
    int result = -1;
    if (!available.incompatibleHeader && available.slot < ResidentBankCount &&
        image->tag == 0x50464478u && image->format_04 == 5 && image->format_05 == 1) {
        GroupAllocator* const allocate =
            *reinterpret_cast<GroupAllocator* volatile*>(NFS_AT(bss_009C2988));
        void* const block = allocate != nullptr ? allocate(0x1104u) : nullptr;
        ResidentGroups()[available.slot] = block;
        if (block != nullptr) {
            ClearAllocatedGroup(block);
            volatile AudioGroup* const initialGroup = static_cast<AudioGroup*>(ResidentGroups()[available.slot]);
            initialGroup->header = image;
            const unsigned selector =
                (0x10000000u << (available.sameKind & 31u)) |
                (0x01000000u << (kind & 31u));
            // Refresh the published slot between each subsequent field access.
            volatile AudioGroup* group = static_cast<AudioGroup*>(ResidentGroups()[available.slot]);
            group->selector = selector;
            group = static_cast<AudioGroup*>(ResidentGroups()[available.slot]);
            const unsigned request = group->selector;
            ActivateBank(available.slot, request);
            BindImageSections(image);
            InitializeActiveSlots();
            result = static_cast<int>(kind);
        }
    }

    // The native release snapshots this gate before clearing selected state.
    thread::Semaphore* const releaseGate = RegistrySemaphore();
    *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress()) = nullptr;
    thread::Semaphore::Release(releaseGate, 1);
    return result;
}

// Keep the actual image argument cell available across startup and wait.
__attribute__((naked, noipa))
int AudioGroupRegistry::InstallBank(unsigned char*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i" (&AudioGroupRegistry::InstallBankIncoming) : "memory");
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00829d20, nfs::audio::AudioGroupRegistry::InstallBank);
NFS_DIAGNOSTIC_CODE(0x00829d20, nfs::audio::AudioGroupRegistry::InstallBank);
