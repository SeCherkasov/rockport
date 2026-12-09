#include "game/memory/allocation/attribute_allocator.h"
#include "game/audio/speech/speech_controller.h"
#include "game/audio/streams/stream_manager.h"
#include "game/file/async/queued_file_service.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/class_008b24f0.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
int GetSize(const char* path);
}  // namespace nfs::file
namespace nfs::stl {
void NFS_THISCALL PushBack_712430(void* self, const unsigned* value);
}  // namespace nfs::stl



// LoadSpeechTables, zSpeech.obj.

// 0x00712CD0, 592 bytes. thiscall, `ret 0x4`. Slot 19 of the table at
// 0x008B24A8; nothing calls it directly, so nothing reads eax after it and the
// answer it leaves there is the leftover of the last call it makes.
//
// Three tables are loaded, and the two string literals name two of them:
// "AUD: Game speech events" (0x008B25F4) and "AUD: Game speech CSIS data"
// (0x008B25D8). The three differ only in where the file name comes from, where
// the buffer comes from, which tag goes into the ring at +0x58, and which
// global holds the result:
//
//     +0x3C  0x004AC100 "AUD: Game speech events"       0  0x0099227C
//     +0x2C  0x00465A70 with flags 0x1040               1  0x0099226C
//     +0x0C  0x004AC100 "AUD: Game speech CSIS data"    2  0x00992274
//
// Each of the three asks 0x0065F740 for the size first, and a size that is not
// positive -- the test is `jle`, so signed -- clears the global and moves on
// without allocating. A name that is null is replaced by the empty string at
// 0x00890978, and the original tests it twice: once for the size and again for
// the read, which is why both are written out here.
//
// Ahead of all three: 0x14 bytes out of the current allocator -- reached the
// way the original reaches it, through the pointer at 0x008F7EA8 and slot 0 of
// its vtable, with the allocator itself in ecx -- and 0x006FE4B0 on the result.
// When that allocation fails the original puts a zero in its place and reads
// `[0+8]` from it regardless: the guard it has (`test eax,eax`) sits above the
// allocation, not above the read. That zero is one the compiler can prove, so
// it goes through nfs::Opaque before the read; without the barrier GCC is free
// to drop the whole path.
//
// The exception frame (`push -1; push 0x88000F; mov eax,fs:0x0`) and the state
// slot it steps from 0 to -1 are not reproduced. This module is built with
// -fno-exceptions, and the frame's only job is to release that 0x14-byte block
// again on a throw this build cannot produce.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Member(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}


// Slot 0 of the current allocator's vtable: thiscall, and the call site takes
// nothing back off the stack, so the callee cleans its two arguments.
using AllocFn = void* NFS_THISCALL(void* allocator, unsigned size,
                                   unsigned flags);

// 0x006FE4B0 -- thiscall, `ret 0x4`.
using OpenFn = void* NFS_THISCALL(void* self, void* owner);


// 0x0065F740 -- cdecl, bare `ret`, one name; the answer is signed.
using SizeFn = int(const char* name);

// 0x00465A70 -- Heap_Alloc, cdecl, bare `ret`, two arguments.
using HeapAllocFn = void*(int size, unsigned flags);

// 0x00712430 -- thiscall, `ret 0x4`, and its one argument is a pointer: the
// tail of it is `mov ecx,[esp+0x8]; mov edx,[ecx]; mov [eax],edx`.
using PushWordFn = void NFS_THISCALL(void* ring, const unsigned* value);


const char* OrEmpty(const char* name) {
    return (name != nullptr) ? name : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

}  // namespace

// These three slots observe the game-speech resources published below.
void* NFS_THISCALL GameSpeechCsisData(const SpeechController*) {
    return Global<void* const volatile>(NFS_AT(bss_00992274));
}

unsigned NFS_THISCALL GameSpeechLoadContext(const SpeechController*) {
    return Global<const volatile unsigned>(NFS_AT(bss_00992278));
}

void* NFS_THISCALL GameSpeechEventData(const SpeechController*) {
    return Global<void* const volatile>(NFS_AT(bss_0099227C));
}

