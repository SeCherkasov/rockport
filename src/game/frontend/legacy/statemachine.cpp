#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/language/language_services.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/race/parameters/race_parameters.h"
#include "game/memory/byte_memory.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/preserve.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/legacy/objectvisibilitysetter.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend
namespace nfs::net {
void DropCallback_837090(void* stream);
}  // namespace nfs::net
namespace nfs::race {
}  // namespace nfs::race



// The leaves of the front-end state machine that lives between 0x00513120 and
// 0x00516060: the small setters a screen calls when it is told a value has
// changed, the four tables it searches by key, the record builder every screen
// copies out of, and the two constructors that stand between them.
//
// Most of what is reached from here is ours already and is called by name; the
// declarations below are the definitions', copied word for word, so that a
// signature drifting apart is a build error rather than a wrong call. Where
// the game's own code is still on the far side, the address is used instead.
//
// Four addresses in the run are searched tables, and every one of them is a
// literal base the original names exactly once. At -O3 GCC unrolls the walk
// and folds one absolute address into every step, which is what
// core/opaque.h is here to stop: the barrier goes on the base and on the end
// before the loop, never inside it.

namespace nfs::math {
void QuaternionFromRows(void* result, const void* rows);
float SineOfRadians(float radians);
}  // namespace nfs::math

namespace nfs::frontend {
}  // namespace nfs::frontend

// The retained 78C760 specialization looks up a record by index.
namespace nfs::shape10 {
template <unsigned Field, auto State, unsigned Target>
unsigned NFS_THISCALL AskIfLevelHighEnough(void* self, void* a);
}  // namespace nfs::shape10

namespace nfs::str {
char* Copy(char* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void NFS_THISCALL Reset_642d70(void* self);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::message {
}  // namespace nfs::message

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The publisher behind 0x00598970: seven words, all of them on the stack, and
// the answer is the handle the caller keeps.
using Post598970 = void*(void*, const void*, unsigned, unsigned, unsigned,
                         unsigned, const char*);

// The same for 0x00598A30, which carries six.
using Post598a30 = void*(void*, const char*, unsigned, unsigned, unsigned,
                         const char*);

}  // namespace

// A callback the screen registers at 0x00536256. The twelfth word of the first
// record becomes the 0x25C word of the second and the byte beside it says the
// slot now holds something. The original leaves the second record in eax and
// every call site is indirect, so the answer is passed on rather than dropped.
void* Store_513120(void* source, void* target) {
    At<unsigned>(target, 0x25c) = At<unsigned>(source, 0xc);
    At<unsigned char>(target, 0x260) = 1;
    return target;
}

// Four words into a row of the object and the byte that marks the row filled.
// The byte goes last, as in the original: a reader that sees it set must find
// the four words already there.
void NFS_THISCALL StoreQuad_513140(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth) {
    auto* const obj = static_cast<OptionScrollScreen*>(self);
    obj->field_1b4 = first;
    obj->field_1b8 = second;
    obj->field_1bc = third;
    obj->field_1c0 = fourth;
    At<unsigned char>(self, 0x1b0) = 1;
}

// The step table at [0x008F32C0, 0x008F32F0) is four records of twelve bytes
// whose first word is a ceiling. The first record whose ceiling the level does
// not exceed is the answer; past the last one the end itself is, and the
// caller reads the two words behind it from there.
//
// MSVC handed the level over in edx and nothing at all in eax, so the first
// argument is a placeholder that names the register and is never read.
void* NFS_REGPARM3 StepForLevel_513250(unsigned /*unused*/, int level) {
    unsigned char* entry = ::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(data_008F32BC, 0x4));
    unsigned char* const end = ::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(data_008F32BC, 0x34));
    while (entry != end) {
        if (level <= *reinterpret_cast<const int*>(entry)) {
            return entry;
        }
        entry += 0xc;
    }
    return end;
}

// Four keys at 0x0089A498, answered by position; -1 for a key that is not one
// of them.
int NFS_STDCALL IndexOfKey_513430Body(unsigned key) {
    const unsigned* const table = ::nfs::OpaqueAt<unsigned>(NFS_AT_INT(rdata_0089A498));
    int index = 0;
    while (table[index] != key) {
        ++index;
        if (index >= 4) {
            return -1;
        }
    }
    return index;
}

