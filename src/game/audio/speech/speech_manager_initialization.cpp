#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/memory/pools/fast_memory.h"
#include "game/audio/state/audio_resource_labels.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/audio/banks/message_bank_callback_storage.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_module.h"
#include "game/audio/speech/speech_controller.h"
#include "game/memory/pools/objpool.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/audio/speech/speech_manager.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/speech/speechvectorprefix.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void FillCollectionPairTable_704130();
}  // namespace nfs::attrib
namespace nfs::stl {
void NFS_THISCALL ListClear_7053d0(void* self);
void NFS_THISCALL Reserve44_712300(void* vector, unsigned count);
}  // namespace nfs::stl



namespace nfs::audio {
namespace {

// The message bank leaves these optional requests unanswered for speech.
__attribute__((naked, noipa)) int IgnoreSpeechEntryAnswer(void*, int, int, unsigned) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) int IgnoreSpeechChannelRefill(int, int*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

struct __attribute__((may_alias)) PendingSpeechRecords {
    volatile unsigned dispatch;
    unsigned unk_04;
    unsigned char* volatile first;
    unsigned char* volatile last;
    unsigned char* volatile end;
};
static_assert(sizeof(PendingSpeechRecords) == 0x14);
static_assert(offsetof(PendingSpeechRecords, first) == 8);
static_assert(offsetof(PendingSpeechRecords, last) == 0xC);
static_assert(offsetof(PendingSpeechRecords, end) == 0x10);

SpeechEventList* GlobalSpeechEvents() {
    return OpaqueAt<SpeechEventList>(NFS_ADDR(::nfs::audio::SharedSpeechEvents()));
}

PendingSpeechRecords* GlobalPendingSpeechRecords() {
    return OpaqueAt<PendingSpeechRecords>(NFS_AT(bss_00993C44));
}

constexpr unsigned kSpeechEventNodeBytes = 0xC;
constexpr int kSpeechRecordBytes = 0x2C;

__attribute__((force_align_arg_pointer, noipa))
SpeechEventList* NFS_THISCALL ConstructSpeechEventList(SpeechEventList* list) {
    list->events.Initialize(kSpeechEventNodeBytes);
    list->dispatch = NFS_AT(rdata_008B24A8, 0x44);
    return list;
}

__attribute__((force_align_arg_pointer, noipa))
void NFS_THISCALL DestroySpeechEventList(SpeechEventList* list) {
    list->dispatch = NFS_AT(soundObjectBaseDispatch);
    list->events.DestroyDetachedStorage(kSpeechEventNodeBytes);
}

PendingSpeechRecords* NFS_THISCALL ConstructPendingSpeechRecords(PendingSpeechRecords* records) {
    records->first = nullptr;
    records->last = nullptr;
    records->end = nullptr;
    records->dispatch = NFS_AT(rdata_008B2628, 0x1C);
    return records;
}

__attribute__((force_align_arg_pointer, noipa))
void NFS_THISCALL DestroyPendingSpeechRecords(PendingSpeechRecords* records) {
    records->dispatch = NFS_AT(soundObjectBaseDispatch);
    unsigned char* const first = records->first;
    if (first != nullptr) {
        const int span = SpeechSignedByteSpan(records->end, first);
        const int bytes = (span / kSpeechRecordBytes) * kSpeechRecordBytes;
        memory::FastMem::Global().Free(first, static_cast<unsigned>(bytes), nullptr);
    }
    records->first = nullptr;
    records->last = nullptr;
    records->end = nullptr;
}

// The destructor can call into the allocator before the original caller's
// low flag byte is tested. Keep the physical flag cell and return the receiver.
template <class Owner, auto Destroy>
__attribute__((naked, noipa, no_icf))
Owner* NFS_THISCALL DeleteSpeechRegistry(Owner*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\t"
        "jz 1f\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $%c[pool],%%ecx\n\tcall %P[release]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\tret $4"
        : : [destroy] "i"(Destroy), [pool] "i"(::nfs::audio::kPool),
            [release] "i"(&AudioFree) : "memory", "cc");
}

void ReleaseGlobalSpeechEvents() { DestroySpeechEventList(GlobalSpeechEvents()); }
void ReleaseGlobalPendingSpeechRecords() {
    DestroyPendingSpeechRecords(GlobalPendingSpeechRecords());
}

int InitializeGlobalSpeechEvents() {
    ConstructSpeechEventList(GlobalSpeechEvents());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseGlobalSpeechEvents);
}

