#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/map/map_icon_categories.h"
#include "core/original_data/location.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/screens/pause_menu_screen.h"
#include "game/frontend/legacy/repsheeticon.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "game/net/link/reporting_runtime.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL StepListPointer_5a5540(void* self);
}  // namespace nfs::frontend
namespace nfs::sweep08 {
}  // namespace nfs::sweep08

// The 0x00510450..0x00513120 stretch: the front-end screens that hang off the
// one global at 0x0091CF90 and the small pieces they lean on.
//
// Three things recur and hold the file together. First, the message handlers:
// a vtable slot or a registered callback that compares its first (sometimes
// second) stack argument against a name hash, does one store, and answers the
// argument behind it. The hash 0x0C407210 alone appears five times here.
// Second, the UTF-16 block walker: an object with a start at +0x00, a cursor
// at +0x04 and an end at +0x08, over a run of strings separated by zeros --
// 0x00512020 opens it, 0x00512040 steps it, 0x005120D0 and 0x00512100 rewrite
// what it walks. Third, a state machine whose steps are stored as function
// pointers at 0x005496A0 and whose answer is always the content of one of the
// four words at 0x008F3254..0x008F326C.
//
// Everything the originals call that is ours already is called by name: going
// through OriginalAt would meet our own jump at the callee's first byte and
// come straight back. The declarations below are copied from the definitions
// word for word so that a signature drifting apart is a build error.

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::net {
void NFS_THISCALL LockedClear_790a60(void* self);
}  // namespace nfs::net

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
unsigned Length(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
void NFS_THISCALL Push_56e300(void* self, void* value);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x12 or 0x13, told apart by one field being one.
unsigned NFS_THISCALL Kind_510770(void* self) {
    return At<unsigned>(self, 0xe4) != 1 ? 0x13u : 0x12u;
}

// The message shape: the name hash comes first on the stack, the answer to
// pass on comes behind it, and the flag decides whether the message is taken.
unsigned NFS_THISCALL OnMessage_5108e0(void* self, unsigned key, unsigned answer) {
    return static_cast<PauseMenuScreen*>(self)->FilterNavigation(key, answer);
}

// Two sixteen-bit fields; the answer is one when either of them is set. The
// original arrives at it the long way round -- it builds the constant, tests
// it and takes the inverse of the inverse -- and the whole detour is worth
// exactly this.
unsigned NFS_THISCALL AnyWordSet_510980(void* self) {
    return At<unsigned short>(self, 0x44) != 0 ||
                   At<unsigned short>(self, 0x70) != 0
               ? 1u
               : 0u;
}

// Original cdecl entries at 0x005109B0 and 0x005109C0 answer the full row pointer.
void* Record_5109b0(unsigned index) {
    return const_cast<MapIconCategory*>(MapIconCategories::Rows()) + index;
}

void* Find_5109c0(unsigned key) {
    return const_cast<MapIconCategory*>(&MapIconCategories::FindByMask(key));
}

// One of three names, hashed: "TRACK_MAP_" with a number behind it, then
// "TRACK_MAP_UNLOCK_%d", then the bare "TRACK_MAP". The strings are the
// original's own bytes at their own addresses.
unsigned NFS_THISCALL NameHash_510ac0(void* self) {
    const unsigned first = At<unsigned>(self, 0xc);
    if (first != 0) {
        return ::nfs::CodeAt<unsigned(const char*, unsigned)>(0x0056e560u)(
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B168)), first);
    }
    const unsigned second = At<unsigned>(self, 0x18);
    if (second != 0) {
        return str::HashFormatted(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B154)),
                                  second);
    }
    return str::HashUpperUnsigned(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B148)));
}

// One value into two fields, and back out in eax.
template <unsigned First, unsigned Second>
unsigned NFS_THISCALL StorePair(void* self, unsigned value) {
    At<unsigned>(self, First) = value;
    At<unsigned>(self, Second) = value;
    return value;
}

// A byte selector into four name hashes, through a jump table at 0x005111C8.
unsigned NFS_STDCALL Hash_511190(unsigned char which) {
    switch (which) {
    case 0:
        return 0x9cce9f86u;
    case 1:
        return 0x5278c50bu;
    case 2:
        return 0x5c1b351cu;
    case 3:
        return 0x9cce64c4u;
    default:
        return 0u;
    }
}

// The same, two hashes and a chain of decrements instead of a table.
unsigned NFS_STDCALL Hash_5111e0(unsigned char which) {
    switch (which) {
    case 0:
        return 0x4ca36b89u;
    case 1:
        return 0xa9c9c8f7u;
    default:
        return 0u;
    }
}

