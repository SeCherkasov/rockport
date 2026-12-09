#include "core/original_data/shared/camera_support_tables.h"
#include "game/egami/shape_elements.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/text/game_language.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/thread/system_mutex.h"
#include "platform/resolutions.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/net/legacy/cwebofferug2.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL Reset_79df40(void* self, void* first, void* second);

}  // namespace nfs::frontend
namespace nfs::sweep29 {
void ApplyTierDefaults_6c1b60();
}  // namespace nfs::sweep29

// game/frontend/legacy/getsingleton.cpp. GCC carries the namespace in the mangled
// name, so the declaration has to stand where the definition does.
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13

// Leaves of the 0x00510300..0x00513780 block: front-end screens, the rival
// name table, the on-screen log and the little handlers that hang off them.
//
// What holds them together is their shape rather than their subject: each is a
// handful of field moves around one or two calls outwards. Where the call goes
// to something we have already replaced it is made by name -- going through
// OriginalAt would land on our own jump and come straight back here, which is
// what `make abi` looks for. Where the far side is still the game's, the
// address is used with the convention the original hands it.
//
// Track-map transform operations live with UITrackMapStreamer in map/.

namespace nfs::math {
int TableAngle(float a, float b);
}  // namespace nfs::math

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory


namespace nfs::shape5 {
template <unsigned First, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructWordAndClear(void* self);
}  // namespace nfs::shape5

namespace nfs::shape27 {
void* NFS_THISCALL CopyFourWordsBack(void* self, const void* source);
}  // namespace nfs::shape27

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl

namespace nfs::str {
int Compare(const char* left, const char* right);
int CompareNoCase(const char* left, const char* right);
char* Copy(char* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
unsigned HashFormatted(const char* format, ...);
unsigned Length(const char* text);
}  // namespace nfs::str

namespace nfs::attrib {
}  // namespace nfs::attrib

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
unsigned char NFS_THISCALL Classify_56d750(const void* self);
void NFS_THISCALL Push_56e300(void* self, void* value);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A four-byte float sitting at a fixed address of the image.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x0056E300 answers with the slot it displaces -- its first instruction is
// `mov eax,[ecx+0x68]` and nothing writes eax after it. The three handlers
// below fall out of that call straight into `ret`, so what their own caller
// sees is that displaced value. Our replacement of 0x0056E300 is declared
// void, so the value is read out here, before the push moves it.
int PushAndAnswer(void* self, unsigned value) {
    void* const displaced = At<void*>(self, 0x68);
    ::nfs::frontend::Push_56e300(self, reinterpret_cast<void*>(value));
    return static_cast<int>(reinterpret_cast<unsigned>(displaced));
}

}  // namespace

// The position of the node held at +0x18 along the ring at +0x10, counted from
// one. A missing node asks for position zero, which the ring answers with one,
// so the result is the same minus one either way.

// The same position taken along the ring at +0x3C and divided, signed, by the
// stride at +0x4C.
int NFS_THISCALL IndexDiv_510700(void* self) {
    void* const node = At<void*>(self, 0x44);
    const int stride = At<int>(self, 0x4c);
    const void* const key =
        (node == nullptr) ? nullptr : static_cast<unsigned char*>(node) + 4;
    const int position = static_cast<int>(::nfs::stl::RingPositionOf(
                             static_cast<unsigned char*>(self) + 0x3c, key)) -
                         1;
    return position / stride;
}

// And the same again, asking only whether the division comes out even.
int NFS_THISCALL IndexAligned_510740(void* self) {
    void* const node = At<void*>(self, 0x44);
    const int stride = At<int>(self, 0x4c);
    const void* const key =
        (node == nullptr) ? nullptr : static_cast<unsigned char*>(node) + 4;
    const int position = static_cast<int>(::nfs::stl::RingPositionOf(
                             static_cast<unsigned char*>(self) + 0x3c, key)) -
                         1;
    return (position % stride) == 0;
}

