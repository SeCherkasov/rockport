#pragma once

#if defined(__i386__)
#include "game/memory/pools/fast_memory.h"
#endif
#include "core/target.h"

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#include <type_traits>
#endif

// References to functions of the original that have not been restored yet.
//
// Until a subsystem is decompiled in full, our code calls the original functions
// directly by address. That is the essence of the incremental approach: the
// boundary between our code and the foreign one runs along the calls rather than
// across the whole program, and it shifts as the work goes on.
//
// The calling convention must match the original:
//   NFS_THISCALL — this in ecx, arguments on the stack, callee cleans up
//   NFS_STDCALL  — everything on the stack, callee cleans up
//   NFS_FASTCALL — first two arguments in ecx/edx
//   NFS_REGPARM3 — first three arguments in eax/edx/ecx, caller cleans up
//   (default)    — cdecl: everything on the stack, caller cleans up
//
// NFS_REGPARM3 is needed where MSVC applied an optimization of its own and handed
// out arguments in registers outside any standard convention. Unused registers
// are described by dummy arguments: the calling side does not fill them in and
// we do not read them.

#if defined(__i386__)
#define NFS_THISCALL __attribute__((thiscall))
#define NFS_STDCALL  __attribute__((stdcall))
#define NFS_FASTCALL __attribute__((fastcall))
#define NFS_REGPARM3 __attribute__((regparm(3)))
#else
#define NFS_THISCALL
#define NFS_STDCALL
#define NFS_FASTCALL
#define NFS_REGPARM3
#endif

// The address of code inside an `asm` string, written in decimal because
// the preprocessor can only paste it into a name: `"pushl $"
// NFS_ASM_CODE(8180196)` with the hex in a comment. In the ASI module it
// is the number; in the native executable it is the name `nfs_code_N`,
// as CodeAt and CodeAddress give it outside asm.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_ASM_CODE(decimal) "nfs_code_" #decimal
#else
#define NFS_ASM_CODE(decimal) #decimal
#endif

// The same for an "i" operand holding the address of code: `"mov "
// NFS_ASM_IMM(0) ", %%eax"` over `:: "i"(0x00846d50u)`. The number, which
// is all a macro parameter or a template argument can carry, is printed
// bare (`%c`) after the name's prefix in the native executable, and as
// the immediate `%0` prints it in the ASI module.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_ASM_IMM(operand) "$nfs_code_%c" #operand
#else
#define NFS_ASM_IMM(operand) "%" #operand
#endif

// The address of the original's data inside an `asm` string, in decimal
// for the same reason: `"pushl $" NFS_ASM_DATA(9161592)` with the hex in
// a comment, `"movl " NFS_ASM_DATA(9463852) ",%eax"` for a word read from
// there. In the ASI module it is the number, the original's own address;
// in the native executable it is the name `nfs_data_N`, which the
// linker binds to that place in our copy of the original's data
// (tools/nfsre/datanames.py). NFS_ASM_DIMM is the "i" operand form, as
// NFS_ASM_IMM is for code.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_ASM_DATA(decimal) "nfs_data_" #decimal
#define NFS_ASM_DIMM(operand) "$nfs_data_%c" #operand
#define NFS_ASM_AT(object, addend, comparison_address) #object #addend
#else
#define NFS_ASM_DATA(decimal) #decimal
#define NFS_ASM_DIMM(operand) "%" #operand
#define NFS_ASM_AT(object, addend, comparison_address) #comparison_address
#endif

// The address of the original's data -- a global, a table, a string, a
// vtable, an import slot -- written where our code names it:
// `Global<int>(NFS_DATA(0x009c21f4u))`. In the ASI module it is the
// literal itself in parentheses, and the module compiles byte for byte as
// if it were not there. It is a macro and not a constexpr function for
// that reason alone: a call, even one folded away, changed GCC's mind in
// 17 bodies, turning a chain of `if` returning string addresses into a
// table lookup. In the native executable it is the name
// `nfs_data_<decimal address>`, which the linker binds to that place in
// our copy of the original's data, wherever the copy lies, or to the
// import the slot stood for (tools/nfsre/datanames.py). Only a constant
// is a name: an address that is not one after inlining does not compile,
// so nothing slips through as a number.
//
// Which literal is such an address is decided by the original, not by its
// look: one its relocations point at. The tools read the tree with the
// wrapper taken off (tools/nfsre/srcview.py), as it was written before the
// data had names.
//
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_DATA(address)                                                   \
    (static_cast<::nfs::DataWord<decltype(+(address))>>(                  \
        reinterpret_cast<::nfs::Address>(                                  \
            ::nfs::data_address<static_cast<::nfs::Address>(address)>)))
#else
#define NFS_DATA(address) (address)
#endif

