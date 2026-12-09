#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// MayPlay, zSpeech.obj.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Attrib::Instance, 0x14 bytes; +0x08 is its layout.
struct Instance70c600 {
    unsigned words[5];
};
static_assert(sizeof(Instance70c600) == 0x14);

using Attribute70c600Fn = void* NFS_THISCALL(Instance70c600* self,
                                             unsigned key, unsigned index);
using Default70c600Fn = void*(unsigned size);
using ValueCount70c600Fn = unsigned NFS_THISCALL(Instance70c600* self);
using ValueAt70c600Fn = void* NFS_THISCALL(Instance70c600* self,
                                           unsigned index);
using Playing70c600Fn = bool(unsigned id);
using Wide70c600Fn = long double NFS_THISCALL(void* self);
using Key70c600Fn = unsigned NFS_THISCALL(void* self);
using Test70c600Fn = bool NFS_THISCALL(void* self);
using Lookup70c600Fn = void*(unsigned key);
using Fetch70c600Fn = bool NFS_THISCALL(void* self, void** out);

void* History70c600() {
    return &::nfs::audio::SharedSpeechHistory();
}

// 0x00454810 (`ret 0x8`) with the default data area 0x006269B0 (cdecl)
// standing in for a missing attribute, `size` bytes wide.
void* Attribute70c600(Instance70c600* instance, unsigned key,
                      unsigned size, unsigned index = 0) {
    void* value =
        ::nfs::CodeAt<Attribute70c600Fn>(0x00454810u)(instance, key, index);
    if (value == nullptr) {
        value = ::nfs::Named<Default70c600Fn>(&::nfs::attrib::DefaultValuePtr)(size);
    }
    return value;
}

void Close70c600(Instance70c600* instance) {
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
}

void Open70c600(Instance70c600* instance, unsigned key) {
    ::nfs::attrib::CollectionHandle::BindSpeech(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance), key);
}

unsigned ValueCount70c600(Instance70c600* instance) {
    return ::nfs::CodeAt<ValueCount70c600Fn>(0x006fe0f0u)(instance);
}

// Seconds since `stamp`: the tick counter at 0x00925AE8 minus the stamp,
// through `fild`, times the float at 0x00890984. Kept wide.
long double Since70c600(int stamp) {
    return static_cast<long double>(NFS_OBJ(publishedWorldClockTicks) - stamp) *
           NFS_OBJ(sharedQuarterMillisecond);
}

// The layout of an open instance (+0x08).
void* Layout70c600(Instance70c600* instance) {
    return reinterpret_cast<void*>(instance->words[2]);
}

