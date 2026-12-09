#include "core/field.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7c28.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// BuildAndAttachRequest, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005D51F0 -- cdecl, three arguments, `ret`; the caller takes all three back.
// Answers the eight-byte pair whose first word is the key, or null.
using FindPairFn = void*(void* begin, void* end, void* key);
// 0x005D59F0 -- thiscall, one stack argument, `ret 4`. The argument is one of
// the six-byte `mov eax,<own address>; ret` type tokens.
using LookupFn = void* NFS_THISCALL(void* self, void* token);
// 0x005DD930 -- thiscall, one stack argument, `ret 4`.
using ResolveFn = void* NFS_THISCALL(void* self, void* key);
// 0x005F6A30 -- thiscall, two stack arguments, `ret 8`.
using AttachFn = void NFS_THISCALL(void* self, void* holder, void* payload);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006388F0 -- build the three-word request and, when it names something the
// directory knows, hand it to the holder that owns it.
//
// thiscall, three stack arguments, `ret 0xC`, and the answer is `this` -- it is
// a constructor.
//
//     +0x00   table 0x008A7C28
//     +0x04   0x20
//     +0x08   first argument, also the directory key
//     +0x0C   second argument
//     +0x10   third argument
//
// The directory is the pair array at 0x0092FEB4 with its count at 0x0092FEBC;
// each pair is eight bytes, and the search is the same three-argument one the
// rest of the game uses. A pair that is found carries the holder at +0x04.
//
// The holder is only used when it does *not* answer to the type token at
// 0x00403950 -- the original branches away on a non-zero answer -- and when
// the third argument resolves against the registry at 0x0091E00C. Everything
// else falls out to the same `return this`.
//
// The exception frame is bookkeeping for a partially built object and is not
// reproduced; see the note in claimqueuenotice.cpp.
// ---------------------------------------------------------------------------
void* NFS_THISCALL BuildAndAttachRequest_6388f0(void* self, void* subject,
                                                void* payload, void* target) {
    auto* const obj = static_cast<Class_008A7C28*>(self);
    obj->field_4 = 0x20u;
    obj->field_0 = NFS_AT(rdata_008A7C20, 0x8);
    obj->field_8 = subject;
    obj->field_c = payload;
    obj->field_10 = target;

    if (subject == nullptr) {
        return self;
    }

    void* const begin = NFS_OBJ(bss_0092FEB0, .field_04);
    const unsigned count = Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
    void* const end = static_cast<unsigned char*>(begin) + 8u * count;
    void* const pair = ::nfs::CodeAt<FindPairFn>(0x005d51f0u)(begin, end, subject);
    if (pair == nullptr) {
        return self;
    }

    void* const holder = At<void*>(pair, 0x04);
    if (holder != nullptr &&
        ::nfs::CodeAt<LookupFn>(0x005d59f0u)(
            At<void*>(holder,
                0x04), CodeAddress<void*>(0x00403950u)) ==
            nullptr) {
        void* const owner = ::nfs::CodeAt<ResolveFn>(0x005dd930u)(
            static_cast<void*>(::nfs::attrib::GameplayManager::Current()), obj->field_10);
        if (owner != nullptr) {
            ::nfs::CodeAt<AttachFn>(0x005f6a30u)(owner, holder,
                                                obj->field_c);
        }
    }
    return self;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006388f0, nfs::init::BuildAndAttachRequest_6388f0);
NFS_DIAGNOSTIC_CODE(0x006388f0, nfs::init::BuildAndAttachRequest_6388f0);
