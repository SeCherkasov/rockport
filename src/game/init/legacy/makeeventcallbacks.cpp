#include "game/message/events/arena_storage.h"
#include "core/field.h"
#include "game/message/events/event_scratch.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/world_scene/world_animation_event.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
void* NFS_THISCALL Construct_639350(void* self, unsigned handle);
}  // namespace nfs::init



// Make, MakeEvent, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The arena cursor is advanced whatever it held and only then is the old
// value tested.
unsigned Reserve_62b930(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return cursor;
}

// The four-word callback: a 0x20 record built by a constructor (thiscall,
// `ret 0x10`) from the message words +0x4..+0x10, pushed from +0x10 down.
void MakeFour_62b930(void* message, unsigned construct) {
    using MakeFn = void NFS_THISCALL(void* self, unsigned a, unsigned b,
                                     unsigned c, unsigned d);
    const unsigned address = Reserve_62b930(0x20u);
    if (address == 0u) {
        return;
    }
    ::nfs::CodeAt<MakeFn>(construct)(
        reinterpret_cast<void*>(address), At<unsigned>(message, 0x4),
        At<unsigned>(message, 0x8), At<unsigned>(message, 0xc),
        At<unsigned>(message, 0x10));
}

}  // namespace

// 0x0062B930, 92 bytes. EDebugScreenMessage MakeEvent callback: the
// four-word shape with 0x0062B890. Cdecl, one stack word (E+4, read as
// [esp+0x14] with 0x10 pushed), bare `ret`. The EH frame only unwinds.
void MakeEvent_62b930(void* message) {
    MakeFour_62b930(message, CodeAddress(0x0062b890u));
}

}  // namespace nfs::init

namespace nfs::init {
// 0x0062DB20, 92 bytes. ENISCopCarDoors MakeEvent callback: the four-word
// shape with 0x00622B60. Cdecl, one stack word, bare `ret`.
void MakeEvent_62db20(void* message) {
    MakeFour_62b930(message, CodeAddress(0x00622b60u));
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
// A two-word event constructor: thiscall, `ret 0x8`.
using Make639260Fn = void NFS_THISCALL(void* self, unsigned first,
                                       unsigned second);

// The arena cursor is advanced whatever it held and only then is the old
// value tested; null means nothing is built.
void* Reserve_639260() {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + 0x10u;
    return reinterpret_cast<void*>(cursor);
}

}  // namespace

// 0x0062E1F0, 84 bytes. ENISHideCharacter MakeEvent callback: 0x0062E0D0
// builds the event from the message words +0x4 and +0x8. Cdecl, one stack
// word, bare `ret`.
void MakeEvent_62e1f0(void* message) {
    void* const record = Reserve_639260();
    if (record == nullptr) {
        return;
    }
    ::nfs::CodeAt<Make639260Fn>(0x0062e0d0u)(
        record, At<unsigned>(message, 0x4), At<unsigned>(message, 0x8));
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x0062EF00 and 0x0062FE40, two stack words, `ret 0x8`.
using Pair62cb00Fn = void* NFS_THISCALL(void* self, unsigned first,
                                        unsigned second);

}  // namespace

// 0x0062EFD0, 84 bytes. ENISWolrdGeometry MakeEvent callback: a 0x10-byte
// record from 0x00920390 built by 0x0062EF00 from the payload words +0x4
// (first, last push at 0x0062F00F) and +0x8. Same answer as above. Cdecl,
// one stack word, bare `ret`.
void* Make_62efd0(void* payload) {
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    const unsigned next = address + 0x10u;
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = next;
    if (address == 0u) {
        return reinterpret_cast<void*>(next);
    }
    return ::nfs::CodeAt<Pair62cb00Fn>(0x0062ef00u)(
        reinterpret_cast<void*>(address), At<unsigned>(payload, 0x4),
        At<unsigned>(payload, 0x8));
}

}  // namespace nfs::init

namespace nfs::init {
// 0x0062F100: preserve incidental EAX and borrow the incoming message cell.
__attribute__((naked, noinline))
void MakeEvent_62f100(void*) {
    __asm__ volatile("lea 4(%%esp), %%eax\n\t"
                     "push %%eax\n\t"
                     "call %P0\n\t"
                     "lea 4(%%esp), %%esp\n\t"
                     "ret"
                     : : "i"(&::nfs::anim::WorldAnimationEvent::FromMessage)
                     : "memory");
}

}  // namespace nfs::init

