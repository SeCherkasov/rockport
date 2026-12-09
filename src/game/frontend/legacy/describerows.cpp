#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/widgets/festring.h"
#include "core/hook.h"
#include "game/frontend/legacy/class_008b751c.h"
#include "core/original.h"
#include "game/frontend/garage/feshoppingcartitem.h"
#include "game/frontend/legacy/genericresult.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09
namespace nfs::sweep31 {
}  // namespace nfs::sweep31



// Three describe methods, one per screen, each of them a vtable slot that
// turns the state of one object into the text of two or three records.
//
// They are the same shape as the block already restored in
// src/game/frontend/legacy/readout.cpp, and they go through the same four entries:
//
//   0x00515B90(record, value)          cdecl, bare `ret`; writes +0x24 and
//                                      raises two flag bits when it changed
//   0x00515C00(record, hash)           cdecl, bare `ret`; a text by name hash
//   0x00515D70(record, format, ...)    cdecl, VARIADIC, bare `ret`; the `lea
//                                      [esp+0x10]` in its body is a va_start,
//                                      not a third argument, which is why its
//                                      call sites clean two words here and
//                                      three there
//   0x006547A0(&value, text, width)    thiscall, `ret 0x8`; a number into a
//                                      caller's buffer, with the number's
//                                      address in ecx rather than the number
//
// Numbers reach the records through the CRT's _ftol at 0x007C4B80. It is
// written here as the conversion it stands for, the way readout.cpp writes it:
// a cast to long long truncates toward zero, which is what _ftol does, and the
// naked helper's argument has no C++ spelling.
//
// None of the three has an `fst` anywhere: every value that reaches _ftol was
// built on the stack of the coprocessor and never went to memory on the way,
// so there is no rounding to force and no slot to force it through.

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

// A float the original names by address rather than by value.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A format string, likewise.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x007C4B80, the CRT's _ftol.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

// 0x00515D70 -- cdecl and variadic; ours now, frontend/movie.cpp.
using StoreFormattedFn = int(void*, const char*, ...);

// 0x00515B90 -- ours since src/game/frontend/legacy/setfield24.cpp, so by address with
// CodeAt.
void SetValue(void* record, unsigned value) {
    ::nfs::Named<void(void*, unsigned)>(&::nfs::frontend::SetField24_515b90)(record, value);
}

// 0x00515C00 -- ours (nfs::frontend::PublishField_515c00).
void SetTextByHash(void* record, unsigned hash) {
    ::nfs::Named<void(void*, unsigned)>(&::nfs::frontend::PublishField_515c00)(record, hash);
}

// 0x006547A0 -- not ours. `this` is the address of the number, not the number.
void FormatNumber(int* value, char* destination, int width) {
    ::nfs::CodeAt<void NFS_THISCALL(int*, char*, int)>(0x006547a0u)(
        value, destination, width);
}

}  // namespace

// 0x0051ED90, 241 bytes, thiscall with eight bytes of stack arguments
// (`ret 0x8`), slot 5 of vtable_0089C308.
//
// The first argument is the record set this row describes and the second is
// passed straight through to 0x005739D0 -- which is ours,
// nfs::sweep31::SelectNodeState_5739d0, and takes the object in ecx as well as
// both words, so it is reached by address. A null first argument ends the body
// there; everything below reads through it.
//
// Four fields become four texts. +0x18 prints as a number unless it is exactly
// 0x10, which has a fixed string of its own. +0x20 is a name hash when it is
// set and an empty string when it is not. +0x24 is a float scaled and shifted
// by the pair of constants at 0x00893718 and 0x008933D4, truncated, and run
// through the number formatter into sixteen bytes of the frame. +0x1C is a
// name hash too, except that the single value 1 sends it to the identity at
// 0x0056DB00 over the word at 0x0091CF90 -> +0x10 instead.
//
// The original writes the truncated number into the slot its own second
// argument came in on, and hands the formatter that slot's address. The slot
// is dead by then; a local says the same thing.
void NFS_THISCALL Describe_51ed90(void* self, void* records, int second) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, int)>(0x005739d0u)(
        self, records, second);
    if (records == nullptr) {
        return;
    }

    const int kind = At<int>(records, 0x18);
    if (kind != 0x10) {
        ::nfs::frontend::FEString::Format(At<void*>(self, 0x14),
                                                         Text(NFS_AT(rdata_0089C2BC, 0x14)),
                                                         kind);
    } else {
        ::nfs::frontend::FEString::Format(At<void*>(self, 0x14),
                                                         Text(NFS_AT(rdata_0089C320, 0x8)));
    }

    const unsigned name = At<unsigned>(records, 0x20);
    if (name != 0) {
        SetTextByHash(At<void*>(self, 0x1c), name);
    } else {
        ::nfs::frontend::FEString::Format(At<void*>(self, 0x1c),
                                                         Text(NFS_AT(sharedZeroSentinel)));
    }

    int number = TruncateToInt(
        static_cast<long double>(At<float>(records, 0x24)) *
            Constant(NFS_AT(sharedFloat4000)) +
        Constant(NFS_AT(sharedGeneralHalf)));
    char text[0x10];
    FormatNumber(&number, text, 0x10);
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x20),
                                                     Text(NFS_AT(singleStringFormat)), text);

    const unsigned tail = At<unsigned>(records, 0x1c);
    if (tail != 1) {
        SetTextByHash(At<void*>(self, 0x18), tail);
        return;
    }
    const char* const carried = attrib::UserProfile::Name(
        At<attrib::UserProfile*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10));
    ::nfs::frontend::FEString::Format(At<void*>(self, 0x18),
                                                     Text(NFS_AT(singleStringFormat)),
                                                     carried);
}

