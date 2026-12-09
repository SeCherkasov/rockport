#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7c70.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// BuildAndSendRequest, zMain.obj.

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

// --- 0x00639F20 ------------------------------------------------------------

// 0x005D51F0 -- cdecl, three arguments, `ret`; a search over eight-byte
// entries between the two ends it is given.
using FindEntryFn = void*(void* begin, void* end, void* wanted);

// 0x005D59F0 -- thiscall, one stack argument, `ret 4`; the argument is the
// address of a type, not a value.
using AsTypeFn = void* NFS_THISCALL(void* object, void* type);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00639F20 -- build the request and, when it names a target, send it there
// straight away.
//
// thiscall, sixteen bytes of stack arguments, `ret 0x10`; the answer is
// `this`, which both exits hand back.
//
// Fields: 0x008A7C70 at +0x00, 0x20 at +0x04, and the four arguments at +0x08,
// +0x0C, +0x10 and +0x14 in the order they arrive.
//
// The fourth argument is looked for among the eight-byte entries between
// 0x0092FEB4 and that address plus 0x0092FEBC of them. What is found carries
// the target at its own +0x04, and the target has to answer to the type at
// 0x00620460 before slot 1 of it is called; any step of that coming up empty
// leaves the request built and unsent.
//
// Slot 1 is called one of two ways and both push three arguments: with three
// zeros when the first argument is zero, and with 1 followed by +0x0C and
// +0x10 otherwise.
//
// The SEH frame is unwind bookkeeping and is not reproduced.
void* NFS_THISCALL BuildAndSendRequest_639f20(void* self, int kind, void* first,
                                              void* second, void* target) {
    auto* const obj = static_cast<Class_008A7C70*>(self);
    using SendFn = void NFS_THISCALL(void* sink, int mode, void* a, void* b);

    obj->field_4 = 0x20;
    obj->field_8 = kind;
    obj->field_0 = NFS_AT(rdata_008A7C20, 0x50);
    obj->field_c = first;
    obj->field_10 = second;
    obj->field_14 = target;

    if (target == nullptr) {
        return self;
    }

    void* const begin = NFS_OBJ(bss_0092FEB0, .field_04);
    void* const end = static_cast<unsigned char*>(begin) +
                      Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8;
    void* const entry = ::nfs::CodeAt<FindEntryFn>(0x005d51f0u)(begin, end,
                                                               target);
    if (entry == nullptr) {
        return self;
    }
    void* const held = At<void*>(entry, 0x04);
    if (held == nullptr) {
        return self;
    }

    void* const sink = ::nfs::CodeAt<AsTypeFn>(0x005d59f0u)(
        At<void*>(held,
                  0x04), CodeAddress<void*>(0x00620460u));
    if (sink == nullptr) {
        return self;
    }

    if (obj->field_8 == 0) {
        reinterpret_cast<SendFn*>((*reinterpret_cast<void***>(sink))[1])(
            sink, 0, nullptr, nullptr);
    } else {
        reinterpret_cast<SendFn*>((*reinterpret_cast<void***>(sink))[1])(
            sink, 1, obj->field_c, obj->field_10);
    }
    return self;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00639f20, nfs::init::BuildAndSendRequest_639f20);
NFS_DIAGNOSTIC_CODE(0x00639f20, nfs::init::BuildAndSendRequest_639f20);