// The original's data by name rather than by address: an object of the copy
// of the original's data, declared under its label in the header of its
// owner, `<owner>/original_data/objects.h` (namespace nfs::copy). Read with
// its own type, it is named outright: `::nfs::copy::data_008EB1A8`,
// `::nfs::copy::rdata_008EB30C.field_00`. Where the code reads it with a
// type the copy does not prove, or needs the address itself -- a table, a
// string, a vtable, a field whose type is still `unk_XX` -- NFS_AT gives
// the address of the object plus an offset, of the same type NFS_DATA gives
// (`NFS_AT(data_008EB290, 0x14)`), and NFS_ADDR the address of a reference
// the file keeps under a name of its own (`constexpr auto& kFastMem =
// ::nfs::copy::fastMemoryPool;`). As with NFS_DATA the object is made a
// number before the offset is added, so that GCC folds the offset into the
// operand. In the native executable the label is the object's own
// symbol; the `make diff` stand, which runs on the original's image, binds
// every label to the original's address at link time. The tools read the
// name back into the address (tools/nfsre/srcview.py): the label is the
// address.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_AT(object, ...)                                               \
    (reinterpret_cast<::nfs::Address>(::nfs::copy::raw::object)            \
     __VA_OPT__(+(__VA_ARGS__)))
#else
#define NFS_AT(object, ...) \
    NFS_DATA(::nfs::copy::at::object __VA_OPT__(+(__VA_ARGS__)))
#endif
// NFS_AT for a site that spelled the address without `u`: NFS_DATA of an
// int is an int, and a comparison with it is signed (UpdateAllScreenEFX,
// `jl` against `jb`).
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_AT_INT(object, ...)                                           \
    (static_cast<int>(reinterpret_cast<::nfs::Address>(                    \
        ::nfs::copy::raw::object) __VA_OPT__(+(__VA_ARGS__))))
#else
#define NFS_AT_INT(object, ...) \
    NFS_DATA(static_cast<int>(::nfs::copy::at::object __VA_OPT__(+(__VA_ARGS__))))
#endif
#define NFS_ADDR(ref) (reinterpret_cast<::nfs::Address>(&(ref)))

// A named address can remain a compile-time object without evaluating a
// pointer-to-integer cast or introducing dynamic initialization.
#define NFS_DATA_LOCATION(object, ...) [] { return NFS_AT(object __VA_OPT__(, __VA_ARGS__)); }
#define NFS_DATA_LOCATION_INT(object, ...) [] { return NFS_AT_INT(object __VA_OPT__(, __VA_ARGS__)); }
#define NFS_LOCATION_ADDRESS(location) ((location)())

// The object itself, of the type its declaration has in objects.h, for a
// read or a write: `NFS_OBJ(sharedFloatZero)`, and a member of it by the
// path its declaration spells, `NFS_OBJ(bss_0092D0D8, field_0C)`.
// Reached through the same address NFS_AT gives, with the member's offset
// inside it, so the code GCC makes of it is the code it made of
// `Global<unsigned>(NFS_DATA(0x0092cd84u))`. A distinct symbol per object
// would tell GCC that two objects never overlap, and it then moves and
// merges loads the original makes one by one; a member offset added after
// the address (`NFS_OBJ(x).field`) is folded with a base GCC keeps in a
// register (ComputePotentials_428450), so the path is an argument. The read
// itself goes through the `Global<T>` the file has in scope, the one the
// site called before: 130 files read through OpaqueAt there, and a read of
// their own (`*reinterpret_cast<T*>`) reorders what the barrier held in place
// (Publish_52ffc0), while even a plain inline function of another name is
// inlined otherwise (CalcPartRotation). Keep that access path when switching
// NFS_AT to a direct label; individual audited reads may use the declared
// object outright.
#define NFS_OBJ(object, ...)                                                \
    (Global<__typeof__(::nfs::copy::object __VA_ARGS__)>(                   \
        NFS_AT(object, __builtin_offsetof(                                  \
                           ::nfs::CopyBox<__typeof__(::nfs::copy::object)>, \
                           v __VA_ARGS__))))

namespace nfs {
// The object as the one member of a structure, so that __builtin_offsetof
// takes a path that starts with an index as well as with a field.
template <typename T>
struct CopyBox {
    T v;
};
}  // namespace nfs

// An entry in the middle of a naked body that the original's tables or our
// own code name: a handler of the x87 CRT dispatch, the filter or handler
// of an SEH scope, a tail jumped to from elsewhere. Written in decimal
// before the instruction that stands at that address in the original:
// `NFS_ASM_ENTRY(8184456)  // 0x007CE288`. In the native executable it
// is the global label `nfs_code_N`, the name every cell and call for that
// address resolves to; `make trampolines` walks the code from it beside
// the original's (tools/nfsre/pieces.py). In the ASI module the original's
// own code still stands there, and the macro is empty.
// The absolute marker also records entries whose address is an asm operand
// of a template: a source-text scan cannot expand those instantiations.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_ASM_ENTRY(decimal) \
    ".set \"nfs_asm_entry:" #decimal "\", 0\n\t" \
    ".globl nfs_code_" #decimal "\nnfs_code_" #decimal ":\n\t"
#else
#define NFS_ASM_ENTRY(decimal) ""
#endif