// One item handed to the fixed queue at 0x0091A098 as an array of one. The
// address that goes out is the address of this function's own first argument
// slot: the original takes it with `lea eax,[esp+0x10]` and the queue only
// reads through it.
unsigned SendOne_510a10(void* item, void* first, void* second, void* third) {
    return ::nfs::CodeAt<unsigned(void*, unsigned, void*, void*, void*)>(0x00508b10u)(&item, 1u, first, second, third);
}

// The same, through the shorter entry, with nothing beside the item.
unsigned SendOne_510a30(void* item) {
    unsigned key = reinterpret_cast<unsigned>(item);
    return static_cast<unsigned>(
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&key, 1));
}

// One fixed message to the sink at +0x2C, if there is one. The original writes
// eax only through that call, and none of its ten callers reads it.
template <unsigned Key>
void NFS_THISCALL Notify(void* self) {
    void* const sink = At<void*>(self, 0x2c);
    if (sink != nullptr) {
        ::nfs::CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00586760u)(sink, Key);
    }
}

// Where the value the object keeps at +0x24 stands in the object's own list.
unsigned NFS_THISCALL Index_5110f0(void* self) {
    return ::nfs::frontend::IndexOf_586ca0(self, At<void*>(self, 0x24));
}

// The same question about +0x2C, put to the other of the two lists.
unsigned NFS_THISCALL Index_511100(void* self) {
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*, const void*)>(0x00586cf0u)(
        self, At<void*>(self, 0x2c));
}

// A value looked up in the list and the position before it selected.
unsigned NFS_THISCALL SelectAt_511110(void* self, void* wanted) {
    const unsigned index = ::nfs::frontend::IndexOf_586ca0(self, wanted);
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*, unsigned)>(0x005a8d10u)(
        self, index - 1u);
}

// A name for the current mode, thirteen of them and one for everything else.
// The original spells this as a jump table indexed from one; the order below is
// the table's, not the order the bodies lie in.
unsigned Choose_511570() {
    switch (::nfs::text::GameLanguage::Current() - 1u) {
        case 0: return 0x087b81cdu;
        case 1: return 0x087b846eu;
        case 2: return 0x087b8eceu;
        case 3: return 0x087bb8d4u;
        case 4: return 0x087b79bdu;
        case 5: return 0x087bb9bfu;
        case 6: return 0x087b7723u;
        case 7: return 0x087b96bcu;
        case 8: return 0x087b73c4u;
        case 9: return 0x087b90abu;
        case 10: return 0x087bbc0du;
        case 11: return 0x087babfbu;
        case 12: return 0x087b80adu;
        default: return 0x087b7d0au;
    }
}

// The same table with four of its middle entries folded into the fallback.
unsigned Choose_511820() {
    switch (::nfs::text::GameLanguage::Current() - 1u) {
        case 0: return 0x087b81cdu;
        case 1: return 0x087b846eu;
        case 2: return 0x087b8eceu;
        case 3: return 0x087bb8d4u;
        case 4: return 0x087b79bdu;
        case 5: return 0x087bb9bfu;
        case 6: return 0x087b7723u;
        case 11: return 0x087babfbu;
        case 12: return 0x087b80adu;
        default: return 0x087b7d0au;
    }
}

// A message passed to the common handler, with one key answered seven instead
// while the pointer at 0x0091CA40 is still empty. The handler runs either way:
// the original calls it before it looks at the key at all.
int NFS_THISCALL Handle_5116f0(void* self, unsigned key, unsigned value) {
    const int answer =
        ::nfs::CodeAt<int NFS_THISCALL(void*, unsigned, unsigned)>(0x00573c00u)(
            self, key, value);
    if (key == 0x7b6b89d7u && NFS_OBJ(bss_0091CA40) == nullptr) {
        return 7;
    }
    return answer;
}


// One key remembered: the row the object's own index picks out of the table at
// 0x0091E00C is kept at 0x0091C2B0. Every other key is dropped. Four words of
// arguments come in and only the first is looked at.
void NFS_THISCALL Handle_511930(void* self, unsigned key, unsigned, unsigned,
                                unsigned) {
    if (key != 0x0c407210u) {
        return;
    }
    const unsigned index = At<unsigned>(self, 0x18);
    Global<unsigned>(NFS_AT(bss_0091C2B0)) =
        ::nfs::CodeAt<unsigned NFS_THISCALL(void*, unsigned)>(0x005ddb00u)(
            static_cast<void*>(::nfs::attrib::GameplayManager::Current()), index);
}