namespace nfs::init {

}  // namespace nfs::init

namespace nfs::init {
// 0x00637BD0, 91 bytes. EAIEngineRev MakeEvent callback: a 0x20 record
// built by 0x00637A80 (thiscall, `ret 0xc`) from the handle at 0x0091F1B8
// and the message words +0x4 and +0x8. Cdecl, one stack word, bare `ret`.
void MakeEvent_637bd0(void* message) {
    using MakeFn = void NFS_THISCALL(void* self, unsigned handle,
                                     unsigned a, unsigned b);
    const unsigned address = Reserve_62b930(0x20u);
    if (address == 0u) {
        return;
    }
    const unsigned b = At<unsigned>(message, 0x8);
    const unsigned a = At<unsigned>(message, 0x4);
    ::nfs::CodeAt<MakeFn>(0x00637a80u)(reinterpret_cast<void*>(address),
                                       EventScratch::Word(EventScratch::Slot::SourceKey), a, b);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
// The message word +0x4 and the marker handle at 0x0091F1B8.
void MakeWithHandle_639260(void* message, unsigned construct) {
    void* const record = Reserve_639260();
    if (record == nullptr) {
        return;
    }
    ::nfs::CodeAt<Make639260Fn>(construct)(record,
                                           At<unsigned>(message, 0x4),
                                           EventScratch::Word(EventScratch::Slot::SourceKey));
}

}  // namespace

// 0x00639260, 86 bytes. ENISBurnout MakeEvent callback: 0x00639190 builds
// the event from the message word +0x4 and the handle at 0x0091F1B8.
// Cdecl, one stack word (E+4), bare `ret`. The EH frame only unwinds.
void MakeEvent_639260(void* message) {
    MakeWithHandle_639260(message, CodeAddress(0x00639190u));
}

}  // namespace nfs::init

