#include "game/audio/banks/aems_callback_tables.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/audio_rate_listener.h"
#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/events/compiled_event_record.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/banks/audio_module_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "platform/threads.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int UnloadSlot_81f86b(int);
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Byte = unsigned char;
volatile Word& W(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Half& H(unsigned address) { return *reinterpret_cast<volatile Half*>(address); }
volatile Byte& B(unsigned address) { return *reinterpret_cast<volatile Byte*>(address); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned FirstSection(unsigned image) { return image + W(image + offsetof(AudioModuleImage, sectionsOffset)); }
unsigned NextSection(unsigned section) {
    const unsigned extra = B(section + offsetof(AudioModuleSection, extraCount));
    const unsigned named = B(section + offsetof(AudioModuleSection, namedCount));
    return section + (extra + named) * 4u + 0x3cu;
}
void DestroyInstances(unsigned section) {
    unsigned node = W(section + offsetof(AudioModuleSection, instances));
    while (node != 0) {
        const unsigned offset = W(section + offsetof(AudioModuleSection, instanceOffset));
        const unsigned next = W(node);
        const unsigned instance = offset + node;
        W(instance + 0x0c) = 1;
        CompiledEventRecord::Destroy(Pointer(instance));
        node = next;
    }
}
void RelocateCalls(unsigned image, unsigned table) {
    unsigned index = 0;
    unsigned cursor = table + 4;
    while (Signed(index) < Signed(W(table))) {
        const unsigned slot = W(cursor) + image;
        const unsigned ordinal = W(slot);
        const unsigned target = W(reinterpret_cast<unsigned>(AemsCallbacks().moduleRelocation) + ordinal * 4u);
        ++index;
        W(slot) = target - slot - 4u;
        cursor += 4;
    }
}
struct SearchKey { void* payload; unsigned short first; unsigned short second; };
static_assert(sizeof(SearchKey) == 8);

void RegisterRecords(unsigned image, volatile unsigned* input) {
    const unsigned offset = W(image + offsetof(AudioModuleImage, registrationsOffset));
    const unsigned table = offset + input[1];
    input[0] = 0;
    unsigned entry = table + 4;
    if (Signed(W(table)) <= 0) { return; }
    for (;;) {
        const unsigned keyOffset = W(entry + 4);
        const unsigned keyData = keyOffset + input[1];
        SearchKey key;
        key.first = H(keyData);
        key.second = H(keyData + 2);
        const unsigned list = W(entry);
        key.payload = Pointer(keyData + 4);
        const unsigned kind = B(entry + 8);
        if (kind == 0) {
            MessageBankDirectoryLookup::FindExtendedRecord(Pointer(list + image), &key);
        } else if (kind == 1) {
            MessageBankDirectoryLookup::FindRecord(Pointer(list + image), &key);
        } else {
            MessageBankDirectoryLookup::FindFunction(Pointer(list + image), &key);
        }
        input[0] = input[0] + 1u;
        const unsigned index = input[0];
        entry += 12;
        if (Signed(index) >= Signed(W(table))) {
            break;
        }
    }
}
void PrepareSections(unsigned image, volatile unsigned* input) {
    unsigned section = FirstSection(image);
    const unsigned initialCount = H(image + offsetof(AudioModuleImage, sectionCount));
    input[0] = 0;
    if (initialCount == 0) { return; }
    for (;;) {
        W(section + offsetof(AudioModuleSection, first)) = W(section + offsetof(AudioModuleSection, first)) + image;
        const unsigned first = W(section + offsetof(AudioModuleSection, first));
        W(section + offsetof(AudioModuleSection, last)) = W(section + offsetof(AudioModuleSection, last)) + image;
        const unsigned last = W(section + offsetof(AudioModuleSection, last));
        // VirtualProtect writes the original second formal, previously base.
        platform::ProtectMemory(Pointer(first), last - first, 0x40,
            const_cast<unsigned*>(&input[1]));
        W(section + offsetof(AudioModuleSection, callback)) = CodeAddress(0x0081a86bu);
        W(section + offsetof(AudioModuleSection, context)) = section;
        MessageBankNodeLists::PushSecondaryHandle(
            reinterpret_cast<void**>(section + 4), Pointer(section + 0x0c));
        unsigned index = 0;
        if (B(section + offsetof(AudioModuleSection, namedCount)) != 0) {
            for (;;) {
                const unsigned slot = W(section + 0x3c + index * 4u);
                const unsigned end = W(section + offsetof(AudioModuleSection, last));
                W(slot + end) = image;
                const unsigned count = B(section + offsetof(AudioModuleSection, namedCount));
                ++index;
                if (Signed(index) >= Signed(count)) { break; }
            }
        }
        const unsigned extra = B(section + offsetof(AudioModuleSection, extraCount));
        const unsigned named = B(section + offsetof(AudioModuleSection, namedCount));
        input[0] = input[0] + 1u;
        section += (extra + named) * 4u + 0x3c;
        const unsigned count = H(image + offsetof(AudioModuleImage, sectionCount));
        if (Signed(input[0]) >= Signed(count)) { break; }
    }
}
void CopyName(unsigned image, volatile unsigned* input) {
    const unsigned name = input[2];
    if (name == 0 || B(name) == 0) {
        W(image + offsetof(AudioModuleImage, name)) = 0;
        return;
    }
    unsigned end = name;
    while (B(end++) != 0) {}
    unsigned output = reinterpret_cast<unsigned>(AudioRecordArena::Allocate(end - name));
    W(image + offsetof(AudioModuleImage, name)) = output;
    unsigned source = name;
    for (;;) {
        const unsigned char one = B(source++);
        B(output++) = one;
        if (one == 0) { break; }
    }
    const unsigned tag = input[3];
    W(image + offsetof(AudioModuleImage, tag)) = tag;
}
constinit AudioRateListenerNode moduleRateListener{};

volatile AudioRateListenerNode& ModuleRateListener() {
    return moduleRateListener;
}

void InstallListener() {
    const unsigned head = W(NFS_AT(bss_009C1B5C));
    auto& listener = ModuleRateListener();
    listener.callback = CodeAddress<AudioRateListenerCallback*>(0x0081f98au);
    listener.next = reinterpret_cast<AudioRateListenerNode*>(head);
    listener.previous = nullptr;
    if (head != 0) {
        W(head + offsetof(AudioRateListenerNode, previous)) = NFS_ADDR(listener);
    }
    W(NFS_AT(bss_009C1B5C)) = NFS_ADDR(listener);
}
}  // namespace

__attribute__((noipa)) void AudioModuleRegistry::BindIncoming(volatile unsigned* input) {
    W(NFS_AT(bss_009C21D4)) = reinterpret_cast<unsigned>(&ReleaseAll);
    W(NFS_AT(bss_009C21D8)) = reinterpret_cast<unsigned>(&DestroyPending);
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned image = input[0];
    const bool wasEmpty = W(NFS_AT(bss_009C1BEC)) == 0;
    ::nfs::audio::AudioNodeList::PushFront(Pointer(NFS_AT(bss_009C1BEC)), Pointer(image + offsetof(AudioModuleImage, next)));
    const unsigned calls = input[1];
    RelocateCalls(image, calls);
    const unsigned base = calls - W(image + offsetof(AudioModuleImage, callFixupsOffset));
    const unsigned pointers = W(image + offsetof(AudioModuleImage, pointerFixupsOffset)) + base;
    const unsigned initialCount = W(pointers);
    input[1] = base;
    // The initial table count is captured before the formal publication.
    if (Signed(initialCount) > 0) {
        unsigned cursor = pointers + 4;
        unsigned index = 0;
        for (;;) {
            const unsigned slot = W(cursor) + image;
            W(slot) = W(slot) + image;
            ++index;
            cursor += 4;
            if (Signed(index) >= Signed(W(pointers))) { break; }
        }
    }
    RegisterRecords(image, input);
    PrepareSections(image, input);
    CopyName(image, input);
    if (wasEmpty) { InstallListener(); }
    ::nfs::audio::AudioLibraryMutex::Leave();
}

__attribute__((noipa)) int AudioModuleRegistry::ReleaseIncoming(volatile unsigned* input) {
    if (B(NFS_ADDR(AudioCallbackState().library.ready)) == 0) { return -10; }
    using Hook = void();
    auto* const hook = reinterpret_cast<Hook*>(W(NFS_AT(bss_009C1C14)));
    if (hook != nullptr) { hook(); }
    ::nfs::audio::AudioLibraryMutex::Enter();
    unsigned image = W(NFS_AT(bss_009C1BEC)) - 0x50u;
    while (image != 0) {
        const unsigned handle = input[0];
        if (handle == W(image + offsetof(AudioModuleImage, handle))) { break; }
        image = W(image + offsetof(AudioModuleImage, next)) - 0x50u;
    }
    if (image == 0) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return -8;
    }
    unsigned section = FirstSection(image);
    unsigned index = 0;
    if (H(image + offsetof(AudioModuleImage, sectionCount)) != 0) {
        for (;;) {
            MessageBankNodeLists::RemoveAlternateHandle(Pointer(section + 4), Pointer(section + 0x0c));
            DestroyInstances(section);
            const unsigned extra = B(section + offsetof(AudioModuleSection, extraCount));
            const unsigned named = B(section + offsetof(AudioModuleSection, namedCount));
            ++index;
            section += (extra + named) * 4u + 0x3c;
            const unsigned count = H(image + offsetof(AudioModuleImage, sectionCount));
            if (Signed(index) >= Signed(count)) { break; }
        }
    }
    const unsigned name = W(image + offsetof(AudioModuleImage, name));
    if (name != 0) { AudioRecordArena::Release(name); }
    const int first = Signed(W(image + offsetof(AudioModuleImage, firstSlot)));
    if (first >= 0) { UnloadSlot_81f86b(first); }
    const int second = Signed(W(image + offsetof(AudioModuleImage, secondSlot)));
    if (second >= 0) { UnloadSlot_81f86b(second); }
    ::nfs::audio::AudioNodeList::Unlink(Pointer(NFS_AT(bss_009C1BEC)), Pointer(image + offsetof(AudioModuleImage, next)));
    if (W(NFS_AT(bss_009C1BEC)) == 0) {
        ::nfs::audio::AudioNodeList::Unlink(Pointer(NFS_AT(bss_009C1B5C)), Pointer(NFS_ADDR(ModuleRateListener())));
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    return 0;
}
int AudioModuleRegistry::DestroyPending() {
    if (B(NFS_ADDR(AudioCallbackState().library.ready)) == 0) { return -10; }
    ::nfs::audio::AudioLibraryMutex::Enter();
    unsigned link = W(NFS_AT(bss_009C1BEC));
    while (link != 0) {
        const unsigned image = link - 0x50u;
        unsigned section = FirstSection(image);
        unsigned index = 0;
        if (H(image + offsetof(AudioModuleImage, sectionCount)) != 0) {
            for (;;) {
                DestroyInstances(section);
                section = NextSection(section);
                const unsigned count = H(image + offsetof(AudioModuleImage, sectionCount));
                ++index;
                if (Signed(index) >= Signed(count)) { break; }
            }
        }
        link = W(image + offsetof(AudioModuleImage, next));
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    return 0;
}
int AudioModuleRegistry::ReleaseAll() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    for (;;) {
        const unsigned link = W(NFS_AT(bss_009C1BEC));
        if (link == 0) { break; }
        Release(W(link - 0x14u));
    }
    return ::nfs::audio::AudioLibraryMutex::Leave();
}
}  // namespace nfs::audio