int InitializeGlobalPendingSpeechRecords() {
    ConstructPendingSpeechRecords(GlobalPendingSpeechRecords());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseGlobalPendingSpeechRecords);
}

// Native callers receive the first speech callback slot.
__attribute__((noipa, no_icf)) void* SpeechCallbackTableStorage() {
    return const_cast<MessageSpeechCallbacks::Format**>(&MessageSpeech().formatMessage);
}

// The native delivery callback always accepts the request and leaves its
// argument untouched. The runtime retains the native entry identity.
__attribute__((noipa, no_icf)) int AcceptSpeechDelivery(unsigned*) { return 1; }

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

void** VtableOf(void* object) {
    return *static_cast<void***>(object);
}

// 0x007053D0 -- the list emptying, thiscall, no stack arguments. Ours since
// stl/treeops.cpp.
using ListClearFn = void NFS_THISCALL(void* self);
// 0x005D0370 -- FastMem_Free, thiscall, three stack arguments, `ret 0xC`.
// Ours since memory/fastmem.cpp.
// 0x00712300 -- the reserve of the 0x2C-record vector, thiscall, one stack
// argument, `ret 0x4`. Ours since stl/vectorreserve44.cpp.
using ReserveFn = void NFS_THISCALL(void* vector, unsigned count);
// Slot 2 of the object at 0x00992718: gives a block back. thiscall, two
// stack arguments.
using ReleaseFn = void NFS_THISCALL(void* self, void* block, unsigned size);
// 0x004AECF0 -- EAXSound::Random, thiscall, one stack argument, `ret 0x4`.
// Ours since audio/callwithconstsecond.cpp.
using RollFn = int NFS_THISCALL(void* owner, int spread);
// Slot 1 of either module: brings it up. thiscall, one stack argument.
using ActivateFn = void NFS_THISCALL(void* self, int which);
// 0x00704130 -- fills the collection pair table, cdecl, no arguments. Ours
// since attrib/collectionpairtable.cpp.
using FillTableFn = void();

constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_0099221C);

void Release(void* block, unsigned size) {
    ::nfs::memory::FastMemFree(reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)),
                                       block, size, nullptr);
}

// Native FuncInfo 8E3E0C has three independent allocation cleanups.
// All read the same raw allocation home and pass the original debug label.
struct ModuleConstruction {
    void* allocation;
    void* module;
    void* table;
    const char* label;
    unsigned publication;
    bool nis;
    volatile bool pending;
};
void ReleaseFailedModule(void* payload) {
    auto& work = *static_cast<ModuleConstruction*>(payload);
    if (!work.pending) return;
    work.pending = false;
    // Preserve the two-word physical packet of actions 880302/880314/8802F0.
    CodeAt<void(void*, const char*)>(0x004b8760u)(work.allocation, work.label);
}
void ConstructModule(void* payload) {
    auto& work = *static_cast<ModuleConstruction*>(payload);
    void* made = work.allocation;
    if (made != nullptr) {
        made = work.nis
            ? static_cast<void*>(SpeechModule::Construct(static_cast<SpeechModule*>(made)))
            : static_cast<void*>(SpeechController::Construct(static_cast<SpeechController*>(made)));
    }
    Global<void*>(work.publication) = made;
    void* const module = Opaque(made);
    // Native keeps cleanup armed through owner publication and vtable load.
    work.table = *static_cast<void* volatile*>(module);
    work.module = module;
    work.pending = false;
}
void StartModule(bool nis) {
    const char* const label = nis ? Text(NFS_AT(rdata_008B26A0))
                                 : GameSpeechModuleLabel();
    void* const allocation = AudioAlloc(kPool, nis ? 0x98u : 0xb8u, label, 0u);
    ModuleConstruction work{allocation, nullptr, nullptr, label,
        nis ? NFS_AT_INT(bss_0099222C) : NFS_AT_INT(bss_00992230), nis, true};
    platform::RunWithRuntimeCleanup(ConstructModule, ReleaseFailedModule, &work);
    ActivateFn* const activate = *reinterpret_cast<ActivateFn* volatile*>(
        static_cast<unsigned char*>(work.table) + 4);
    activate(work.module, nis ? 2 : 0);
}

}  // namespace

void SpeechManager::Initialize(int mode) {
    volatile int actualMode = mode;
    InitializeIncoming(&actualMode);
}