// The item at +0x1C handed back to the queue at +0x20 and the two fields that
// named it put back to nothing and to all ones.
unsigned NFS_THISCALL Release_5119a0(void* self) {
    const unsigned answer =
        static_cast<unsigned>(::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(
            reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(self) + 0x20),
            At<int>(self, 0x1c)));
    At<unsigned>(self, 0x1c) = 0;
    At<int>(self, 0x14) = -1;
    return answer;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TableAngleFn = decltype(::nfs::math::TableAngle);

// The angle of a pair of floats, in the table's own sixteenths of a turn,
// scaled into whatever unit the constant at 0x00894958 names. Only the low word
// of the table's answer carries meaning; the original takes it with `movzx`.
// The product stays in the x87 register, which is what the return type says.
long double NFS_STDCALL AngleOf_511df0(const float* pair) {
    const unsigned short raw = static_cast<unsigned short>(
        ::nfs::Named<TableAngleFn>(&::nfs::math::TableAngle)(pair[1], pair[0]));
    return static_cast<long double>(static_cast<int>(raw)) *
           Constant(NFS_AT_INT(packedAngleDegreesPerUnit));
}

// Two fields of the object the fixed accessor at 0x007E9320 hands back. That
// accessor takes its object in ecx and passes it on, so ecx is live across
// these two calls and both are thiscall.
unsigned NFS_THISCALL Get_511ed0(void* self) {
    return At<unsigned>(::nfs::egami::FindShapeElement(self, ::nfs::egami::ShapeElementKind::Image), 0x18);
}

unsigned NFS_THISCALL Get_511ee0(void* self) {
    return At<unsigned>(::nfs::egami::FindShapeElement(self, ::nfs::egami::ShapeElementKind::Image), 0x1c);
}

// A message that is answered minus one for one key, and only while the object
// at +0xDC classifies as nothing. Every other message is answered with the
// second word of arguments, unchanged.
int NFS_THISCALL Handle_511fa0(void* self, unsigned key, int fallback) {
    if (key == 0x610fb237u &&
        ::nfs::frontend::Classify_56d750(At<void*>(self, 0xdc)) == 0) {
        return -1;
    }
    return fallback;
}

