#include "game/audio/original_data/speech_dispatch_slots.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_manager.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::attrib {
unsigned char SpeechFlag_704230(unsigned id);
}
namespace nfs::audio {
unsigned char NFS_THISCALL Bump_4b1d80(void* self);

// Only the 32-byte source prefix copied by Dispatch is described here.
struct SpeechManager::Record {
    unsigned key;
    unsigned offset;
    unsigned unk_08;
    unsigned short tag;
    unsigned short unk_0e;
    unsigned kind;
    unsigned unk_14;
    unsigned unk_18;
    unsigned unk_1c;
};

// Public sink packet: its final three bytes are not initialized by Dispatch.
struct SpeechManager::PreparedEvent {
    unsigned recordWords[8];
    void* registry;
    unsigned position;
    unsigned char sequence;
    unsigned char unk_29[3];
};

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
void* const* VtableOf(void* self) {
    return *reinterpret_cast<void* const**>(self);
}

// These boundaries retain the established packets. Their providers are not
// part of the manager's dispatch operation.
using TakeRecord = int NFS_THISCALL(void* self, void* record);
using Measure = unsigned NFS_THISCALL(void* self, unsigned key);
using Standing = unsigned char NFS_THISCALL(void* self);
using LookAhead = unsigned char NFS_THISCALL(void* self, void* record, int flag);
using Find = void* NFS_THISCALL(void* self, void* source, void* record);
using Register = void NFS_THISCALL(void* self, void* entry, int code);
using Post = void NFS_THISCALL(void* self, const void* event);

void* SampleCache() { return &::nfs::audio::SharedSpeechCache(); }
void* SpeechSink() { return reinterpret_cast<void*>(NFS_AT(bss_00993C44, 4)); }
void* CurrentSource() { return Global<void* volatile>(NFS_AT(bss_00992230)); }
void* CurrentRegistry() { return Global<void* volatile>(NFS_AT(publishedSpeechRegistry)); }
} // namespace

unsigned short SpeechManager::PrepareEventState(Record* record) {
    static_assert(sizeof(Record) == 0x20);
    static_assert(offsetof(Record, tag) == 0x0c);
    static_assert(offsetof(Record, kind) == 0x10);

    if (CodeAt<Standing>(0x00702380u)(SpeechSink()) != 0) {
        Global<volatile unsigned>(NFS_AT(bss_00992710)) =
            Global<volatile unsigned>(NFS_AT(publishedWallClockTicks));
    }

    unsigned short status;
    unsigned short heldTag;
    auto* const input = static_cast<volatile Record*>(record);
    // 713F28..3B: compare the two F32 cells before capturing the tag.
    // C0 alone gates the flag: less and unordered both skip publication.
    asm volatile(
        "flds %[current]\n\tfcomps %[threshold]\n\t"
        "movw %[tag],%w[heldTag]\n\tfnstsw %%ax"
        : "=a"(status), [heldTag] "=&r"(heldTag)
        : [current] "m"(Global<volatile float>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_18c))),
          [threshold] "m"(Global<volatile float>(NFS_AT(data_00901BC4))),
          [tag] "m"(input->tag)
        : "cc", "memory", "st");
    if ((status & 0x0100u) == 0) {
        auto* const flags = reinterpret_cast<volatile unsigned char*>(
            static_cast<unsigned char*>(CurrentRegistry()) + 0x3e);
        *flags = static_cast<unsigned char>(*flags | 1u);
    }
    return heldTag;
}

bool SpeechManager::QueueSample(Record* record, unsigned short heldTag) {
    void* sample;
    if (CodeAt<LookAhead>(0x00709e10u)(SampleCache(), record, 0) != 0) {
        sample = CodeAt<Find>(0x00709e80u)(SampleCache(), CurrentSource(), record);
        if (sample == nullptr) {
            return true;
        }
    } else {
        if (attrib::SpeechFlag_704230(heldTag) != 0) {
            return false;
        }
        sample = Fetch_70f610(SampleCache(), CurrentSource(),
                             reinterpret_cast<const unsigned*>(record));
    }
    // The creation path also registers a null result, as the original does.
    CodeAt<Register>(0x004b1d90u)(CurrentRegistry(), sample, 0xff);
    return true;
}

void SpeechManager::PublishEvent(Record* record) {
    static_assert(sizeof(PreparedEvent) == 0x2c);
    static_assert(offsetof(PreparedEvent, registry) == 0x20);
    static_assert(offsetof(PreparedEvent, position) == 0x24);
    static_assert(offsetof(PreparedEvent, sequence) == 0x28);

    PreparedEvent event;
    const unsigned key = static_cast<volatile Record*>(record)->key;
    CopyWords(&event, record, 8);

    void* const source = CurrentSource();
    const unsigned measured = reinterpret_cast<Measure*>(VtableOf(source)[7])(
        source, key);
    const unsigned position = measured + static_cast<volatile Record*>(record)->offset;
    void* const registry = CurrentRegistry();
    auto& output = static_cast<volatile PreparedEvent&>(event);
    output.position = position;
    output.registry = registry;
    output.sequence = Bump_4b1d80(registry);
    CodeAt<Post>(0x007137c0u)(SpeechSink(), &event);
}

int SpeechManager::Dispatch(void* record) {
    if (Global<volatile unsigned char>(NFS_AT(speechDispatchInhibit)) != 0) {
        return 0;
    }
    auto* const input = static_cast<Record*>(record);
    const unsigned kind = static_cast<volatile Record*>(input)->kind;
    if (kind != 0) {
        if (kind != 2) {
            return 0;
        }
        void* const module = Global<void* volatile>(NFS_AT(bss_0099222C));
        return reinterpret_cast<TakeRecord*>(VtableOf(module)[11])(module, record);
    }

    const unsigned short heldTag = PrepareEventState(input);
    if (!QueueSample(input, heldTag)) {
        PublishEvent(input);
    }
    return 0;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00713ed0, nfs::audio::SpeechManager::Dispatch);
NFS_DIAGNOSTIC_CODE(0x00713ed0, nfs::audio::SpeechManager::Dispatch);