void SpeechManager::InitializeEntry(int) {
    __asm__ volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[incoming]\n\t"
        "addl $4,%%esp\n\t"
        "ret"
        : : [incoming] "i"(&SpeechManager::InitializeIncoming));
}

void SpeechManager::InitializeIncoming(volatile int* actualMode) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }

    ::nfs::Named<ListClearFn>(&::nfs::stl::ListClear_7053d0)(
        &::nfs::audio::SharedSpeechEvents().events);

    for (unsigned index = 0; index < SpeechCodeGroupListCount; ++index) {
        auto* const vec = ::nfs::OpaqueAt<>(SpeechCodeGroupFirstSlot(index));
        unsigned char* const begin = reinterpret_cast<unsigned char*>(SpeechVectorAtFirst(vec).first);
        if (begin != nullptr) {
            // `sar 2` then `shl 2`: the span rounded down to whole words.
            Release(begin, SpeechWholeWordBytes(SpeechVectorAtFirst(vec).end, begin));
        }
        SpeechVectorAtFirst(vec).first = nullptr;
        SpeechVectorAtFirst(vec).last = nullptr;
        SpeechVectorAtFirst(vec).end = nullptr;
    }

    int held = Global<int>(NFS_ADDR(SharedSpeechHistory().count));
    if (held > 0) {
        // The original steps the entries down one at a time; the body it
        // wrote out is empty, so all that is left of the walk is the count.
        int left = held;
        do {
            --held;
            --left;
        } while (left != 0);
        Global<int>(NFS_ADDR(SharedSpeechHistory().count)) = held;
    }

    void* const spent = SharedSpeechHistory().entries;
    if (spent != nullptr) {
        void* const owner = &SharedSpeechHistory();
        reinterpret_cast<ReleaseFn*>(VtableOf(owner)[2])(
            owner, spent, static_cast<volatile Speech_EventHistory&>(SharedSpeechHistory()).capacity);
        SharedSpeechHistory().entries = nullptr;
        static_cast<volatile Speech_EventHistory&>(SharedSpeechHistory()).capacity = 0u;
        Global<int>(NFS_ADDR(SharedSpeechHistory().count)) = 0;
    }

    ::nfs::Named<ReserveFn>(&::nfs::stl::Reserve44_712300)(
        reinterpret_cast<void*>(NFS_AT(bss_00993C44, 0x4)), 0x14u);

    unsigned char* const records = Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_08)));
    if (records != nullptr) {
        const int span =
            SpeechSignedByteSpan(Global<unsigned char*>(NFS_AT(bss_00993C44, 0x10)), records);
        Release(records, static_cast<unsigned>(span / 0x2c * 0x2c));
    }
    const int mode = *actualMode;
    Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_08))) = nullptr;
    Global<unsigned char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_0C))) = nullptr;
    Global<unsigned char*>(NFS_AT(bss_00993C44, 0x10)) = nullptr;
    Global<unsigned>(NFS_AT_INT(bss_00992238)) = 0u;
    SpeechManagerPhase() = static_cast<unsigned>(mode);

    const int scaled = MessageBankRuntime::ScaleSetting(0x5622, 0x10, 1);

    int seed = 0;
    if (Global<int>(NFS_LOCATION_ADDRESS(kCounter)) == 0) {
        seed = ::nfs::CodeAt<RollFn>(0x004aecf0u)(
            NFS_OBJ(bss_00911FA8, .field_00), -1);
    } else {
        seed = __builtin_bit_cast(int, static_cast<unsigned>(Global<int>(NFS_LOCATION_ADDRESS(kCounter))) + 1u);
    }
    Global<int>(NFS_LOCATION_ADDRESS(kCounter)) = seed;

    MessageBankRuntime::Configure(
        CodeAddress<MessageBankRuntime::AllocateHook*>(0x006fedd0u),
        &memory::ObjPool::ReleasePublishedCallback<0x006fede0u>);

    int magnitude = Global<int>(NFS_LOCATION_ADDRESS(kCounter));
    if (magnitude < 0) {
        magnitude = __builtin_bit_cast(int, 0u - static_cast<unsigned>(magnitude));
    }
    AudioRuntimeSession::Start(
        reinterpret_cast<int>(&SpeechManager::Dispatch), magnitude, scaled);

    MessageSpeech().formatMessage = CodeAddress<MessageSpeechCallbacks::Format*>(0x006ff430u);
    MessageSpeech().clock = CodeAddress<MessageSpeechCallbacks::Clock*>(0x006ff5f0u);
    MessageBankRuntime::ConfigureDelivery(
        reinterpret_cast<void*>(&IgnoreSpeechEntryAnswer),
        CodeAddress<void*>(0x006ff470u));
    using DeliveryCallback = decltype(AcceptSpeechDelivery);
    MessageBankRuntime::SetDeliveryCallback2(reinterpret_cast<void*>(
        CodeAddress<DeliveryCallback*>(0x006ff480u)));
    MessageBankRuntime::SetDeliveryCallback3(
        reinterpret_cast<void*>(&IgnoreSpeechChannelRefill));

    const int chosen = static_cast<int>(SpeechManagerPhase());
    if (chosen == 1) {
        const int enabled = Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled));
        Global<unsigned>(NFS_AT_INT(bss_00992248)) = 0u;
        Global<unsigned>(NFS_AT_INT(bss_0099224C)) = 0u;
        if (enabled != 0) StartModule(false);
        if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) != 0) StartModule(true);
    } else if (chosen == 3) {
        const int enabled = Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled));
        Global<unsigned>(NFS_AT_INT(bss_0099224C)) = 0u;
        Global<unsigned>(NFS_AT_INT(bss_00992248)) = 0u;
        if (enabled != 0) StartModule(true);
    }

    ::nfs::Named<FillTableFn>(&::nfs::attrib::FillCollectionPairTable_704130)();
    SharedSpeechHistory().InitializeFromCollections();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00832efe, nfs::audio::SpeechCallbackTableStorage);