// The block the object holds in its first word given back to the general heap,
// and the word cleared. The block came from there: the original reaches the
// heap the same way, by the plain free.
void NFS_THISCALL Release_512000(void* self) {
    void* const block = At<void*>(self, 0x0);
    if (block != nullptr) {
        ::nfs::memory::HeapFree(block);
        At<void*>(self, 0x0) = nullptr;
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CopyFourWordsBackFn = decltype(::nfs::shape27::CopyFourWordsBack);

// The base copied by the base's own assignment, then thirteen words of our own
// on top of it. The object comes back, as an assignment's does.
void* NFS_THISCALL Assign_5121f0(void* self, const void* source) {
    ::nfs::Named<CopyFourWordsBackFn>(&::nfs::shape27::CopyFourWordsBack)(self, source);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x1c);
    At<unsigned>(self, 0x20) = At<unsigned>(source, 0x20);
    At<unsigned>(self, 0x24) = At<unsigned>(source, 0x24);
    At<unsigned>(self, 0x28) = At<unsigned>(source, 0x28);
    At<unsigned>(self, 0x2c) = At<unsigned>(source, 0x2c);
    At<unsigned>(self, 0x30) = At<unsigned>(source, 0x30);
    At<unsigned>(self, 0x34) = At<unsigned>(source, 0x34);
    At<unsigned>(self, 0x38) = At<unsigned>(source, 0x38);
    At<unsigned>(self, 0x3c) = At<unsigned>(source, 0x3c);
    At<unsigned>(self, 0x40) = At<unsigned>(source, 0x40);
    return self;
}

// A constructor: the base's, then this class's own table over the first word,
// a count of ten and two empty fields far out in the object.
void* NFS_THISCALL Construct_512270(void* self) {
    auto* const obj = static_cast<::nfs::net::CWebOfferUG2*>(self);
    ::nfs::shape5::ConstructWordAndClear<0x8b68f0u, 0x4u, 0x8u, 0xf0u>(self);
    obj->field_734 = 0;
    At<unsigned>(self, 0x738) = 0;
    obj->field_0 = NFS_AT(rdata_0089B230);
    obj->field_730 = 0xa;
    return self;
}

// Whether the name the object keeps in one of its two string fields is the
// given one, letter case ignored. The original folds the comparison's answer to
// one or nothing with `neg`/`sbb`/`inc`.
template <unsigned Field>
int NFS_THISCALL NameMatches(void* self, const char* name) {
    return ::nfs::str::CompareNoCase(name, At<const char*>(self, Field)) == 0;
}

// Three answers about a filled-in form: one when the two strings at +0x40 and
// +0x60 differ, four when either of the two numbers is out of range, and
// nothing when all is well.
int NFS_THISCALL Validate_512a90(void* self) {
    if (::nfs::str::Compare(static_cast<const char*>(self) + 0x40,
                            static_cast<const char*>(self) + 0x60) != 0) {
        return 1;
    }
    const int first = At<int>(self, 0x104);
    if (first < 1 || first > 0x1f) {
        return 4;
    }
    const int second = At<int>(self, 0x108);
    if (second < 1 || second > 0xc) {
        return 4;
    }
    return 0;
}

// The answer to a prompt. A prompt that came back with something at +0x0C was
// answered by the second button; one that came back empty was answered by the
// first, and then either the wider machinery is told so or, when the byte at
// +0x34 is set, the singleton at 0x0079BAC0 is asked to act.
//
// The two zeroes the original pushes before that singleton call are not its
// arguments -- it takes none and does not clean them. They are the arguments of
// the call after it, which MSVC pushed first because the object of that call is
// what the singleton hands back.
int NFS_THISCALL Handle_512ef0(void* self, void* prompt) {
    At<unsigned char>(self, 0x35) = 0;
    const unsigned char armed = At<unsigned char>(self, 0x34);
    if (At<void*>(prompt, 0xc) != nullptr) {
        if (armed == 0) {
            At<unsigned char>(self, 0x2d) = 0;
            At<unsigned char>(self, 0x2f) = 1;
        }
        return 0;
    }
    if (armed != 0) {
        void* const owner = nfs::sweep13::GetSingleton_79bac0();
        return ::nfs::Named<int NFS_THISCALL(void*, void*, void*)>(&::nfs::frontend::Reset_79df40)(
            owner, nullptr, nullptr);
    }
    At<unsigned char>(self, 0x36) = 1;
    return PushAndAnswer(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134, 2u);
}

// The same shape without an object of its own: a prompt answered by the second
// button only sets a flag, one answered by the first sets two and pushes the
// next state.
int Handle_512f50(void* prompt, void* target) {
    if (At<void*>(prompt, 0xc) != nullptr) {
        At<unsigned char>(target, 0x2f) = 1;
        return static_cast<int>(reinterpret_cast<unsigned>(prompt));
    }
    At<unsigned char>(target, 0x2e) = 1;
    At<unsigned char>(target, 0x2f) = 0;
    return PushAndAnswer(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134, 3u);
}

// A pending request dropped: the flag goes down first, and the handle is given
// back only if there is one. The flag is cleared whether or not there is,
// which is why the store sits before the test in both.
template <unsigned Flag, unsigned Handle>
void NFS_THISCALL Retire(void* self) {
    if (At<unsigned char>(self, Flag) != 1) {
        return;
    }
    void* const handle = At<void*>(self, Handle);
    At<unsigned char>(self, Flag) = 0;
    if (handle == nullptr) {
        return;
    }
    ::nfs::frontend::OwnedDialogSession::Dismiss(handle);
    At<void*>(self, Handle) = nullptr;
}

// The same drop followed by a fresh request in the same slot, put together
// from the four words the object keeps for it.
template <unsigned Flag, unsigned Handle, unsigned Params>
void NFS_THISCALL Restart(void* self) {
    if (At<unsigned char>(self, Flag) != 1) {
        return;
    }
    void* const handle = At<void*>(self, Handle);
    At<unsigned char>(self, Flag) = 0;
    if (handle != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(handle);
        At<void*>(self, Handle) = nullptr;
    }
    At<void*>(self, Handle) =
        ::nfs::CodeAt<void*(void*, const void*, unsigned, unsigned, unsigned,
                         unsigned, unsigned)>(0x00598970u)(
            At<void*>(self, 0x10), reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)),
            1u, At<unsigned>(self, Params + 0x0),
            At<unsigned>(self, Params + 0x4), At<unsigned>(self, Params + 0x8),
            At<unsigned>(self, Params + 0xc));
}