// The thunk. The original writes eax and ecx and never touches edx, and
// 0x0055d360 knows it: after the call at 0x0055da1a it compares edx with the
// answer. GCC takes edx for a temporary. See core/preserve.h.
NFS_KEEP_EDX_STDCALL_R(1, int, IndexOfKey_513430, (unsigned),
                       IndexOfKey_513430Body)

// 0x00513140 again, one row further along the same object.
void NFS_THISCALL StoreQuad_513470(void* self, unsigned first, unsigned second,
                                   unsigned third, unsigned fourth) {
    At<unsigned>(self, 0x11b0) = first;
    At<unsigned>(self, 0x11b4) = second;
    At<unsigned>(self, 0x11b8) = third;
    At<unsigned>(self, 0x11bc) = fourth;
    At<unsigned char>(self, 0x11ac) = 1;
}

// The flag is raised when the word is zero, not when it holds something.
unsigned NoteIfEmpty_513560(unsigned value) {
    if (value == 0) {
        NFS_OBJ(bss_0091CA84) = 1;
    }
    return value;
}

// Another registered callback, this one at 0x00538152. The first word of the
// call is not read at all; the second names the record whose byte is raised.
void* Mark_5135d0(void* /*unused*/, void* target) {
    At<unsigned char>(target, 0x11a1) = 1;
    return target;
}

// The same mark, from a call that carries one word more ahead of it.
void* Mark_513640(void* /*unused*/, void* /*also unused*/, void* target) {
    At<unsigned char>(target, 0x11a1) = 1;
    return target;
}

// Screen settings copied into the global state block. The block is read out of
// 0x0091CF90 before every store, not once at the top: the call in the middle
// is free to move it, and the original re-reads it seven times for that
// reason.
void NFS_THISCALL ApplySettings_513980(void* self) {
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x168) =
        At<unsigned>(At<void*>(self, 0x100), 0xc);

    unsigned char* const row =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;
    At<unsigned>(row, 0x58) =
        static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(At<void*>(self, 0x110), 0x8))->EventHash());

    void* const state = NFS_OBJ(bss_0091CF90, .field_00);
    if (At<unsigned char>(state, 0x141) != 0 &&
        At<int>(At<void*>(self, 0x100), 0xc) == 1) {
        At<unsigned char>(state, 0x190) = 3;
    } else {
        At<unsigned char>(state, 0x190) = At<unsigned char>(self, 0x114);
    }

    At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x138) =
        At<unsigned char>(self, 0x118);
    At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x142) =
        At<unsigned char>(self, 0x11c);
    At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x15f) =
        At<unsigned char>(self, 0x11d);
    At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x143) =
        At<unsigned char>(self, 0x11e);
}

// Twelve keys at 0x0089A4D0. The slot is cleared before the search, so a miss
// leaves a zero there and not what the caller had.
bool NFS_STDCALL FindKey_513a30(unsigned key, int* index) {
    *index = 0;
    const unsigned* const table = ::nfs::OpaqueAt<unsigned>(NFS_AT_INT(rdata_0089A4D0));
    int found = 0;
    while (table[found] != key) {
        ++found;
        if (found >= 0xc) {
            return false;
        }
    }
    *index = found;
    return true;
}

// Slot three of the screen's table: the three counters go back to their
// starting numbers, and the fourth is two unless bit six of the state word is
// up, in which case it is one. The original spells that out with neg/sbb.
void NFS_THISCALL ResetCounters_513a60(void* /*self*/) {
    const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
    NFS_OBJ(bss_0091CBE0, .field_04_bits) = 0xb;
    NFS_OBJ(bss_0091CBE0, .field_0C_bits) = 2;
    NFS_OBJ(bss_0091CBE0, .field_10_bits) = 2;
    NFS_OBJ(bss_0091CBE0, .field_08_bits) = ((flags >> 6) & 1u) != 0 ? 1u : 2u;
}