// 0x005953F0, 239 bytes, thiscall, no stack arguments (bare `ret`), slot 73 of
// vtable_008A1970.
//
// The state block at +0x50 answers one question in four steps, and the order
// is the answer: the first of the four bytes at +0x1E, +0x1D and +0x1C that is
// set wins, and if none of them is, a clear byte at +0x21 wins instead. Each of
// the four has its own name hash. Only when +0x21 is set does a number get
// printed at all, and then it is the blend at +0x14C -- 0x005DDEC0, which is
// ours -- scaled and shifted by the same pair of constants 0x0051ED90 uses.
//
// The value 0x005DDEC0 answers is left at the width the coprocessor gives it:
// the original multiplies and adds on the stack of the coprocessor and hands
// the result straight to _ftol, and a narrowing on our side would be a rounding
// the original never does.
//
// Two texts stand outside all of that -- the one at +0x2C, printed before the
// question is asked, and the one at +0x4C, printed after it however it went.
void NFS_THISCALL GenericResult_Draw(void* self) {
    auto* const genericResult = static_cast<::nfs::frontend::GenericResult*>(self);
    void* const state = genericResult->field_50;

    ::nfs::frontend::FEString::Format(genericResult->field_2c,
                                                     Text(NFS_AT(singleStringFormat)),
                                                     At<int>(state, 0x08));

    if (At<unsigned char>(state, 0x1e) != 0) {
        SetTextByHash(genericResult->field_30, 0x01e66364u);
    } else if (At<unsigned char>(state, 0x1d) != 0) {
        SetTextByHash(genericResult->field_30, 0xb7b75185u);
    } else if (At<unsigned char>(state, 0x1c) != 0) {
        SetTextByHash(genericResult->field_30, 0x5d82dba2u);
    } else if (At<unsigned char>(state, 0x21) == 0) {
        SetTextByHash(genericResult->field_30, 0x0fc1bf40u);
    } else {
        const long double blend =
            ::nfs::Named<long double NFS_THISCALL(void*)>(&::nfs::sweep09::BlendByFlag_5ddec0)(
                static_cast<unsigned char*>(state) + 0x14c);
        int number = TruncateToInt(blend * Constant(NFS_AT(sharedFloat4000)) +
                                   Constant(NFS_AT(sharedGeneralHalf)));
        char text[0x20];
        FormatNumber(&number, text, 0);
        ::nfs::frontend::FEString::Format(genericResult->field_30,
                                                         Text(NFS_AT(singleStringFormat)),
                                                         text);
    }

    ::nfs::frontend::FEString::Format(
        genericResult->field_4c, Text(NFS_AT(rdata_0089D748, 0x1c)),
        At<int>(genericResult->field_50, 0x10));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051ed90, nfs::frontend::Describe_51ed90);
NFS_DIAGNOSTIC_CODE(0x0051ed90, nfs::frontend::Describe_51ed90);
NFS_BIND_CODE(0x005953f0, nfs::frontend::GenericResult_Draw);
NFS_DIAGNOSTIC_CODE(0x005953f0, nfs::frontend::GenericResult_Draw);