namespace nfs {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// In the native executable an address of code is not a place to jump to
// but a name: `nfs_code_<decimal address>`, the global alias NFS_BIND_CODE
// puts on the body registered there (core/hook.h), or an explicitly named interior entry. The call then goes straight to the body and not
// through the jump in the trampoline area, and an address with nothing
// behind it is an undefined symbol at link time instead of a jump into
// int3 at run time.
//
// Only a constant address is a name. A value read at run time -- a slot of
// a table, a global holding a callback -- is already whatever the data
// says, and stays a cast. Whether a constant slipped through to the cast is
// not left to trust: no instruction of our own code may reach into the
// area (tools/nfsre/unbound.py).
//
// The asm is volatile so that each call loads its own name, the way the
// number was loaded at each call in the module: a plain asm is one value to
// GCC, shared between calls, kept in a callee-saved register or spilled to
// the frame and called as `call [esp+0x14]` -- a call through memory the
// original never makes, and a form `make slots` and `make calls` refuse.
template <typename Signature>
__attribute__((always_inline)) inline Signature* CodeNamed(Address address) {
    if (!__builtin_constant_p(address)) {
        return reinterpret_cast<Signature*>(address);
    }
    Signature* code;
    asm volatile("movl $nfs_code_%c1, %0" : "=r"(code) : "i"(address));
    return code;
}
#endif

// A typed reference to a function of the original at a fixed address.
template <typename Signature>
inline Signature* OriginalAt(Address address) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return CodeNamed<Signature>(address);
#else
    return reinterpret_cast<Signature*>(address);
#endif
}

// A typed reference to whatever stands at a fixed address -- the original
// while the address is still the game's, our own replacement once it is not.
//
// It compiles to the same cast `OriginalAt` does, and the difference is what
// is being said. `OriginalAt` says "the game's own code", and a call written
// that way on an address we have replaced reaches us instead of the original:
// `make abi` is right to refuse it. `CodeAt` says "the code that lives here",
// which is what a call the original itself made needs. The replacement stands
// in for the body faithfully, so either answer is the right one, and the call
// stays right on the day the address stops being the game's.
//
// It is not a way to quiet the check, and it must not become one. What it says
// is a claim about one address, and the claim is that our body at it -- today
// or on the day it appears -- stands in for the original faithfully. `make abi`
// counts every one of these and prints the number, so that the day somebody
// writes `CodeAt` to make a complaint go away, the count is what says so.
// `make livein` reads both spellings alike: the caller hands over the same
// registers whichever body it reaches.
//
// One whole class of these is settled once rather than one at a time, and it
// is worth naming because it is most of the count. A forwarding shape --
// `template <unsigned Target> ... CodeAt<Fn>(Target)(...)` in the shapes and
// relay files -- exists because the original body is a `call` to a fixed
// address and nothing else. `Target` IS that address: it is read off the
// `call rel32` in the disassembly and handed to the template through
// `NFS_BIND_CODE`. So "the code that lives here" is exactly the claim the shape
// makes, on every one of its instantiations, and `OriginalAt` was the wrong
// word there from the start.
//
// It read as the right word only because nothing could see it. The address in
// those calls is not a literal, and until 7 September 2026 the parser behind
// `abi`, `arity`, `convs` and `livein` required one: 443 calls by name were
// invisible to all four, and 122 of them were `OriginalAt` on an address we
// had replaced. The hole is the same one the integer-literal suffix opened
// twice before. See `template_instantiations` in `tools/nfsre/cppsrc.py`.
template <typename Signature>
inline Signature* CodeAt(Address address) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return CodeNamed<Signature>(address);
#else
    return reinterpret_cast<Signature*>(address);
#endif
}

// A call by name, pinned to the signature its call site was written
// against: a body whose type differs -- a parameter, the answer, the
// convention -- does not convert, and the call does not compile.
template <typename Signature>
constexpr Signature* Named(Signature* body) {
    return body;
}

// The address of code as a value -- a callback handed to a table, a key
// that is the address of a function, a store into a global -- where the
// original holds it in an operand with a relocation. In the ASI module it
// is the number it always was; in the native executable it is the name
// `nfs_code_N`, the same one data and `CodeAt` point at, so a value stored
// here and a value read from the original's tables stay equal.
// tools/nfsre/codevalues.py decides which literal is such an address, by
// the original's relocations and not by its look. `CodeAddress<T>` gives
// the same value already cast to the pointer type the caller hands on.
//
// In the native executable the value is a symbol, so a table that holds
// it is filled at startup instead of being laid out by the linker. In the
// ASI module an integer stays a constant expression, so that a table there
// keeps the static layout it had before.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
template <typename T = Address>
__attribute__((always_inline)) inline T CodeAddress(Address address) {
    return reinterpret_cast<T>(CodeNamed<void()>(address));
}
#else
template <typename T = Address>
__attribute__((always_inline)) constexpr T CodeAddress(Address address) {
    if constexpr (__is_same(T, Address)) {
        return address;
    } else {
        return reinterpret_cast<T>(address);
    }
}
#endif

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// A single address in the copied object (or an import slot), resolved by
// datanames.py. No knowledge of the old contiguous data runs is needed.
template <Address AddressOfData>
extern char data_address[];

template <typename T>
using DataWord = std::enable_if_t<sizeof(T) == 4, T>;

#endif

}  // namespace nfs