namespace {

// The record of 0x27C bytes 0x00513BC0 builds. It fills a buffer of our own
// and answers with it; the answer is then copied into the slot the caller
// named, and the caller copies the same 0x27C bytes out of that slot again --
// which is why the slot, and not the buffer, is what comes back.
//
// The copy is spelled as a call rather than as a loop on purpose: at -O3 a
// loop of this length becomes memcpy, and the original makes no call there.
template <bool ByKey>
void* BuildRecord(void* out, void* subject) {
    unsigned char buffer[0x27c];
    void* const holder = ::nfs::frontend::SingletonAt9b4c08();
    unsigned recordWord;
    if constexpr (ByKey) {
        recordWord = reinterpret_cast<unsigned>(
            ::nfs::net::SessionRecordLookup::FindByKey(holder, subject));
    } else {
        recordWord = ::nfs::shape10::AskIfLevelHighEnough<
            0xf8u, NFS_COPY_LOCATION(bss_0091CF90), 0x8376d0u>(
            holder, subject);
    }
    void* const filled =
        ::nfs::CodeAt<void*(void*, unsigned)>(0x00513bc0u)(buffer, recordWord);
    ::nfs::memory::Copy(out, filled, 0x27c);
    return out;
}

}  // namespace

// Plain ret: the two words are the caller's to take back.
void* Record_513db0(void* out, void* subject) {
    return BuildRecord<true>(out, subject);
}

// The one question a screen may refuse: under that key a counter at 0x104 that
// has not got above zero answers -1, and everything else gets the number the
// caller offered back.
int NFS_THISCALL AnswerOrRefuse_513e00(void* self, unsigned question,
                                       int offered) {
    if (question == 0x7b6b89d7u && At<int>(self, 0x104) <= 0) {
        return -1;
    }
    return offered;
}

void* NFS_STDCALL Record_513e30(void* out, void* subject) {
    return BuildRecord<false>(out, subject);
}

void* NFS_STDCALL Record_513e80(void* out, void* subject) {
    return BuildRecord<true>(out, subject);
}


// The key names a line of text, the line is formatted with the one value the
// caller passes, and the result is posted. The handle the post answers with is
// the object's own 0x2C slot.
void NFS_THISCALL PostFormatted_5141e0(void* self, unsigned key, void* value) {
    char text[0x100];
    ::nfs::str::Format(
        text, reinterpret_cast<const char*>(::nfs::frontend::FindOrFallback(key)),
        value);
    At<void*>(self, 0x2c) = ::nfs::CodeAt<Post598970>(0x00598970u)(
        At<void*>(self, 0x10), reinterpret_cast<const void*>(NFS_AT_INT(sharedZeroSentinel)), 1u,
        0x1a294dadu, 0xca4cb0ddu, 0xca4cb0ddu, text);
}

void* NFS_STDCALL Record_514350(void* out, void* subject) {
    return BuildRecord<false>(out, subject);
}

// 0x005141E0 under a different word and one argument fewer.
void NFS_THISCALL PostAnimating_514460(void* self, unsigned key, void* value) {
    char text[0x100];
    ::nfs::str::Format(
        text, reinterpret_cast<const char*>(::nfs::frontend::FindOrFallback(key)),
        value);
    At<void*>(self, 0x2c) = ::nfs::CodeAt<Post598a30>(0x00598a30u)(
        At<void*>(self, 0x10), reinterpret_cast<const char*>(NFS_AT_INT(animatingFlagName)), 0u,
        0x1a294dadu, 0xca4cb0ddu, text);
}

// The posted handle is let go and the slot cleared. The rest happens only when
// the caller asks for it and only while the singleton is in state one with
// something in its 0xF8 slot; the singleton is asked for three times over,
// as the original asks.
void NFS_THISCALL ReleaseThenStop_5144c0(void* self, unsigned char stop) {
    void* const handle = At<void*>(self, 0x2c);
    if (handle != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(handle);
        At<void*>(self, 0x2c) = nullptr;
    }
    if (stop == 0) {
        return;
    }
    if (At<int>(::nfs::frontend::SingletonAt9b4c08(), 0xfc) != 1) {
        return;
    }
    if (At<void*>(::nfs::frontend::SingletonAt9b4c08(), 0xf8) == nullptr) {
        return;
    }
    ::nfs::Named<void(void*)>(&::nfs::net::DropCallback_837090)(
        At<void*>(::nfs::frontend::SingletonAt9b4c08(), 0xf8));
}