namespace nfs::init {
namespace {// 0x00639350, one stack word, `ret 0x4`.
using One62cb00Fn = void* NFS_THISCALL(void* self, unsigned handle);

}  // namespace

// 0x00639410, 78 bytes. ENISCarDamageReset MakeEvent callback: a 0x10-byte
// record from 0x00920390 built by 0x00639350 with the word at 0x0091F1B8.
// The payload word is never read. Same answer as above. Cdecl, one stack
// word, bare `ret`.
void* Make_639410(void* /*unused*/) {
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    const unsigned next = address + 0x10u;
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = next;
    if (address == 0u) {
        return reinterpret_cast<void*>(next);
    }
    return ::nfs::Named<One62cb00Fn>(&::nfs::init::Construct_639350)(
        reinterpret_cast<void*>(address), EventScratch::Word(EventScratch::Slot::SourceKey));
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00639B80, 86 bytes. ENISConstraint MakeEvent callback: the same with
// 0x00639AB0. Cdecl, one stack word, bare `ret`.
void MakeEvent_639b80(void* message) {
    MakeWithHandle_639260(message, CodeAddress(0x00639ab0u));
}

}  // namespace nfs::init

namespace nfs::init {
// 0x0063A230, 86 bytes. ENISNitro MakeEvent callback: the same with
// 0x0063A140. Cdecl, one stack word, bare `ret`.
void MakeEvent_63a230(void* message) {
    MakeWithHandle_639260(message, CodeAddress(0x0063a140u));
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0063B660, thiscall, eleven stack words, `ret 0x2c`: the ESpawnSmackable
// constructor. The byte flag travels zero-extended (`xor edx,edx; mov dl`).
using Make63b940Fn = void* NFS_THISCALL(void* self, unsigned first,
                                        unsigned second, unsigned third,
                                        unsigned smackable, unsigned fifth,
                                        unsigned sixth, unsigned seventh,
                                        unsigned eighth, unsigned flag,
                                        unsigned tenth, unsigned handle);

}  // namespace

// 0x0063B940, 158 bytes. ESpawnSmackable MakeEvent callback: takes a
// 0x40-byte record from the queue at 0x00920390 and, when there is one,
// constructs it with 0x0063B660 from the payload's three words at +0x4,
// the word at +0x10, the four words at +0x14, the byte at +0x24, the word
// at 0x0091F1B0 and the handle at 0x0091F1B8. Answers what the constructor
// answers; on a null record the original leaves the advanced cursor in eax,
// and so does this. Cdecl, one stack word, bare `ret`. The EH frame only
// unwinds.
void* Make_63b940(void* payload) {
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    const unsigned next = address + 0x40u;
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = next;
    if (address == 0u) {
        return reinterpret_cast<void*>(next);
    }
    const auto word = [payload](unsigned offset) {
        return At<unsigned>(payload, offset);
    };
    return ::nfs::CodeAt<Make63b940Fn>(0x0063b660u)(
        reinterpret_cast<void*>(address), word(0x4), word(0x8), word(0xc),
        word(0x10), word(0x14), word(0x18), word(0x1c), word(0x20),
        At<unsigned char>(payload, 0x24), EventScratch::Word(EventScratch::Slot::Trigger),
        EventScratch::Word(EventScratch::Slot::SourceKey));
}

}  // namespace nfs::init



namespace nfs::init {
// 0x00642300, 86 bytes. EShowResults MakeEvent callback: 0x00642140 builds
// the event from the message word +0x4 and the byte +0x8, zero-extended
// (`xor edx,edx; mov dl`). Cdecl, one stack word, bare `ret`.
void MakeEvent_642300(void* message) {
    void* const record = Reserve_639260();
    if (record == nullptr) {
        return;
    }
    ::nfs::CodeAt<Make639260Fn>(0x00642140u)(
        record, At<unsigned>(message, 0x4), At<unsigned char>(message, 0x8));
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062b930, nfs::init::MakeEvent_62b930);
NFS_DIAGNOSTIC_CODE(0x0062b930, nfs::init::MakeEvent_62b930);
NFS_BIND_CODE(0x0062db20, nfs::init::MakeEvent_62db20);
NFS_DIAGNOSTIC_CODE(0x0062db20, nfs::init::MakeEvent_62db20);
NFS_BIND_CODE(0x0062e1f0, nfs::init::MakeEvent_62e1f0);
NFS_DIAGNOSTIC_CODE(0x0062e1f0, nfs::init::MakeEvent_62e1f0);
NFS_BIND_CODE(0x0062efd0, nfs::init::Make_62efd0);
NFS_DIAGNOSTIC_CODE(0x0062efd0, nfs::init::Make_62efd0);
NFS_BIND_CODE(0x0062f100, nfs::init::MakeEvent_62f100);
NFS_DIAGNOSTIC_CODE(0x0062f100, nfs::init::MakeEvent_62f100);
NFS_BIND_CODE(0x00637bd0, nfs::init::MakeEvent_637bd0);
NFS_DIAGNOSTIC_CODE(0x00637bd0, nfs::init::MakeEvent_637bd0);
NFS_BIND_CODE(0x00639260, nfs::init::MakeEvent_639260);
NFS_DIAGNOSTIC_CODE(0x00639260, nfs::init::MakeEvent_639260);
NFS_BIND_CODE(0x00639410, nfs::init::Make_639410);
NFS_DIAGNOSTIC_CODE(0x00639410, nfs::init::Make_639410);
NFS_BIND_CODE(0x00639b80, nfs::init::MakeEvent_639b80);
NFS_DIAGNOSTIC_CODE(0x00639b80, nfs::init::MakeEvent_639b80);
NFS_BIND_CODE(0x0063a230, nfs::init::MakeEvent_63a230);
NFS_DIAGNOSTIC_CODE(0x0063a230, nfs::init::MakeEvent_63a230);
NFS_BIND_CODE(0x0063b940, nfs::init::Make_63b940);
NFS_DIAGNOSTIC_CODE(0x0063b940, nfs::init::Make_63b940);
NFS_BIND_CODE(0x00642300, nfs::init::MakeEvent_642300);
NFS_DIAGNOSTIC_CODE(0x00642300, nfs::init::MakeEvent_642300);
