#include "game/audio/speech/speech_module.h"
#include "game/audio/state/audio_feature_gates.h"

#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/speech/speech_event_ring.h"
#include "game/audio/streams/stream_manager.h"
#include "game/file/async/queued_file_service.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/memory/allocation/heap.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { void* DefaultValuePtr(unsigned); }
namespace nfs::file { int GetSize(const char*); }
namespace nfs::stl { void NFS_THISCALL PushBack_712430(void*, const unsigned*); }
namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
const char* OrEmpty(unsigned name) {
    return reinterpret_cast<const char*>(name != 0 ? name : NFS_AT_INT(sharedZeroSentinel));
}
struct HandleConstruction {
    void* allocation;
    void* source;
    void* result;
    volatile unsigned* actual;
    volatile bool pending;
};
void ReleaseFailedHandle(void* payload) {
    auto& work = *static_cast<HandleConstruction*>(payload);
    if (!work.pending) return;
    work.pending = false;
    // Native 880020 reads the current original S4, including a null value.
    CodeAt<void(void*, unsigned)>(0x004abcc0u)(
        reinterpret_cast<void*>(work.actual[0]), 0x14u);
}
void ConstructHandle(void* payload) {
    auto& work = *static_cast<HandleConstruction*>(payload);
    if (work.allocation != nullptr) {
        using Bind = void* NFS_THISCALL(void*, void*, unsigned, void*);
        work.result = CodeAt<Bind>(0x004abcf0u)(
            work.allocation, work.source, 0, nullptr);
    }
    // Native changes state 0 to -1 before Channel(2), not after the loads.
    work.pending = false;
}
void Publish(unsigned module, volatile unsigned* actual, unsigned step) {
    actual[0] = step;
    stl::PushBack_712430(reinterpret_cast<void*>(module + 0x58u),
        const_cast<const unsigned*>(actual));
}
unsigned Queue(unsigned global, unsigned name, int size, SpeechModule* owner) {
    return file::QueuedFileService::QueueCompatibility(
        reinterpret_cast<void*>(Read(global)), OrEmpty(name), 0,
        __builtin_bit_cast(unsigned, size),
        reinterpret_cast<unsigned>(&SpeechEventRing::Advance), owner, nullptr);
}
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL ReadSpeechBankPublicationFlag(
    const SpeechModule*) {
    asm volatile("movb %0, %%al\n\tret"
                 :: "m"(detail::speechBankPublicationFlag)
                 : "eax");
}

// Three native table queries read the current NIS load publications.
void* NFS_THISCALL NisSpeechCsisData(const SpeechModule*) {
    return reinterpret_cast<void*>(Read(NFS_AT_INT(bss_00992288)));
}

unsigned NFS_THISCALL NisSpeechLoadToken(const SpeechModule*) {
    return Read(NFS_AT_INT(bss_0099228C));
}

void* NFS_THISCALL NisSpeechEventData(const SpeechModule*) {
    return reinterpret_cast<void*>(Read(NFS_AT_INT(bss_00992290)));
}

unsigned SpeechModule::StartNisLoad(unsigned token) {
    volatile unsigned actual = token;
    return LoadNisIncoming(this, &actual);
}