// The grid at [0x0089A508, 0x0089A610) is eleven rows of six words. Both
// answers are cleared first, and a hit gives the column and the row it stood
// in.
bool NFS_STDCALL FindInGrid_514530(unsigned value, int* column, int* row) {
    *column = 0;
    *row = 0;
    unsigned char* line = ::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(rdata_0089A4D0, 0x38));
    unsigned char* const end = ::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(rdata_0089A4D0, 0x140));
    int down = 0;
    while (line != end) {
        for (int across = 0; across < 6; ++across) {
            if (*reinterpret_cast<const unsigned*>(line + across * 4) ==
                value) {
                *column = across;
                *row = down;
                return true;
            }
        }
        line += 0x18;
        ++down;
    }
    return false;
}

// Index four names the slot at +0x00, not the fifth slot, and -1 names none at
// all: the original dereferences [self] on the equal side and returns on the
// other. A slot that still has work is left alone.
void NFS_THISCALL StartSlot_514a70(void* self, unsigned index,
                                   unsigned char also_reset) {
    void* slot;
    if (index == 4u) {
        slot = At<void*>(self, 0x0);
    } else if (index == 0xffffffffu) {
        return;
    } else {
        slot = At<void*>(self, index * 4u);
    }
    if (static_cast<unsigned char>(reinterpret_cast<const ::nfs::message::ActionQueue*>(slot)->IsEnabled()) != 0) {
        return;
    }
    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned)>(0x00644060u)(slot, 1u);
    if (also_reset == 0) {
        return;
    }
    reinterpret_cast<::nfs::message::ActionQueue*>(slot)->Reset();
}

// Index four again, and one byte of the slot it names.
void NFS_THISCALL SetSlotByte_514b20(void* self, unsigned index,
                                     unsigned char value) {
    void* const slot =
        (index == 4u) ? At<void*>(self, 0x0) : At<void*>(self, index * 4u);
    At<unsigned char>(slot, 0x281) = value;
}

// Only index zero is a slot here: the original refuses anything below zero and
// anything from one up. The slot answers true when its byte is set and its
// signed counter has not gone negative.
bool NFS_THISCALL SlotReady_514b50(void* self, int index) {
    if (index < 0 || index >= 1) {
        return false;
    }
    void* const slot = At<void*>(self, static_cast<unsigned>(index) * 4u);
    if (At<unsigned char>(slot, 0x281) == 0) {
        return false;
    }
    return At<int>(slot, 0x268) >= 0;
}

// A constructor: the table at 0x0089B380 and the byte that says which kind.
void* NFS_THISCALL Construct_514c40(void* self, unsigned char kind) {
    At<unsigned>(self, 0x0) = NFS_AT_INT(objectVisibilitySetterTable);
    static_cast<ObjectVisibilitySetter*>(self)->field_4 = kind;
    return self;
}

// A turn about one axis, published as a quaternion. The angle arrives in the
// unit the constant at 0x0089551C converts from; the constant at 0x00891654 is
// the quarter turn that makes the sine of the shifted angle the cosine of the
// plain one, which is how the original gets both out of one function.
//
// The rows are assigned one by one rather than through an initialiser: at -O3
// an initialiser of this size becomes memset, and the original calls nothing.
void PublishTurn_514e20(void* self, float angle) {
    if (self == nullptr) {
        return;
    }
    const float radians = angle * NFS_OBJ(degreeConversionAndChannel, .radiansPerDegree);

    float storage[16];
    float* const rows = ::nfs::Opaque(storage);
    rows[0x0] = 1.0f;
    rows[0x1] = 0.0f;
    rows[0x2] = 0.0f;
    rows[0x3] = 0.0f;
    rows[0x4] = 0.0f;
    rows[0x5] = 1.0f;
    rows[0x6] = 0.0f;
    rows[0x7] = 0.0f;
    rows[0x8] = 0.0f;
    rows[0x9] = 0.0f;
    rows[0xa] = 1.0f;
    rows[0xb] = 0.0f;
    rows[0xc] = 0.0f;
    rows[0xd] = 0.0f;
    rows[0xe] = 0.0f;
    rows[0xf] = 1.0f;

    const float across = ::nfs::math::SineOfRadians(
        radians + NFS_OBJ(sharedHalfPi));
    rows[0x5] = across;
    rows[0x0] = across;
    const float along = ::nfs::math::SineOfRadians(radians);
    rows[0x1] = along;
    rows[0x4] = -along;

    float turn[4];
    ::nfs::math::QuaternionFromRows(turn, rows);

    float published[4];
    published[0] = turn[0];
    published[1] = turn[1];
    published[2] = turn[2];
    published[3] = turn[3];
    static_cast<::nfs::frontend::FEObject*>(self)->PublishQuaternion(published, 0);
}