// 00511210 preserves the native self high24 / AL boolean boundary.
unsigned NFS_THISCALL UIEATraxScreen_OptionsDidNotChange(void* self) {
    return static_cast<::nfs::frontend::UIEATraxScreen*>(self)->OptionsUnchangedWord();
}

// The write half of the same pair. The original re-reads the global after the
// move rather than keeping the pointer, and so does this.
unsigned NFS_THISCALL UIEATraxScreen_RestoreOriginals(void* self) {
    return static_cast<::nfs::frontend::UIEATraxScreen*>(self)->RestoreOriginals();
}

// Nothing while the flag stands; otherwise the part of the object at +0x2C
// goes on to 0x005A5540 by a jump.
__attribute__((naked)) void NFS_THISCALL ForwardUnless_5112b0(void* self) {
    asm volatile("movb 0x108(%ecx), %al\n\ttestb %al, %al\n\tjne 1f\n\t"
                 "addl $0x2c, %ecx\n\tjmp " NFS_ASM_CODE(5920064) "\n\t1: ret\n\t");
}

// Five arguments, and the name hash is the second of them.
void NFS_THISCALL RepSheetIcon_React(void* self, unsigned, unsigned key, unsigned,
                                   unsigned, unsigned) {
    auto* const icon = static_cast<::nfs::frontend::RepSheetIcon*>(self);
    if (key != 0x0c407210u) {
        return;
    }
    NFS_OBJ(bss_0091CA38) = icon->field_4c;
}

// Four arguments, the hash first, and a flag that has to be clear.
void NFS_THISCALL OnMessage_5116d0(void* self, unsigned key, unsigned, unsigned,
                                   unsigned) {
    if (key != 0x0c407210u) {
        return;
    }
    if (At<unsigned char>(self, 0x16) != 0) {
        return;
    }
    Global<unsigned>(NFS_AT(bss_0091CA40)) = At<unsigned>(self, 0x18);
}

// The sixteen-bit mask at the head of the object against the one passed in.
// The original spells the answer with neg/sbb/neg, which is one when anything
// survives the and.
unsigned NFS_THISCALL AnyBitSet_5118c0(void* self, unsigned mask) {
    return (At<unsigned short>(self, 0) & mask) != 0 ? 1u : 0u;
}

// The same test with the answer the other way round: sbb/inc, one when
// nothing survives.
unsigned NFS_THISCALL NoBitSet_5118d0(void* self, unsigned mask) {
    return (At<unsigned short>(self, 0) & mask) != 0 ? 0u : 1u;
}

// The object itself is remembered, or a null in its place when the flag at
// +0x17 is set. The original builds the mask -- setne, dec, and -- rather
// than branching.
void NFS_THISCALL OnMessage_5118e0(void* self, unsigned key, unsigned, unsigned,
                                   unsigned) {
    if (key != 0x0c407210u) {
        return;
    }
    NFS_OBJ(bss_0091CA44) =
        At<unsigned char>(self, 0x17) != 0 ? nullptr : self;
}


// Three constants by index -- 2.0, 3.3, 5.0 -- and one for everything else.
// The default is the only one the original builds itself, in a stack slot it
// opens with `push ecx`; the other three it reads from .rdata, and so do we.
float NFS_STDCALL Constant_511b40(int which) {
    switch (which) {
    case 1:
        return Constant(NFS_AT_INT(earlySharedFloatTwo));
    case 2:
        return Constant(NFS_AT_INT(rdata_0089B1F0));
    case 3:
        return Constant(NFS_AT_INT(earlySharedFloatFive));
    default:
        return 1.0f;
    }
}

void NFS_THISCALL OnMessage_511e20(void* self, unsigned key, unsigned, unsigned,
                                   unsigned) {
    if (key != 0x0c407210u) {
        return;
    }
    Global<unsigned>(NFS_AT(bss_0091CA50)) = At<unsigned>(self, 0x18);
}

// A sort predicate over two records: each holds a pointer at +0x08 and the
// word at +0x02 of what it points to is the key. The answer is one when the
// second key is below the first, so the order it sorts into is descending.
// Unsigned: the original takes it from the carry.
unsigned SortSMS(void* first, void* second) {
    const unsigned short left = At<unsigned short>(At<void*>(first, 8), 2);
    const unsigned short right = At<unsigned short>(At<void*>(second, 8), 2);
    return right < left ? 1u : 0u;
}