// Everything after the time-out tests of 0x0070C600 (from 0x0070C73B on);
// the caller closes the instance on every answer.
// The object at the event's +0x0C is re-read at each use, as the original
// does at 0x0070C880, 0x0070CAA2 and 0x0070CB0F.
int Classify70c600(void* event, unsigned flags, void* entry,
                   Instance70c600* instance) {
    // 0x0070C759: `cmp [eax],-1; jle` and `cmp eax,[esi]; jle`, signed.
    if (*static_cast<int*>(Attribute70c600(instance, 0x7e18c2f8u, 4)) > -1 &&
        (flags & 0x2u) != 0) {
        const int* const most =
            static_cast<int*>(Attribute70c600(instance, 0x7e18c2f8u, 4));
        if (static_cast<Speech_EventHistory*>(History70c600())->UseCount(
                At<unsigned>(event, 0x8)) > *most) {
            return 2;
        }
    }

    // 0x0070C7F4: 0x41 + jne, on only when the value is above zero.
    // 0x0070C821: 0x5 + jp, the answer when the global is below it.
    if ((flags & 0x4u) != 0 &&
        *static_cast<float*>(Attribute70c600(instance, 0x793293ddu, 4)) >
            NFS_OBJ(sharedFloatZero)) {
        const float* const odds =
            static_cast<float*>(Attribute70c600(instance, 0x793293ddu, 4));
        if (NFS_OBJ(bss_00992258) < *odds) {
            return 4;
        }
    }

    void* const layout = Layout70c600(instance);
    // 0x0070C87B: 0x5 + jnp, the answer when strictly sooner.
    if (At<unsigned short>(entry, 0x4) != 0 && (flags & 0x8u) != 0 &&
        Since70c600(At<int>(entry, 0x0)) < At<float>(layout, 0x14)) {
        return 4;
    }

    // 0x0070C891: 0x41 + jne, the answer only when strictly above.
    if (void* const owner = At<void*>(event, 0xc); owner != nullptr) {
        const long double level = Slot<Wide70c600Fn>(owner, 0x58)(owner);
        if (level > At<float>(layout, 0x10) && (flags & 0x10u) != 0) {
            return 4;
        }
    }

    if (ValueCount70c600(instance) != 0 && (flags & 0x20u) != 0) {
        // 0x0070C8C8: 0x41 + jne to the second walk unless strictly above.
        if (At<float>(Layout70c600(instance), 0x8) >
            NFS_OBJ(sharedFloatZero)) {
            bool found = false;
            for (unsigned i = 0; i < ValueCount70c600(instance); ++i) {
                const unsigned key = At<unsigned>(
                    Attribute70c600(instance, 0xc8c5d475u, 0xc, i), 0x4);
                Instance70c600 other;
                Open70c600(&other, key);
                int stamp;
                static_cast<Speech_EventHistory*>(History70c600())->ReadLastUse(
                    reinterpret_cast<unsigned*>(&stamp),
                    At<unsigned>(Layout70c600(&other), 0x4));
                const int count = static_cast<Speech_EventHistory*>(History70c600())->UseCount(
                    At<unsigned>(Layout70c600(&other), 0x4));
                bool playing = false;
                void* const manager = NFS_OBJ(bss_00992230);
                if (manager != nullptr) {
                    void* const current = At<void*>(manager, 0x88);
                    if (current != nullptr &&
                        At<unsigned>(current, 0x8) ==
                            At<unsigned>(Layout70c600(&other), 0x4)) {
                        playing = true;
                    }
                }
                // 0x0070C987: 0x5 + jp, the count matters only when sooner.
                const bool recent =
                    Since70c600(stamp) <
                        At<float>(Layout70c600(instance), 0x8) &&
                    count > 0;
                Close70c600(&other);
                if (recent || playing) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                return 4;
            }
        } else {
            if (::nfs::audio::SharedSpeechEvents().events.size == 0) {
                return 4;
            }
            void* const first = *Global<void**>(NFS_ADDR(::nfs::audio::SharedSpeechEvents().events.head));
            const unsigned wanted = ::nfs::attrib::SpeechHashIDMap::Lookup(At<unsigned>(first, 0x8));
            bool found = false;
            for (unsigned i = 0; i < ValueCount70c600(instance); ++i) {
                const unsigned key = At<unsigned>(
                    ::nfs::CodeAt<ValueAt70c600Fn>(0x006fe0d0u)(instance, i),
                    0x4);
                Instance70c600 other;
                Open70c600(&other, key);
                const bool playing = ::nfs::CodeAt<Playing70c600Fn>(0x006ff320u)(At<unsigned>(Layout70c600(&other), 0x4));
                const unsigned collection =
                    ::nfs::attrib::HandleGetCollectionKey(
                        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&other));
                Close70c600(&other);
                if (collection == wanted || playing) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                return 4;
            }
        }
    }

    if (*static_cast<unsigned char*>(
            Attribute70c600(instance, 0x4b331604u, 1)) != 0 &&
        (flags & 0x40u) != 0 && At<void*>(event, 0xc) != nullptr) {
        void* const owner = At<void*>(event, 0xc);
        void* held = nullptr;
        void* const pair = ::nfs::CodeAt<Lookup70c600Fn>(0x0041ad40u)(
            Slot<Key70c600Fn>(owner, 0x28)(owner));
        if (pair != nullptr) {
            ::nfs::CodeAt<Fetch70c600Fn>(0x0040e1a0u)(pair, &held);
            if (held != nullptr && !Slot<Test70c600Fn>(held, 0x4)(held)) {
                return 4;
            }
        }
    }

    if (*static_cast<unsigned char*>(
            Attribute70c600(instance, 0xe0241fc1u, 1)) != 0 &&
        (flags & 0x80u) != 0) {
        void* const owner = At<void*>(event, 0xc);
        if (owner != nullptr && !Slot<Test70c600Fn>(owner, 0x70)(owner)) {
            return 4;
        }
    }

    return -1;
}

}  // namespace