// Three words of a vector into the record the owner holds, and the bit that
// says the record changed. The words are moved as words, not as floats: the
// original moves them through a general register and never touches the stack
// of the coprocessor.
void CopyVector_514f40(void* owner, const unsigned* source) {
    if (owner == nullptr) {
        return;
    }
    unsigned char* const target =
        static_cast<unsigned char*>(At<void*>(owner, 0x2c)) + 0x84;
    At<unsigned>(target, 0x0) = source[0];
    At<unsigned>(target, 0x4) = source[1];
    At<unsigned>(target, 0x8) = source[2];
    At<unsigned>(owner, 0x1c) |= 0x400000u;
}

// The same three words, this time as three arguments -- and the first of them
// is the one that goes last. The original reads [esp+0xc] and [esp+0x10]
// before it reads [esp+0x8], and stores them in that order.
void StoreVector_514f70(void* owner, unsigned third, unsigned first,
                        unsigned second) {
    if (owner == nullptr) {
        return;
    }
    void* const target = At<void*>(owner, 0x2c);
    At<unsigned>(target, 0x84) = first;
    At<unsigned>(target, 0x88) = second;
    At<unsigned>(target, 0x8c) = third;
    At<unsigned>(owner, 0x1c) |= 0x400000u;
}

void* Field24_515b80(void* record) {
    if (record == nullptr) {
        return nullptr;
    }
    return At<void*>(record, 0x24);
}

// The word at +0x08 is a distance from the record, not an address: zero means
// nothing is there, and the original answers with that same zero.
void* Follow_516050(void* record) {
    const unsigned delta = At<unsigned>(record, 0x8);
    if (delta == 0) {
        return nullptr;
    }
    return static_cast<unsigned char*>(record) + delta;
}

// A constructor. The byte at +0x15 is not a field of its own: it says whether
// the word at 0x008F86F8 held anything at the moment the object was made.
void* NFS_THISCALL Construct_516060(void* self) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x4) = 0xa0000;
    At<unsigned char>(self, 0x14) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned char>(self, 0x18) = 0;
    At<unsigned char>(self, 0x15) = Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0 ? 1 : 0;
    At<unsigned char>(self, 0x16) = 0;
    At<unsigned char>(self, 0x17) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00513120, nfs::frontend::Store_513120);