unsigned SpeechModule::LoadNisIncoming(SpeechModule* self, volatile unsigned* actual) {
    const unsigned module = Address(self);
    if (Read(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled))) == 0) return 0;
    const unsigned token = actual[0];
    // Native obtains the global owner before publishing the token.
    const unsigned instance = Read(NFS_AT_INT(bss_00911FA8));
    Write(NFS_AT_INT(bss_0099228C), token);
    const unsigned collection = Read(instance + 0x94u);
    using GetValue = void* NFS_THISCALL(void*, unsigned, unsigned);
    void* value = CodeAt<GetValue>(0x00454810u)(
        reinterpret_cast<void*>(collection), 0xe6e5c2a3u, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(0xcu);
    void* const source = static_cast<attrib::CollectionRef*>(value)->Resolve();
    memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 1u);
    void* const allocation = memory::AttributeAllocation::Allocate(0x14u, nullptr);
    actual[0] = Address(allocation);
    HandleConstruction work{allocation, source, nullptr, actual, true};
    platform::RunWithRuntimeCleanup(ConstructHandle, ReleaseFailedHandle, &work);
    const unsigned handle = Address(work.result);
    auto* manager = reinterpret_cast<SoundStreamManager*>(Read(NFS_AT_INT(bss_009120E4)));
    Write(module + 0x2cu, Address(manager->Channel(2)));

    const unsigned record = Read(handle + 8u);
    Write(module + 0x3cu, Read(record + 0x1cu));
    Write(module + 0x30u, Read(record + 0x10u));
    Write(module + 0x34u, Read(record + 0x14u));
    Write(module + 0x38u, Read(record + 0x18u));
    const unsigned names = Read(handle + 8u);
    const unsigned eventsName = Read(names + 0x3cu);
    // The third name is held in a local cell until both earlier loads finish.
    volatile unsigned csisName = Read(names + 0xcu);
    const unsigned secondName = Read(names + 0x2cu);

    const int eventsSize = file::GetSize(OrEmpty(eventsName));
    if (eventsSize <= 0) {
        Write(NFS_AT_INT(bss_00992290), 0);
    } else {
        void* const events = AudioAlloc(kPool, static_cast<unsigned>(eventsSize),
            reinterpret_cast<const char*>(NFS_AT(rdata_008B2628)), 0);
        Write(NFS_AT_INT(bss_00992290), Address(events));
        if (events != nullptr) {
            Publish(module, actual, 0);
            Queue(NFS_AT_INT(bss_00992290), eventsName, eventsSize, self);
        }
    }
    const int secondSize = file::GetSize(OrEmpty(secondName));
    if (secondSize <= 0) {
        Write(NFS_AT_INT(bss_00992280), 0);
    } else {
        void* const second = memory::HeapAlloc(static_cast<unsigned>(secondSize), 0x1040u);
        Write(NFS_AT_INT(bss_00992280), Address(second));
        if (second != nullptr) {
            Publish(module, actual, 1);
            Queue(NFS_AT_INT(bss_00992280), secondName, secondSize, self);
        }
    }
    const unsigned heldCsisName = csisName;
    const int csisSize = file::GetSize(OrEmpty(heldCsisName));
    if (csisSize <= 0) {
        Write(NFS_AT_INT(bss_00992288), 0);
        return __builtin_bit_cast(unsigned, csisSize);
    }
    void* const csis = AudioAlloc(kPool, static_cast<unsigned>(csisSize),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B260C)), 0);
    Write(NFS_AT_INT(bss_00992288), Address(csis));
    if (csis == nullptr) return 0;
    Publish(module, actual, 2);
    return Queue(NFS_AT_INT(bss_00992288), heldCsisName, csisSize, self);
}

unsigned NFS_THISCALL SpeechModule::StartNisLoadEntry(SpeechModule*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\tcall %c[body]\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&SpeechModule::LoadNisIncoming) : "memory");
}
}

NFS_BIND_CODE(0x00712f30, nfs::audio::SpeechModule::StartNisLoadEntry);
NFS_DIAGNOSTIC_CODE(0x00712f30, nfs::audio::SpeechModule::StartNisLoadEntry);

NFS_BIND_CODE(0x0070cf90, nfs::audio::NisSpeechCsisData);
NFS_DIAGNOSTIC_CODE(0x0070cf90, nfs::audio::NisSpeechCsisData);
NFS_BIND_CODE(0x0070cfa0, nfs::audio::NisSpeechLoadToken);
NFS_DIAGNOSTIC_CODE(0x0070cfa0, nfs::audio::NisSpeechLoadToken);
NFS_BIND_CODE(0x0070cfb0, nfs::audio::NisSpeechEventData);
NFS_DIAGNOSTIC_CODE(0x0070cfb0, nfs::audio::NisSpeechEventData);

NFS_BIND_CODE(0x0070cfc0, nfs::audio::ReadSpeechBankPublicationFlag);
NFS_DIAGNOSTIC_CODE(0x0070cfc0, nfs::audio::ReadSpeechBankPublicationFlag);