NFS_DIAGNOSTIC_CODE(0x00832efe, nfs::audio::SpeechCallbackTableStorage);
NFS_BIND_CODE(0x006ff480, nfs::audio::AcceptSpeechDelivery);
NFS_DIAGNOSTIC_CODE(0x006ff480, nfs::audio::AcceptSpeechDelivery);
NFS_BIND_CODE(0x0071dd20, nfs::audio::SpeechManager::InitializeEntry);
NFS_DIAGNOSTIC_CODE(0x0071dd20, nfs::audio::SpeechManager::InitializeEntry);

NFS_BIND_CODE(0x0070f160, nfs::audio::ConstructSpeechEventList);
NFS_DIAGNOSTIC_CODE(0x0070f160, nfs::audio::ConstructSpeechEventList);
NFS_BIND_CODE(0x0070f190, nfs::audio::DestroySpeechEventList);
NFS_DIAGNOSTIC_CODE(0x0070f190, nfs::audio::DestroySpeechEventList);
NFS_BIND_CODE(0x0070f1c0, nfs::audio::DeleteSpeechRegistry<nfs::audio::SpeechEventList, &nfs::audio::DestroySpeechEventList>);
NFS_DIAGNOSTIC_CODE(0x0070f1c0, nfs::audio::DeleteSpeechRegistry<nfs::audio::SpeechEventList, &nfs::audio::DestroySpeechEventList>);
NFS_BIND_CODE(0x00713ae0, nfs::audio::ConstructPendingSpeechRecords);
NFS_DIAGNOSTIC_CODE(0x00713ae0, nfs::audio::ConstructPendingSpeechRecords);
NFS_BIND_CODE(0x0070f1e0, nfs::audio::DestroyPendingSpeechRecords);
NFS_DIAGNOSTIC_CODE(0x0070f1e0, nfs::audio::DestroyPendingSpeechRecords);
NFS_BIND_CODE(0x00713b00, nfs::audio::DeleteSpeechRegistry<nfs::audio::PendingSpeechRecords, &nfs::audio::DestroyPendingSpeechRecords>);
NFS_DIAGNOSTIC_CODE(0x00713b00, nfs::audio::DeleteSpeechRegistry<nfs::audio::PendingSpeechRecords, &nfs::audio::DestroyPendingSpeechRecords>);
NFS_BIND_CODE(0x00889260, nfs::audio::InitializeGlobalSpeechEvents);
NFS_DIAGNOSTIC_CODE(0x00889260, nfs::audio::InitializeGlobalSpeechEvents);
NFS_BIND_CODE(0x008892c0, nfs::audio::InitializeGlobalPendingSpeechRecords);
NFS_DIAGNOSTIC_CODE(0x008892c0, nfs::audio::InitializeGlobalPendingSpeechRecords);