NFS_DIAGNOSTIC_CODE(0x00513120, nfs::frontend::Store_513120);
NFS_BIND_CODE(0x00513140, nfs::frontend::StoreQuad_513140);
NFS_DIAGNOSTIC_CODE(0x00513140, nfs::frontend::StoreQuad_513140);
NFS_BIND_CODE(0x00513250, nfs::frontend::StepForLevel_513250);
NFS_DIAGNOSTIC_CODE(0x00513250, nfs::frontend::StepForLevel_513250);
NFS_BIND_CODE(0x00513430, nfs::frontend::IndexOfKey_513430);
NFS_DIAGNOSTIC_CODE(0x00513430, nfs::frontend::IndexOfKey_513430);
NFS_BIND_CODE(0x00513470, nfs::frontend::StoreQuad_513470);
NFS_DIAGNOSTIC_CODE(0x00513470, nfs::frontend::StoreQuad_513470);
NFS_BIND_CODE(0x00513560, nfs::frontend::NoteIfEmpty_513560);
NFS_DIAGNOSTIC_CODE(0x00513560, nfs::frontend::NoteIfEmpty_513560);
NFS_BIND_CODE(0x005135d0, nfs::frontend::Mark_5135d0);
NFS_DIAGNOSTIC_CODE(0x005135d0, nfs::frontend::Mark_5135d0);
NFS_BIND_CODE(0x00513640, nfs::frontend::Mark_513640);
NFS_DIAGNOSTIC_CODE(0x00513640, nfs::frontend::Mark_513640);
NFS_BIND_CODE(0x00513980, nfs::frontend::ApplySettings_513980);
NFS_DIAGNOSTIC_CODE(0x00513980, nfs::frontend::ApplySettings_513980);
NFS_BIND_CODE(0x00513a30, nfs::frontend::FindKey_513a30);
NFS_DIAGNOSTIC_CODE(0x00513a30, nfs::frontend::FindKey_513a30);
NFS_BIND_CODE(0x00513a60, nfs::frontend::ResetCounters_513a60);
NFS_DIAGNOSTIC_CODE(0x00513a60, nfs::frontend::ResetCounters_513a60);
NFS_BIND_CODE(0x00513db0, nfs::frontend::Record_513db0);
NFS_DIAGNOSTIC_CODE(0x00513db0, nfs::frontend::Record_513db0);
NFS_BIND_CODE(0x00513e00, nfs::frontend::AnswerOrRefuse_513e00);
NFS_DIAGNOSTIC_CODE(0x00513e00, nfs::frontend::AnswerOrRefuse_513e00);
NFS_BIND_CODE(0x00513e30, nfs::frontend::Record_513e30);
NFS_DIAGNOSTIC_CODE(0x00513e30, nfs::frontend::Record_513e30);
NFS_BIND_CODE(0x00513e80, nfs::frontend::Record_513e80);
NFS_DIAGNOSTIC_CODE(0x00513e80, nfs::frontend::Record_513e80);
NFS_BIND_CODE(0x005141e0, nfs::frontend::PostFormatted_5141e0);
NFS_DIAGNOSTIC_CODE(0x005141e0, nfs::frontend::PostFormatted_5141e0);
NFS_BIND_CODE(0x00514350, nfs::frontend::Record_514350);
NFS_DIAGNOSTIC_CODE(0x00514350, nfs::frontend::Record_514350);
NFS_BIND_CODE(0x00514460, nfs::frontend::PostAnimating_514460);
NFS_DIAGNOSTIC_CODE(0x00514460, nfs::frontend::PostAnimating_514460);
NFS_BIND_CODE(0x005144c0, nfs::frontend::ReleaseThenStop_5144c0);
NFS_DIAGNOSTIC_CODE(0x005144c0, nfs::frontend::ReleaseThenStop_5144c0);
NFS_BIND_CODE(0x00514530, nfs::frontend::FindInGrid_514530);
NFS_DIAGNOSTIC_CODE(0x00514530, nfs::frontend::FindInGrid_514530);
NFS_BIND_CODE(0x00514a70, nfs::frontend::StartSlot_514a70);
NFS_DIAGNOSTIC_CODE(0x00514a70, nfs::frontend::StartSlot_514a70);
NFS_BIND_CODE(0x00514b20, nfs::frontend::SetSlotByte_514b20);
NFS_DIAGNOSTIC_CODE(0x00514b20, nfs::frontend::SetSlotByte_514b20);
NFS_BIND_CODE(0x00514b50, nfs::frontend::SlotReady_514b50);
NFS_DIAGNOSTIC_CODE(0x00514b50, nfs::frontend::SlotReady_514b50);
NFS_BIND_CODE(0x00514c40, nfs::frontend::Construct_514c40);
NFS_DIAGNOSTIC_CODE(0x00514c40, nfs::frontend::Construct_514c40);
NFS_BIND_CODE(0x00514e20, nfs::frontend::PublishTurn_514e20);
NFS_DIAGNOSTIC_CODE(0x00514e20, nfs::frontend::PublishTurn_514e20);
NFS_BIND_CODE(0x00514f40, nfs::frontend::CopyVector_514f40);
NFS_DIAGNOSTIC_CODE(0x00514f40, nfs::frontend::CopyVector_514f40);
NFS_BIND_CODE(0x00514f70, nfs::frontend::StoreVector_514f70);
NFS_DIAGNOSTIC_CODE(0x00514f70, nfs::frontend::StoreVector_514f70);
NFS_BIND_CODE(0x00515b80, nfs::frontend::Field24_515b80);
NFS_DIAGNOSTIC_CODE(0x00515b80, nfs::frontend::Field24_515b80);
NFS_BIND_CODE(0x00516050, nfs::frontend::Follow_516050);
NFS_DIAGNOSTIC_CODE(0x00516050, nfs::frontend::Follow_516050);
NFS_BIND_CODE(0x00516060, nfs::frontend::Construct_516060);
NFS_DIAGNOSTIC_CODE(0x00516060, nfs::frontend::Construct_516060);