// Four hashes are answered by passing the second argument back; everything
// else goes on to the wider handler at 0x00573C00, which reads the object out
// of ecx -- the original reaches it by a jump and never touches the register.
unsigned NFS_THISCALL OnMessage_511e70(void* self, unsigned key,
                                       unsigned answer) {
    if (key == 0x9120409eu || key == 0xb5971bf1u || key == 0x48122792u ||
        key == 0x4ac5e165u) {
        return answer;
    }
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(0x00573c00u)(self, key, answer);
}

// An offset at +0x08 turned into an address inside the object, or nothing
// when the offset is zero.
void* NFS_THISCALL OffsetOrNull_511ec0(void* self) {
    const unsigned offset = At<unsigned>(self, 8);
    if (offset == 0) {
        return nullptr;
    }
    return Ptr(self, offset);
}

// Three of the four bytes of state cleared, and the fourth left alone.
void Reset_5124e0() {
    ::nfs::frontend::ActiveInGameDialogSlot() = nullptr;
    NFS_OBJ(bss_0091CA64) = 0;
    NFS_OBJ(bss_0091CA5C) = 0;
}

// The same and the fourth as well.
void Reset_512500() {
    ::nfs::frontend::ActiveInGameDialogSlot() = nullptr;
    NFS_OBJ(bss_0091CA64) = 0;
    NFS_OBJ(bss_0091CA5C) = 0;
    NFS_OBJ(bss_0091CA65, .field_00) = 0;
}

// All ones into the word at +0x04 and nine of the ten bytes behind it cleared
// -- the byte at +0x0B is not among them, and the two at +0x0E and +0x0F are
// written in that order backwards.
void NFS_THISCALL Clear_5126d0(void* self) {
    At<unsigned>(self, 0x4) = 0xffffffffu;
    At<unsigned char>(self, 0x8) = 0;
    At<unsigned char>(self, 0x9) = 0;
    At<unsigned char>(self, 0xa) = 0;
    At<unsigned char>(self, 0xc) = 0;
    At<unsigned char>(self, 0xd) = 0;
    At<unsigned char>(self, 0xf) = 0;
    At<unsigned char>(self, 0xe) = 0;
    At<unsigned char>(self, 0x10) = 0;
    At<unsigned char>(self, 0x11) = 0;
}

// Steps of the state machine whose table 0x005496A0 builds. Each answers with
// the content of one of the four words at 0x008F3254..0x008F326C -- the next
// state -- and some of them leave a mark on the object on the way out.
unsigned NFS_THISCALL Step_512800(void* self) {
    if (At<unsigned>(self, 0x4) == 0) {
        At<unsigned char>(self, 0xa) = 1;
    }
    return Global<unsigned>(NFS_AT(data_008F3254));
}

unsigned NFS_THISCALL Step_512820(void* self) {
    if (At<unsigned char>(self, 0xb) != 0) {
        At<unsigned char>(self, 0xb) = 0;
        return Global<unsigned>(NFS_AT(data_008F326C));
    }
    return Global<unsigned>(NFS_AT(data_008F3254));
}

unsigned NFS_THISCALL Step_512850(void* self) {
    if (At<unsigned char>(self, 0xa) == 0 && At<unsigned char>(self, 0x9) != 0) {
        return Global<unsigned>(NFS_AT(data_008F326C));
    }
    At<unsigned char>(self, 0xb) = 1;
    return Global<unsigned>(NFS_AT(data_008F3260));
}

// The two that only clear the byte at +0x0F differ in nothing but the word
// they answer with.
template <auto Next>
unsigned NFS_THISCALL ClearThenStep(void* self) {
    At<unsigned char>(self, 0xf) = 0;
    return Global<unsigned>(Next.Address());
}

// A name of at least seven and at most fifty characters, with exactly one '@'
// in it and a '.' somewhere behind that '@', neither of them first or last,
// and not next to each other. The positions are kept as signed bytes with all
// ones for "not seen", which is why the comparisons between them are signed.
//
// The original asks for the length again on every turn of the loop. It cannot
// change under it -- nothing here writes to the text -- so it is asked once.
bool CheckAtAndDot_512ae0(const char* text) {
    const int length = static_cast<int>(str::Length(text));
    if (length < 7) {
        return false;
    }
    if (length > 0x32) {
        return false;
    }

    int at = -1;
    int dot = -1;
    for (int index = 0; index < length; ++index) {
        const char character = text[index];
        if (character == '@') {
            if (at != -1) {
                return false;
            }
            at = index;
            if (index == 0 || index == length - 1) {
                return false;
            }
        } else if (character == '.') {
            dot = index;
            if (index == 0 || index == length - 1) {
                return false;
            }
        }
    }

    if (dot < at) {
        return false;
    }
    if (dot == at + 1) {
        return false;
    }
    if (at == -1 || dot == -1) {
        return false;
    }
    return true;
}