// Whether the text the object holds at +0x12D has anything in it. An empty one
// puts a fixed message up instead and answers no. The one word of arguments is
// taken off the stack and never looked at.
bool NFS_THISCALL Handle_5131f0(void* self, void*) {
    if (static_cast<int>(::nfs::str::Length(
            static_cast<const char*>(self) + 0x12d)) > 0) {
        return true;
    }
    ::nfs::CodeAt<void(void*, const void*, unsigned, unsigned, unsigned,
                    unsigned)>(0x00598700u)(
        At<void*>(self, 0x10), reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1u,
        0xd29a1a18u, 3u, 0xcu);
    return false;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// The lock at +0x04 built, and yes as the answer. Only the low byte of the
// answer is written by the original.
bool NFS_THISCALL Init_513240(void* self) {
    ::nfs::thread::SystemMutex::Initialize(self);
    return true;
}


// The same request armed on the object itself, its text taken either from a
// literal of the image or from the name table, by which button came back.
void NFS_THISCALL Handle_5135e0(void* self, void* prompt) {
    At<unsigned char>(self, 0x11a2) = 1;
    if (At<void*>(prompt, 0xc) != nullptr) {
        At<unsigned>(self, 0x11bc) = NFS_AT(rdata_0089B2AC);
    } else {
        At<unsigned>(self, 0x11bc) = ::nfs::frontend::FindOrFallback(
            0xa19617bdu);
    }
    At<unsigned>(self, 0x11b0) = 0x417b2601u;
    At<int>(self, 0x11b4) = -1;
    At<int>(self, 0x11b8) = -1;
    At<unsigned char>(self, 0x11ac) = 1;
}

// A line added to the log the object keeps at +0x7C. The buffer is a fixed
// 0x1000 bytes and never grows: while the new line would not fit, whole lines
// are dropped off the front, one per turn of the outer loop, and the count at
// +0x78 goes down with each. What is left is moved to the front, the new text
// is appended with a newline behind it, and the scroll position at +0x74 --
// only once it is past the second line -- follows the bottom down.
//
// The length of what is already there is asked of nfs::str::Length rather than
// walked here: GCC recognises the walk the original spells out and turns it
// into a call to the runtime's strlen, where the original calls nothing.
void NFS_THISCALL AppendLine_5136e0(void* self, const char* text,
                                    unsigned count) {
    char* const buffer = static_cast<char*>(self) + 0x7c;
    char* head = buffer;
    int remaining = static_cast<int>(::nfs::str::Length(buffer));
    const int added = static_cast<int>(count);

    while (remaining + added + 1 >= 0x1000) {
        while (*head != '\n') {
            ++head;
            --remaining;
        }
        ++head;
        --remaining;
        --At<int>(self, 0x78);
    }

    if (head > buffer) {
        ::nfs::str::Copy(buffer, head);
    }

    char* tail = buffer + remaining;
    ::nfs::str::CopyN(tail, text, count);
    tail += count;
    tail[0] = '\n';
    tail[1] = '\0';

    const int lines = At<int>(self, 0x78) + 1;
    int top = At<int>(self, 0x74);
    At<int>(self, 0x78) = lines;
    if (top > 2) {
        ++top;
        At<int>(self, 0x74) = top;
        if (top > lines) {
            At<int>(self, 0x74) = lines;
        }
    }
}

// Whether a screen is one of the three named in the image.
int Match_513780(const char* name) {
    if (::nfs::str::Compare(name, reinterpret_cast<const char*>(NFS_AT(rdata_0089B2E4))) ==
        0) {
        return 1;
    }
    if (::nfs::str::Compare(name, reinterpret_cast<const char*>(NFS_AT(rdata_0089B2D8))) ==
        0) {
        return 1;
    }
    if (::nfs::str::Compare(name, reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8))) ==
        0) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00510700, nfs::frontend::IndexDiv_510700);