// 0x0070C600, 1582 bytes. Whether a speech event may be spoken now; answers
// 0 (yes), 2 or 4 (not now). A null event answers 2. The history entry of
// the event's id +0x08 (0x004CB3F0 on 0x00992718) and an Attrib instance on
// the collection the hash map 0x009933F0 gives for that id are taken, and
// the speaker object at 0x00993CC8 is read once, before any test. Each bit
// of `flags` enables one test: 0x2 the repeat count, 0x4 the odds against
// the global 0x00992258, 0x8 the time since the entry's stamp, 0x10 the
// level slot 0x58 of +0x0C, 0x20 the two walks over the 0xC8C5D475 list,
// 0x40 and 0x80 the checks through +0x0C, 0x100 the short at +0x104 of the
// speaker against the byte attributes 0x77F20778/0x69603485, 0x200 the
// absolute speed +0x108 against 0x0994E624/0xB9BEFDE0. Bit 1 of +0x3E asks
// for a wait first: while the time since +0x10 is below 0xFFBDAD32 the
// answer is 4, after it +0x10 is re-stamped and the bit cleared. The EH
// frame only closes the instance(s). cdecl, bare `ret`.
int MayPlay_70c600(void* event, unsigned flags) {
    if (event == nullptr) {
        return 2;
    }
    void* const entry = static_cast<Speech_EventHistory*>(History70c600())->FindUsage(
        At<unsigned>(event, 0x8));
    Instance70c600 instance;
    Open70c600(&instance, ::nfs::attrib::SpeechHashIDMap::Lookup(At<unsigned>(event, 0x8)));
    void* const speaker = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));

    int answer = -1;
    if ((At<unsigned char>(event, 0x3e) & 0x2u) != 0) {
        const float wait =
            *static_cast<float*>(Attribute70c600(&instance, 0xffbdad32u, 4));
        const int now = NFS_OBJ(publishedWorldClockTicks);
        // 0x0070C6AC: 0x5 + jp -- the wait holds only while strictly below.
        if (static_cast<long double>(now - At<int>(event, 0x10)) *
                NFS_OBJ(sharedQuarterMillisecond) <
            wait) {
            answer = 4;
        } else {
            At<int>(event, 0x10) = now;
            At<unsigned char>(event, 0x3e) &= 0xfdu;
        }
    }
    // 0x0070C707: 0x41 + jne, the answer only when strictly past the limit.
    if (answer < 0 && Since70c600(At<int>(event, 0x10)) >
                          At<float>(Layout70c600(&instance), 0xc) &&
        (flags & 0x1u) != 0) {
        answer = 2;
    }
    if (answer < 0) {
        answer = Classify70c600(event, flags, entry, &instance);
    }
    if (answer < 0) {
        answer = 0;
        const short level = At<short>(speaker, 0x104);
        // 0x0070CB4E: jg, then 0x0070CB75: jge -- signed, byte widened.
        const bool inside =
            !(level > static_cast<signed char>(*static_cast<unsigned char*>(
                          Attribute70c600(&instance, 0x77f20778u, 1)))) &&
            level >= static_cast<signed char>(*static_cast<unsigned char*>(
                         Attribute70c600(&instance, 0x69603485u, 1)));
        if (!inside && (flags & 0x100u) != 0) {
            answer = 4;
        }
    }
    if (answer == 0) {
        // 0x0070CB93: fabs, rounded to float in the argument slot.
        volatile float speed_slot = static_cast<float>(
            __builtin_fabsl(At<float>(speaker, 0x108)));
        const float low =
            *static_cast<float*>(Attribute70c600(&instance, 0x0994e624u, 4));
        // 0x0070CBB9: 0x5 + jnp, out of range when strictly below `low`.
        bool outside = speed_slot < low;
        if (!outside) {
            const float high = *static_cast<float*>(
                Attribute70c600(&instance, 0xb9befde0u, 4));
            // 0x0070CBE4: 0x41 + jne, out of range only when strictly above.
            outside = speed_slot > high;
        }
        if (outside && (flags & 0x200u) != 0) {
            answer = 4;
        }
    }
    Close70c600(&instance);
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070c600, nfs::audio::MayPlay_70c600);
NFS_DIAGNOSTIC_CODE(0x0070c600, nfs::audio::MayPlay_70c600);
