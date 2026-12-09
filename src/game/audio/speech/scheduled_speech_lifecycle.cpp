#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/scheduled_speech_event.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));

// Only this borrowed byte is read or changed; the speaker's remaining layout
// and lifetime belong to its existing owner.
struct __attribute__((may_alias)) SpeakerClaimView {
    unsigned char unk_00[0x18];
    unsigned char claimed;
};
static_assert(offsetof(SpeakerClaimView, claimed) == 0x18);

struct __attribute__((may_alias)) SpeechEventRegistration {
    unsigned char unk_00[0x20];
    ScheduledSpeechEvent* event;
    unsigned char unk_24[8];
};
static_assert(offsetof(SpeechEventRegistration, event) == 0x20);
static_assert(sizeof(SpeechEventRegistration) == 0x2c);

unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile Half& HalfAt(unsigned address) {
    return *reinterpret_cast<volatile Half*>(address);
}

// Keep the original forward DWORD read/store order even when the registration
// run overlaps another observed cell. A general memmove would change that order.
void CopyRegistrationForward(unsigned destination, unsigned source) {
    for (unsigned word = 0; word != sizeof(SpeechEventRegistration) / 4; ++word) {
        const unsigned value = WordAt(source + word * 4);
        WordAt(destination + word * 4) = value;
    }
}
}  // namespace

ScheduledSpeechEvent* NFS_THISCALL ScheduledSpeechEvent::Initialize(void* storage) {
    auto* const event = static_cast<ScheduledSpeechEvent*>(storage);
    volatile ScheduledSpeechEvent& header = *event;
    header.descriptor = 0;
    header.tag = 0;
    header.id = 0x108;
    header.owner = nullptr;
    header.tick = WordAt(NFS_AT(publishedWorldClockTicks));
    header.unk_14 = WordAt(NFS_AT(publishedWorldClockTicks));
    header.unk_18 = 0;
    header.unk_38 = 0;
    header.unk_39 = 0;
    header.unk_3a = 0;
    header.priority = 0;
    const unsigned counter = NFS_AT(bss_00992260);
    header.serial = HalfAt(counter);
    header.flags = 0;
    // Read the actual counter again after both event writes: storage may alias
    // the counter. The native INC is a WORD read/modify/write at this point.
    HalfAt(counter) = static_cast<unsigned short>(HalfAt(counter) + 1u);
    for (unsigned slot = 0; slot != 7; ++slot) {
        header.speakerClaims[slot] = nullptr;
    }
    return event;
}

unsigned NFS_THISCALL ScheduledSpeechEvent::ReleaseAndUnregister(void* storage) {
    auto* const event = static_cast<ScheduledSpeechEvent*>(storage);
    volatile ScheduledSpeechEvent& header = *event;
    unsigned reply = 0;
    for (unsigned slot = 0; slot != 7; ++slot) {
        void* const speaker = header.speakerClaims[slot];
        reply = Address(speaker);
        if (speaker != nullptr) {
            auto& claim = *static_cast<volatile SpeakerClaimView*>(speaker);
            if (claim.claimed == 1) {
                claim.claimed = 0;
            }
        }
        header.speakerClaims[slot] = nullptr;
    }
    header.unk_39 = 0;
    header.unk_3a = 0;

    constexpr unsigned stride = sizeof(SpeechEventRegistration);
    const unsigned registry = NFS_AT(bss_00993C44);
    unsigned cursor = WordAt(registry + 8);
    if (cursor == 0) {
        return reply;  // Native EAX still holds the seventh claim pointer.
    }
    unsigned end = WordAt(registry + 12);
    const unsigned difference = end - cursor;
    const int count = std::bit_cast<int>(difference) / static_cast<int>(stride);
    reply = static_cast<unsigned>(count);
    if (count == 0 || cursor == end) {
        return reply;
    }
    do {
        const unsigned registered = WordAt(cursor + offsetof(SpeechEventRegistration, event));
        if (registered == Address(event)) {
            const unsigned next = cursor + stride;
            reply = next;
            if (next != end) {
                const unsigned heldEnd = end;
                unsigned source = next;
                unsigned destination = cursor;
                do {
                    const unsigned following = source + stride;
                    CopyRegistrationForward(destination, source);
                    source = following;
                    destination += stride;
                } while (source != heldEnd);
                reply = heldEnd;  // EAX after the last native copy iteration.
                end = WordAt(registry + 12);
            }
            end -= stride;
            WordAt(registry + 12) = end;
        } else {
            cursor += stride;
        }
    } while (cursor != end);
    return reply;
}
ScheduledSpeechEvent* ScheduledSpeechEvent::ReleaseAndMaybeFree(
    ScheduledSpeechEvent* subject, volatile unsigned& flags) {
    ScheduledSpeechEvent* const held = Opaque(subject);
    ReleaseAndUnregister(held);
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        CodeAt<void(void*)>(0x004b1ce0u)(held);
    }
    return held;
}

ScheduledSpeechEvent* NFS_THISCALL ScheduledSpeechEvent::ReleaseAndMaybeFreeEntry(
    ScheduledSpeechEvent*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&ScheduledSpeechEvent::ReleaseAndMaybeFree) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b1c00, nfs::audio::ScheduledSpeechEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x004b1c00, nfs::audio::ScheduledSpeechEvent::Initialize);
NFS_BIND_CODE(0x004ccab0, nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister);
NFS_DIAGNOSTIC_CODE(0x004ccab0, nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister);

NFS_BIND_CODE(0x006ff620, nfs::audio::ScheduledSpeechEvent::ReleaseAndMaybeFreeEntry);
NFS_DIAGNOSTIC_CODE(0x006ff620, nfs::audio::ScheduledSpeechEvent::ReleaseAndMaybeFreeEntry);