NFS_DIAGNOSTIC_CODE(0x00510700, nfs::frontend::IndexDiv_510700);
NFS_BIND_CODE(0x00510740, nfs::frontend::IndexAligned_510740);
NFS_DIAGNOSTIC_CODE(0x00510740, nfs::frontend::IndexAligned_510740);
NFS_BIND_CODE(0x00510a10, nfs::frontend::SendOne_510a10);
NFS_DIAGNOSTIC_CODE(0x00510a10, nfs::frontend::SendOne_510a10);
NFS_BIND_CODE(0x00510a30, nfs::frontend::SendOne_510a30);
NFS_DIAGNOSTIC_CODE(0x00510a30, nfs::frontend::SendOne_510a30);
NFS_BIND_CODE(0x005110b0, nfs::frontend::Notify<0x7ab5521au>);
NFS_DIAGNOSTIC_CODE(0x005110b0, nfs::frontend::Notify<0x7ab5521au>);
NFS_BIND_CODE(0x005110d0, nfs::frontend::Notify<0x249db7b7u>);
NFS_DIAGNOSTIC_CODE(0x005110d0, nfs::frontend::Notify<0x249db7b7u>);
NFS_BIND_CODE(0x005110f0, nfs::frontend::Index_5110f0);
NFS_DIAGNOSTIC_CODE(0x005110f0, nfs::frontend::Index_5110f0);
NFS_BIND_CODE(0x00511100, nfs::frontend::Index_511100);
NFS_DIAGNOSTIC_CODE(0x00511100, nfs::frontend::Index_511100);
NFS_BIND_CODE(0x00511110, nfs::frontend::SelectAt_511110);
NFS_DIAGNOSTIC_CODE(0x00511110, nfs::frontend::SelectAt_511110);
NFS_BIND_CODE(0x00511570, nfs::frontend::Choose_511570);
NFS_DIAGNOSTIC_CODE(0x00511570, nfs::frontend::Choose_511570);
NFS_BIND_CODE(0x005116f0, nfs::frontend::Handle_5116f0);
NFS_DIAGNOSTIC_CODE(0x005116f0, nfs::frontend::Handle_5116f0);
NFS_BIND_CODE(0x00511820, nfs::frontend::Choose_511820);
NFS_DIAGNOSTIC_CODE(0x00511820, nfs::frontend::Choose_511820);
NFS_BIND_CODE(0x00511930, nfs::frontend::Handle_511930);
NFS_DIAGNOSTIC_CODE(0x00511930, nfs::frontend::Handle_511930);
NFS_BIND_CODE(0x005119a0, nfs::frontend::Release_5119a0);
NFS_DIAGNOSTIC_CODE(0x005119a0, nfs::frontend::Release_5119a0);
NFS_BIND_CODE(0x00511df0, nfs::frontend::AngleOf_511df0);
NFS_DIAGNOSTIC_CODE(0x00511df0, nfs::frontend::AngleOf_511df0);
NFS_BIND_CODE(0x00511ed0, nfs::frontend::Get_511ed0);
NFS_DIAGNOSTIC_CODE(0x00511ed0, nfs::frontend::Get_511ed0);
NFS_BIND_CODE(0x00511ee0, nfs::frontend::Get_511ee0);
NFS_DIAGNOSTIC_CODE(0x00511ee0, nfs::frontend::Get_511ee0);
NFS_BIND_CODE(0x00511fa0, nfs::frontend::Handle_511fa0);
NFS_DIAGNOSTIC_CODE(0x00511fa0, nfs::frontend::Handle_511fa0);
NFS_BIND_CODE(0x00512000, nfs::frontend::Release_512000);
NFS_DIAGNOSTIC_CODE(0x00512000, nfs::frontend::Release_512000);
// 0x005120A0 is replaced in rows.cpp (UnicodeFile_FixEndian).
NFS_BIND_CODE(0x005121f0, nfs::frontend::Assign_5121f0);
NFS_DIAGNOSTIC_CODE(0x005121f0, nfs::frontend::Assign_5121f0);
NFS_BIND_CODE(0x00512270, nfs::frontend::Construct_512270);
NFS_DIAGNOSTIC_CODE(0x00512270, nfs::frontend::Construct_512270);
NFS_BIND_CODE(0x00512680, nfs::frontend::NameMatches<0x15cu>);
NFS_DIAGNOSTIC_CODE(0x00512680, nfs::frontend::NameMatches<0x15cu>);
NFS_BIND_CODE(0x005126a0, nfs::frontend::NameMatches<0x160u>);
NFS_DIAGNOSTIC_CODE(0x005126a0, nfs::frontend::NameMatches<0x160u>);
NFS_BIND_CODE(0x00512a90, nfs::frontend::Validate_512a90);
NFS_DIAGNOSTIC_CODE(0x00512a90, nfs::frontend::Validate_512a90);
NFS_BIND_CODE(0x00512ef0, nfs::frontend::Handle_512ef0);
NFS_DIAGNOSTIC_CODE(0x00512ef0, nfs::frontend::Handle_512ef0);
NFS_BIND_CODE(0x00512f50, nfs::frontend::Handle_512f50);
NFS_DIAGNOSTIC_CODE(0x00512f50, nfs::frontend::Handle_512f50);
NFS_BIND_CODE(0x005130c0, nfs::frontend::Retire<0x1acu, 0x19cu>);
NFS_DIAGNOSTIC_CODE(0x005130c0, nfs::frontend::Retire<0x1acu, 0x19cu>);
NFS_BIND_CODE(0x00513180, nfs::frontend::Restart<0x1b0u, 0x19cu, 0x1b4u>);
NFS_DIAGNOSTIC_CODE(0x00513180, nfs::frontend::Restart<0x1b0u, 0x19cu, 0x1b4u>);
NFS_BIND_CODE(0x005131f0, nfs::frontend::Handle_5131f0);
NFS_DIAGNOSTIC_CODE(0x005131f0, nfs::frontend::Handle_5131f0);
NFS_BIND_CODE(0x00513240, nfs::frontend::Init_513240);
NFS_DIAGNOSTIC_CODE(0x00513240, nfs::frontend::Init_513240);
NFS_BIND_CODE(0x005134b0, nfs::frontend::Restart<0x11acu, 0x1168u, 0x11b0u>);
NFS_DIAGNOSTIC_CODE(0x005134b0, nfs::frontend::Restart<0x11acu, 0x1168u, 0x11b0u>);
NFS_BIND_CODE(0x00513520, nfs::frontend::Retire<0x11a2u, 0x1168u>);
NFS_DIAGNOSTIC_CODE(0x00513520, nfs::frontend::Retire<0x11a2u, 0x1168u>);
NFS_BIND_CODE(0x005135e0, nfs::frontend::Handle_5135e0);
NFS_DIAGNOSTIC_CODE(0x005135e0, nfs::frontend::Handle_5135e0);
NFS_BIND_CODE(0x005136e0, nfs::frontend::AppendLine_5136e0);
NFS_DIAGNOSTIC_CODE(0x005136e0, nfs::frontend::AppendLine_5136e0);
NFS_BIND_CODE(0x00513780, nfs::frontend::Match_513780);
NFS_DIAGNOSTIC_CODE(0x00513780, nfs::frontend::Match_513780);
