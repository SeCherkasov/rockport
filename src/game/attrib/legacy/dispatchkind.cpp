#include "game/frontend/map/marker_record_bank.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// 0x005A62D0 -- turn a pair of attributes into a kind and act on it.
//
// thiscall, two stack arguments, `ret 0x8`: an attribute owner and a byte flag.
// The operand of `ret` is the whole of the argument count, and the flag is read
// as a byte out of its word at 0x005A632A.
//
// Two attributes of the owner are read as words and handed to 0x00577590 in
// the order the pushes put them -- 0x06A077D5 first and 0x3C2FDAAB second,
// which is the reverse of the order they are fetched in.  Neither hash is in
// the dictionary `make names` builds, so both are carried as numbers.
//
// Kind zero is a refusal: the original falls straight into the epilogue at
// 0x005A6324 and does nothing at all.
//
// Three kinds and two flag states make five paths, and the `push 0x0` at
// 0x005A6340 belongs to two of them at once.  It is pushed BEFORE the test
// that picks between them: on the path that calls 0x00576C50 it is that call's
// second argument, and on the path that reads attribute 0xAB0179F4 it is
// Attrib::GetValuePtr's index.  Counting it twice, or counting it as the
// argument of only one of the two, puts a stray word on the stack of the
// other.
//
// 0x00573140 is variadic and it does NOT answer with a string: it formats into
// a local buffer of 0x100 bytes and returns bStringHash of the result
// (0x0057315D..0x00573162).  The word that reaches 0x005A41E0 and 0x00576B80
// is therefore a hash, and typing it as a pointer would be wrong in a way
// nothing downstream would catch.
//
// 0x007C4B80 is the CRT's _ftol.  Its argument arrives on the register stack
// and its answer comes back in edx:eax, which no C++ signature says, so the
// call is written out the way `src/game/attrib/legacy/numericleaves.cpp` writes it.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using ClassifyFn = int NFS_THISCALL(void* self, unsigned second,
                                    unsigned first);
using RetireFn = void NFS_THISCALL(void* self, int kind, unsigned extra);
using SetLabelFn = void NFS_THISCALL(void* label, unsigned hash);
using FormatHashFn = unsigned(const char* format, ...);

const char* const kBlackListFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089EB60));


// The value of one attribute of the owner, with the four-byte default behind
// it -- the shape every reader in this directory uses.
inline const void* ValueOf(void* owner, unsigned key) {
    const void* value = GetValuePtr(owner, key, 0);
    if (value == nullptr) {
        value = DefaultValuePtr(4);
    }
    return value;
}

// 0x0091CF90 holds a pointer and the object of interest hangs off +0x10 of
// what it points at; the original reloads both every time it needs them.
inline void* PlayerRecord() {
    return At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
}

// The formatted blacklist name, as the hash 0x00573140 answers with.
inline unsigned BlacklistHash() {
    return ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(
        kBlackListFormat, At<unsigned char>(PlayerRecord(), 0xb0));
}

}  // namespace

void NFS_THISCALL DispatchByKind_5a62d0(void* self, void* owner,
                                        unsigned char flag) {
    const void* const firstValue = ValueOf(owner, 0x3c2fdaabu);
    const void* const secondValue = ValueOf(owner, 0x06a077d5u);
    // 5A6313 reads the first DWORD only after the second attribute call.
    __asm__ __volatile__("" : : : "memory");
    const unsigned first = *static_cast<const unsigned*>(firstValue);
    const unsigned second = *static_cast<const unsigned*>(secondValue);

    const int kind =
        ::nfs::CodeAt<ClassifyFn>(0x00577590u)(self, second, first);
    if (kind == 0) {
        return;
    }

    if (flag != 0) {
        if (kind == 0x12) {
            // The record is read a second time here, after the format call, as
            // the original reads it at 0x005A63AB: that call is opaque.
            const unsigned hash = BlacklistHash();
            ::nfs::CodeAt<SetLabelFn>(0x005a41e0u)(
                static_cast<unsigned char*>(PlayerRecord()) + 0x414, hash);
            return;
        }
        if (kind == 0x13) {
            // The attribute is asked for first and the record read after it,
            // which is the order at 0x005A6359 and 0x005A636C: the lookup is a
            // call and may have moved what 0x0091CF90 points at.
            const void* const value = ValueOf(owner, 0xab0179f4u);
            // 5A636C loads the holder before FLD; +10 is loaded after FLD,
            // and the counter DWORD is reloaded only after the CRT call.
            void* const holder = Global<void*>(NFS_AT(bss_0091CF90));
            void* counter;
            unsigned delta;
            __asm__ volatile("flds %[value]\n\t"
                             "movl 0x10(%[holder]),%[counter]\n\t"
                             "addl $0xa8,%[counter]\n\t"
                             "call " NFS_ASM_TRUNCATE_X87
                             : "=&a"(delta), [counter] "=&r"(counter)
                             : [value] "m"(*static_cast<const float*>(value)),
                               [holder] "r"(holder)
                             : "edx", "ecx", "cc", "memory", "st", "st(1)",
                               "st(2)", "st(3)", "st(4)", "st(5)", "st(6)",
                               "st(7)");
            const unsigned count = At<unsigned>(counter, 0x0c);
            ::nfs::StoreWord<unsigned>(counter, 0x0c, count + delta);
            return;
        }
        ::nfs::CodeAt<RetireFn>(0x00576c50u)(self, kind, 0);
        return;
    }

    unsigned extra = 0;
    if (kind == 0x12) {
        extra = BlacklistHash();
    } else if (kind == 0x13) {
        extra = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(
            *static_cast<const float*>(ValueOf(owner, 0xab0179f4u)))));
    }
    ::nfs::frontend::MarkerRecordBank(self).InsertSecondary(kind, extra);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005a62d0, nfs::attrib::DispatchByKind_5a62d0);
NFS_DIAGNOSTIC_CODE(0x005a62d0, nfs::attrib::DispatchByKind_5a62d0);
