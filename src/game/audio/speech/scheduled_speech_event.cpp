#include "game/time/published_clock_ticks.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/state/audio_feature_gates.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashStringLower(const char*);
}
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle*);
void* DefaultValuePtr(unsigned);
}
namespace nfs::audio {
unsigned NFS_THISCALL ValueOfKey(void*, unsigned);
bool Gate_704490(void*);
}
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message {
unsigned* MNotifyCellCallStarted__GetKind(unsigned*);
unsigned* MNotifyCellCallComplete__GetKind(unsigned*);
}

namespace nfs::audio {
struct __attribute__((may_alias)) ScheduledSpeechEvent::Arguments {
    unsigned bytes;
    const void* payload;
    unsigned descriptor;
    unsigned tag;
    void* owner;
};

namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& Cell(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using Attribute = void* NFS_THISCALL(attrib::CollectionHandle*, unsigned, unsigned);
using Count = unsigned NFS_THISCALL(attrib::CollectionHandle*);

bool OrderedWorldZero(void* member) {
    unsigned short status;
    const auto& zero = Global<float>(NFS_AT(sharedFloatZero));
    const auto& activity = Cell<float>(member, 4);
    asm volatile("flds %[zero]\n\tflds %[activity]\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : [zero] "m"(zero), [activity] "m"(activity)
        : "st", "st(1)", "memory");
    return __builtin_parity((status >> 8) & 0x44u) != 0;
}

bool PositiveThreshold(const void* pointer) {
    unsigned short status;
    const auto& threshold = *static_cast<const volatile float*>(pointer);
    const auto& zero = Global<float>(NFS_AT(sharedFloatZero));
    asm volatile("flds %[threshold]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status) : [threshold] "m"(threshold), [zero] "m"(zero)
        : "st", "memory");
    return (status & 0x4100u) == 0;
}

// Only the actual five incoming homes belong to scheduling. State2 cleanup
// also observes the actual first word, as the native allocation action does.
struct SchedulingOperation {
    volatile void* arguments;
    attrib::CollectionHandle collection;
    attrib::CollectionHandle nested;
    ScheduledSpeechEvent* volatile pending;
    ScheduledSpeechEvent* reply = nullptr;
    volatile int state = -1;
};

void UnwindScheduling(void* payload);

__attribute__((noipa, force_align_arg_pointer))
void ReleaseNextScheduling(void* payload) {
    auto& work = *static_cast<SchedulingOperation*>(payload);
    const int active = work.state;
    work.state = active == 0 ? -1 : 0;
    if (active == 0) {
        attrib::HandleRelease(&work.collection);
    } else if (active == 1) {
        attrib::HandleRelease(&work.nested);
    } else if (active == 2) {
        // Native880070: late S1 first, then failed block; 4B1D00 ignores
        // its extra size word, but the caller's read/order is preserved.
        const unsigned bytes = Cell<Word>(const_cast<void*>(work.arguments));
        ScheduledSpeechEvent* const block = work.pending;
        using FailedBlock = void(void*, unsigned);
        CodeAt<FailedBlock>(0x004b1d00u)(block, bytes);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void UnwindScheduling(void* payload) {
    auto& work = *static_cast<SchedulingOperation*>(payload);
    while (work.state >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseNextScheduling, UnwindScheduling, payload);
    }
}

unsigned DescriptorKey(unsigned descriptor) {
    const char* const name = Cell<const char*>(reinterpret_cast<void*>(descriptor));
    return HashStringLower(name);
}

void NotifyCellCall() {
    unsigned kind;
    unsigned notification[4];
    message::MNotifyCellCallStarted__GetKind(&kind);
    Cell<Word>(notification, 0) = kind;
    Cell<Word>(notification, 8) = 0x10;
    Cell<Word>(notification, 12) = 0;
    Cell<Word>(notification, 4) = 0x20d60dbf;
    frontend::Hermes_Message_Deliver(notification);
    message::MNotifyCellCallComplete__GetKind(&kind);
    Cell<Word>(notification, 0) = kind;
    Cell<Word>(notification, 8) = 0x10;
    Cell<Word>(notification, 12) = 0;
    Cell<Word>(notification, 4) = 0x20d60dbf;
    frontend::Hermes_Message_Deliver(notification);
}

// CopyBlock retains native forward DWORD copy followed by the byte tail.
void CopyPayload(ScheduledSpeechEvent* event, const void* payload, unsigned bytes) {
    using Describe = void* NFS_THISCALL(void*, unsigned*);
    void* const destination = CodeAt<Describe>(0x004b1d60u)(event, nullptr);
    CopyBlock(destination, payload, bytes);
}
}  // namespace

void ScheduledSpeechEvent::ScheduleProtected(void* payload) {
    auto& work = *static_cast<SchedulingOperation*>(payload);
    auto& arguments = *static_cast<volatile Arguments*>(const_cast<void*>(work.arguments));
    bool enabled = Global<Word>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) != 0;
    if (enabled) enabled = static_cast<int>(::nfs::audio::SpeechManagerPhase()) != 3;
    if (enabled) {
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        if (world == nullptr) enabled = false;
        else {
            void* const member = Cell<void*>(world, 0x24);
            enabled = member != nullptr && !OrderedWorldZero(member);
        }
    }
    if (!enabled) {
        const unsigned key = DescriptorKey(arguments.descriptor);
        if (ValueOfKey(&SharedSpeechHashes(), key) == 0xcc)
            NotifyCellCall();
        return;
    }
    void* const queue = Global<void*>(NFS_ADDR(::nfs::audio::SharedSpeechCache().samplePool));
    const unsigned firstMark = Cell<Word>(queue, 0x18);
    if (firstMark == Cell<Word>(queue, 0x2c)) return;
    const unsigned key = DescriptorKey(arguments.descriptor);
    const unsigned id = ValueOfKey(&SharedSpeechHashes(), key);
    attrib::CollectionHandle::BindSpeech(&work.collection, key);
    work.state = 0;

    for (unsigned index = 0; index < SpeechCodeGroupListCount; ++index) {
        const Address first = SpeechCodeGroupFirstSlot(index);
        void* const volatile* current = Global<void**>(first);
        void* const volatile* const end = Global<void**>(first + sizeof(void*));
        while (current != end) {
            auto* const event = static_cast<ScheduledSpeechEvent*>(*current);
            if (Cell<Word>(event, 8) == id) {
                void* const owner = arguments.owner;
                const unsigned held = Cell<Word>(event, 0xc);
                const unsigned incoming = reinterpret_cast<unsigned>(owner);
                if (incoming == 0 ? held == 0 : held != 0 && held != incoming) {
                    const unsigned tick = Global<Word>(NFS_AT(publishedWorldClockTicks));
                    const unsigned bytes = arguments.bytes;
                    Cell<Word>(event, 0x10) = tick;
                    Cell<Word>(event, 0xc) = incoming;
                    if (bytes != 0) {
                        const void* const source = arguments.payload;
                        CopyPayload(event, source, bytes);
                    }
                }
                work.state = -1;
                attrib::HandleRelease(&work.collection);
                return;
            }
            ++current;
        }
    }
    void* const layout = reinterpret_cast<void*>(Cell<Word>(&work.collection, 8));
    if (Cell<unsigned char>(layout, 0x1a) == 0 && !Gate_704490(&work.collection)) {
        work.state = -1;
        attrib::HandleRelease(&work.collection);
        return;
    }
    if (CodeAt<Count>(0x006fe330u)(&work.collection) != 0) {
        unsigned index = 0;
        unsigned count = CodeAt<Count>(0x006fe330u)(&work.collection);
        while (index < count) {
            void* entry = CodeAt<Attribute>(0x00454810u)(
                &work.collection, 0x4710d6d5u, index);
            if (entry == nullptr) entry = attrib::DefaultValuePtr(0xc);
            attrib::CollectionHandle::BindSpeech(&work.nested, Cell<Word>(entry, 4));
            void* const nestedLayout = reinterpret_cast<void*>(Cell<Word>(&work.nested, 8));
            const int code = Cell<int>(nestedLayout, 4);
            work.state = 1;
            if (SpeechCodeGroups::Contains(code, 4) != 0)
                SpeechCodeGroups::RemoveCode(static_cast<unsigned>(code));
            work.state = 0;
            attrib::HandleRelease(&work.nested);
            ++index;
            count = CodeAt<Count>(0x006fe330u)(&work.collection);
        }
    }
    const unsigned bytes = arguments.bytes;
    // Native passes these two words to the accepted fixed-pool allocator;
    // its body ignores both, but the scheduling packet's size is held.
    using Allocate = void*(unsigned, unsigned);
    void* const block = CodeAt<Allocate>(0x004b1c90u)(0x40, bytes);
    work.pending = static_cast<ScheduledSpeechEvent*>(block);
    work.state = 2;
    auto* const event = block == nullptr ? nullptr : static_cast<ScheduledSpeechEvent*>(
        ::nfs::audio::ScheduledSpeechEvent::Initialize(block));
    work.state = 0;
    work.pending = event;
    if (event == nullptr) {
        work.state = -1;
        attrib::HandleRelease(&work.collection);
        return;
    }
    // All three actual incoming words are captured before the first
    // publication, including when the event aliases the incoming packet.
    const unsigned descriptor = arguments.descriptor;
    const unsigned tag = arguments.tag;
    void* const owner = arguments.owner;
    Cell<Word>(event, 0) = descriptor;
    Cell<Word>(event, 4) = tag;
    Cell<void*>(event, 0xc) = owner;
    Cell<Word>(event, 8) = id;
    void* raised = CodeAt<Attribute>(0x00454810u)(&work.collection, 0xaecbb4adu, 0);
    if (raised == nullptr) raised = attrib::DefaultValuePtr(1);
    const unsigned char raise = Cell<unsigned char>(raised);
    void* const priorityLayout = reinterpret_cast<void*>(Cell<Word>(&work.collection, 8));
    int priority = Cell<short>(priorityLayout, 0x18);
    if (raise != 0) priority += 100;
    Cell<unsigned char>(event, 0x3b) = static_cast<unsigned char>(priority);
    void* threshold = CodeAt<Attribute>(0x00454810u)(&work.collection, 0xffbdad32u, 0);
    if (threshold == nullptr) threshold = attrib::DefaultValuePtr(4);
    if (PositiveThreshold(threshold)) Cell<unsigned char>(event, 0x3e) |= 2u;
    using Queue = void NFS_THISCALL(void*, ScheduledSpeechEvent**);
    CodeAt<Queue>(0x007136e0u)(reinterpret_cast<void*>(NFS_AT(bss_00993390, 4)),
        const_cast<ScheduledSpeechEvent**>(&work.pending));
    // Queue may replace pending; native retains the original event in EBP.
    if (bytes != 0) {
        const void* const source = arguments.payload;
        CopyPayload(event, source, bytes);
    }
    work.state = -1;
    attrib::HandleRelease(&work.collection);
    work.reply = event;
}

ScheduledSpeechEvent* ScheduledSpeechEvent::ScheduleIncoming(volatile Arguments& arguments) {
    static_assert(sizeof(Arguments) == 20);
    static_assert(offsetof(Arguments, payload) == 4);
    static_assert(offsetof(Arguments, descriptor) == 8);
    static_assert(offsetof(Arguments, tag) == 12);
    static_assert(offsetof(Arguments, owner) == 16);
    SchedulingOperation work;
    work.arguments = const_cast<Arguments*>(&arguments);
    platform::RunWithRuntimeCleanup(ScheduleProtected, UnwindScheduling, &work);
    return work.reply;
}

ScheduledSpeechEvent* ScheduledSpeechEvent::Schedule(unsigned bytes, const void* payload,
    unsigned descriptor, unsigned tag, void* owner) {
    Arguments arguments{bytes, payload, descriptor, tag, owner};
    return ScheduleIncoming(arguments);
}

ScheduledSpeechEvent* ScheduledSpeechEvent::ScheduleEntry(unsigned, const void*, unsigned,
    unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ScheduledSpeechEvent::ScheduleIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00713b20, nfs::audio::ScheduledSpeechEvent::ScheduleEntry);
NFS_DIAGNOSTIC_CODE(0x00713b20, nfs::audio::ScheduledSpeechEvent::ScheduleEntry);