// A number bucketed in fives up to fifty. The original tests each range from
// both ends and shares the upper test with the lower one of the next range,
// which is what leaves a negative number falling all the way to the last
// bucket rather than the first.
int Bucket_512e40(const int* value) {
    const int level = *value;
    if (level >= 0 && level < 5) {
        return 0;
    }
    if (level >= 5 && level < 10) {
        return 1;
    }
    if (level >= 10 && level < 15) {
        return 2;
    }
    if (level >= 15 && level < 20) {
        return 3;
    }
    if (level >= 20 && level < 25) {
        return 4;
    }
    if (level >= 25 && level < 50) {
        return 5;
    }
    return 6;
}

// Another registered handler. The word at +0x0C of the record is a four
// character code -- 'dnfn' and 'nioj' as they lie in memory -- and those two,
// or nothing at all, clear the object 0x0079F090 hands out. Either way a two
// goes onto the list at +0x134 of the global.
void HandleMessage_512eb0(void* record) {
    const unsigned code = At<unsigned>(record, 0xc);
    if (code == 0 || code == 0x6e666e64u || code == 0x6a6f696eu) {
        net::LockedClear_790a60(net::ReportingRuntime::Global());
    }
    frontend::Push_56e300(Ptr(NFS_OBJ(bss_0091CF90, .field_00), 0x134),
                          reinterpret_cast<void*>(2));
}

// The same family again, and the shortest of them: on code two one byte deep
// inside the third argument is set.
void OnSelect_513100(unsigned code, void*, void* target) {
    if (code != 2) {
        return;
    }
    At<unsigned char>(target, 0x1aa) = 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00510770, nfs::frontend::Kind_510770);