void NFS_THISCALL LoadSpeechTables_712cd0(void* self, void* context) {
    auto* const object = static_cast<::nfs::audio::Class_008B24F0*>(self);
    Global<void*>(NFS_AT(bss_00992278)) = context;
    ::nfs::memory::AttributeAllocation::AdjustAccountedBytes(0x14, 1);

    void* const allocator = ::nfs::memory::CurrentAttributeAllocatorSlot();
    AllocFn* const* const slots = *reinterpret_cast<AllocFn* const* const*>(allocator);
    void* const block = slots[0](allocator, 0x14u, 0u);

    void* opened = nullptr;
    if (block != nullptr) {
        opened = ::nfs::CodeAt<OpenFn>(0x006fe4b0u)(
            block, At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x98));
    }

    At<void*>(self, 0x2c) =
        static_cast<SoundStreamManager*>(NFS_OBJ(bss_009120E4))->Channel(0);

    void* const source = ::nfs::Opaque(opened);
    void* const header = At<void*>(source, 0x8);
    At<void*>(self, 0x3c) = At<void*>(header, 0x1c);
    object->field_30 = At<void*>(header, 0x10);
    object->field_34 = At<void*>(header, 0x14);
    object->field_38 = At<void*>(header, 0x18);

    void* const names = At<void*>(source, 0x8);
    const char* const events = At<const char*>(names, 0x3c);
    const char* const csis = At<const char*>(names, 0x0c);
    const char* const speech = At<const char*>(names, 0x2c);

    const int events_size = ::nfs::Named<SizeFn>(&::nfs::file::GetSize)(OrEmpty(events));
    if (events_size > 0) {
        void* const buffer = ::nfs::audio::Alloc(
            events_size, reinterpret_cast<const char*>(NFS_AT(rdata_008B25F4)), 0);
        NFS_OBJ(bss_0099227C) = buffer;
        if (buffer != nullptr) {
            unsigned tag = 0u;
            ::nfs::Named<PushWordFn>(&::nfs::stl::PushBack_712430)(Member(self, 0x58), &tag);
            ::nfs::file::QueuedFileService::Queue(
                buffer, OrEmpty(events), 0, static_cast<unsigned>(events_size),
                CodeAddress(0x0070cdd0u), self, nullptr);
        }
    } else {
        NFS_OBJ(bss_0099227C) = nullptr;
    }

    const int speech_size = ::nfs::Named<SizeFn>(&::nfs::file::GetSize)(OrEmpty(speech));
    if (speech_size > 0) {
        void* const buffer =
            ::nfs::CodeAt<HeapAllocFn>(0x00465a70u)(speech_size, 0x1040u);
        NFS_OBJ(bss_0099226C) = buffer;
        if (buffer != nullptr) {
            unsigned tag = 1u;
            ::nfs::Named<PushWordFn>(&::nfs::stl::PushBack_712430)(Member(self, 0x58), &tag);
            ::nfs::file::QueuedFileService::Queue(
                buffer, OrEmpty(speech), 0, static_cast<unsigned>(speech_size),
                CodeAddress(0x0070cdd0u), self, nullptr);
        }
    } else {
        NFS_OBJ(bss_0099226C) = nullptr;
    }

    const int csis_size = ::nfs::Named<SizeFn>(&::nfs::file::GetSize)(OrEmpty(csis));
    if (csis_size > 0) {
        void* const buffer = ::nfs::audio::Alloc(
            csis_size, reinterpret_cast<const char*>(NFS_AT(rdata_008B25D8)), 0);
        NFS_OBJ(bss_00992274) = buffer;
        if (buffer != nullptr) {
            unsigned tag = 2u;
            ::nfs::Named<PushWordFn>(&::nfs::stl::PushBack_712430)(Member(self, 0x58), &tag);
            ::nfs::file::QueuedFileService::Queue(
                buffer, OrEmpty(csis), 0, static_cast<unsigned>(csis_size),
                CodeAddress(0x0070cdd0u), self, nullptr);
        }
    } else {
        NFS_OBJ(bss_00992274) = nullptr;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00712cd0, nfs::audio::LoadSpeechTables_712cd0);
NFS_DIAGNOSTIC_CODE(0x00712cd0, nfs::audio::LoadSpeechTables_712cd0);

NFS_BIND_CODE(0x0070f4c0, nfs::audio::GameSpeechCsisData);
NFS_DIAGNOSTIC_CODE(0x0070f4c0, nfs::audio::GameSpeechCsisData);
NFS_BIND_CODE(0x0070f4d0, nfs::audio::GameSpeechLoadContext);
NFS_DIAGNOSTIC_CODE(0x0070f4d0, nfs::audio::GameSpeechLoadContext);
NFS_BIND_CODE(0x0070f4e0, nfs::audio::GameSpeechEventData);
NFS_DIAGNOSTIC_CODE(0x0070f4e0, nfs::audio::GameSpeechEventData);