NFS_DIAGNOSTIC_CODE(0x00510770, nfs::frontend::Kind_510770);
NFS_BIND_CODE(0x005108e0, nfs::frontend::OnMessage_5108e0);
NFS_DIAGNOSTIC_CODE(0x005108e0, nfs::frontend::OnMessage_5108e0);
NFS_BIND_CODE(0x00510980, nfs::frontend::AnyWordSet_510980);
NFS_DIAGNOSTIC_CODE(0x00510980, nfs::frontend::AnyWordSet_510980);
NFS_BIND_CODE(0x005109b0, nfs::frontend::Record_5109b0);
NFS_DIAGNOSTIC_CODE(0x005109b0, nfs::frontend::Record_5109b0);
NFS_BIND_CODE(0x005109c0, nfs::frontend::Find_5109c0);
NFS_DIAGNOSTIC_CODE(0x005109c0, nfs::frontend::Find_5109c0);
NFS_BIND_CODE(0x00510ac0, nfs::frontend::NameHash_510ac0);
NFS_DIAGNOSTIC_CODE(0x00510ac0, nfs::frontend::NameHash_510ac0);
NFS_BIND_CODE(0x00510ea0, nfs::frontend::StorePair<0x40, 0x6c>);
NFS_DIAGNOSTIC_CODE(0x00510ea0, nfs::frontend::StorePair<0x40, 0x6c>);
NFS_BIND_CODE(0x00510eb0, nfs::frontend::StorePair<0x98, 0xc4>);
NFS_DIAGNOSTIC_CODE(0x00510eb0, nfs::frontend::StorePair<0x98, 0xc4>);
NFS_BIND_CODE(0x00511190, nfs::frontend::Hash_511190);
NFS_DIAGNOSTIC_CODE(0x00511190, nfs::frontend::Hash_511190);
NFS_BIND_CODE(0x005111e0, nfs::frontend::Hash_5111e0);
NFS_DIAGNOSTIC_CODE(0x005111e0, nfs::frontend::Hash_5111e0);
NFS_BIND_CODE(0x00511210, nfs::frontend::UIEATraxScreen_OptionsDidNotChange);
NFS_DIAGNOSTIC_CODE(0x00511210, nfs::frontend::UIEATraxScreen_OptionsDidNotChange);
NFS_BIND_CODE(0x00511260, nfs::frontend::UIEATraxScreen_RestoreOriginals);
NFS_DIAGNOSTIC_CODE(0x00511260, nfs::frontend::UIEATraxScreen_RestoreOriginals);
NFS_BIND_CODE(0x005112b0, nfs::frontend::ForwardUnless_5112b0);
NFS_DIAGNOSTIC_CODE(0x005112b0, nfs::frontend::ForwardUnless_5112b0);
NFS_BIND_CODE(0x00511520, nfs::frontend::RepSheetIcon_React);
NFS_DIAGNOSTIC_CODE(0x00511520, nfs::frontend::RepSheetIcon_React);
NFS_BIND_CODE(0x005116d0, nfs::frontend::OnMessage_5116d0);
NFS_DIAGNOSTIC_CODE(0x005116d0, nfs::frontend::OnMessage_5116d0);
NFS_BIND_CODE(0x005118c0, nfs::frontend::AnyBitSet_5118c0);
NFS_DIAGNOSTIC_CODE(0x005118c0, nfs::frontend::AnyBitSet_5118c0);
NFS_BIND_CODE(0x005118d0, nfs::frontend::NoBitSet_5118d0);
NFS_DIAGNOSTIC_CODE(0x005118d0, nfs::frontend::NoBitSet_5118d0);
NFS_BIND_CODE(0x005118e0, nfs::frontend::OnMessage_5118e0);
NFS_DIAGNOSTIC_CODE(0x005118e0, nfs::frontend::OnMessage_5118e0);
NFS_BIND_CODE(0x00511b40, nfs::frontend::Constant_511b40);
NFS_DIAGNOSTIC_CODE(0x00511b40, nfs::frontend::Constant_511b40);
NFS_BIND_CODE(0x00511e20, nfs::frontend::OnMessage_511e20);
NFS_DIAGNOSTIC_CODE(0x00511e20, nfs::frontend::OnMessage_511e20);
NFS_BIND_CODE(0x00511e40, nfs::frontend::SortSMS);
NFS_DIAGNOSTIC_CODE(0x00511e40, nfs::frontend::SortSMS);
NFS_BIND_CODE(0x00511e70, nfs::frontend::OnMessage_511e70);
NFS_DIAGNOSTIC_CODE(0x00511e70, nfs::frontend::OnMessage_511e70);
NFS_BIND_CODE(0x00511ec0, nfs::frontend::OffsetOrNull_511ec0);
NFS_DIAGNOSTIC_CODE(0x00511ec0, nfs::frontend::OffsetOrNull_511ec0);
NFS_BIND_CODE(0x005124e0, nfs::frontend::Reset_5124e0);
NFS_DIAGNOSTIC_CODE(0x005124e0, nfs::frontend::Reset_5124e0);
NFS_BIND_CODE(0x00512500, nfs::frontend::Reset_512500);
NFS_DIAGNOSTIC_CODE(0x00512500, nfs::frontend::Reset_512500);
NFS_BIND_CODE(0x005126d0, nfs::frontend::Clear_5126d0);
NFS_DIAGNOSTIC_CODE(0x005126d0, nfs::frontend::Clear_5126d0);
NFS_BIND_CODE(0x00512800, nfs::frontend::Step_512800);
NFS_DIAGNOSTIC_CODE(0x00512800, nfs::frontend::Step_512800);
NFS_BIND_CODE(0x00512820, nfs::frontend::Step_512820);
NFS_DIAGNOSTIC_CODE(0x00512820, nfs::frontend::Step_512820);
NFS_BIND_CODE(0x00512850, nfs::frontend::Step_512850);
NFS_DIAGNOSTIC_CODE(0x00512850, nfs::frontend::Step_512850);
NFS_BIND_CODE(0x00512880, nfs::frontend::ClearThenStep<NFS_COPY_LOCATION(data_008F3254)>);
NFS_DIAGNOSTIC_CODE(0x00512880, nfs::frontend::ClearThenStep<NFS_COPY_LOCATION(data_008F3254)>);
NFS_BIND_CODE(0x005129b0, nfs::frontend::ClearThenStep<NFS_COPY_LOCATION(data_008F325C)>);
NFS_DIAGNOSTIC_CODE(0x005129b0, nfs::frontend::ClearThenStep<NFS_COPY_LOCATION(data_008F325C)>);
NFS_BIND_CODE(0x00512ae0, nfs::frontend::CheckAtAndDot_512ae0);
NFS_DIAGNOSTIC_CODE(0x00512ae0, nfs::frontend::CheckAtAndDot_512ae0);
NFS_BIND_CODE(0x00512e40, nfs::frontend::Bucket_512e40);
NFS_DIAGNOSTIC_CODE(0x00512e40, nfs::frontend::Bucket_512e40);
NFS_BIND_CODE(0x00512eb0, nfs::frontend::HandleMessage_512eb0);
NFS_DIAGNOSTIC_CODE(0x00512eb0, nfs::frontend::HandleMessage_512eb0);
NFS_BIND_CODE(0x00513100, nfs::frontend::OnSelect_513100);
NFS_DIAGNOSTIC_CODE(0x00513100, nfs::frontend::OnSelect_513100);
