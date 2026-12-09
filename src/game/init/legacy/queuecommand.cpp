#include "game/message/events/arena_storage.h"
#include "game/lua/state/value_stack.h"
#include "core/original_data/location.h"
#include "game/init/original_data/objects.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// QueueCommand, zMain.obj.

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

// 0x007C4B80 is the CRT's _ftol: the value arrives in st(0) (here straight
// from the callee that returned it) and the answer leaves in edx:eax, which
// no C++ signature can say. The callee pops st(0).


}  // namespace

// 0x0062A700, 0x0062B320, 0x0062DE40 and 0x00630BC0, 80 bytes each:
// script entries that take one number. With exactly one argument on the
// stack (0x00605A50) a 16-byte command is bumped off the arena pointer
// 0x00920390 and, when the old pointer is set, filled as {vtable, 0x10,
// (int)arg1}, the number read by 0x0060B060 (cdecl, two words) and
// truncated by _ftol. All four answer 0.
// Cdecl, `ret`.

template <auto Vtable>
int QueueNumberCommand(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    unsigned char* const command = Global<unsigned char*>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned char*>(::nfs::message::EventArenaCursorAddress()) = command + 0x10;
    if (command != nullptr) {
        const int value = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
        At<unsigned>(command, 0x4) = 0x10u;
        At<unsigned>(command, 0x0) = Vtable.Address();
        At<int>(command, 0x8) = value;
    }
    return 0;
}

int QueueCommand_62a700(void* state) {
    return QueueNumberCommand<NFS_COPY_LOCATION(rdata_008A671C, 0xc)>(state);
}

}  // namespace nfs::init

namespace nfs::init {
int QueueCommand_630bc0(void* state) {
    return QueueNumberCommand<NFS_COPY_LOCATION(rdata_008A7400, 0x10)>(state);
}

// Slot 0 of the vtable 0x008F65CC; the command's vtable is 0x008A691C.
int QueueCommand_62b320(void* state) {
    return QueueNumberCommand<NFS_COPY_LOCATION(rdata_008A690C, 0x10)>(state);
}

int QueueCommand_62de40(void* state) {
    return QueueNumberCommand<NFS_COPY_LOCATION(rdata_008A6F30, 0xc)>(state);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062a700, nfs::init::QueueCommand_62a700);
NFS_DIAGNOSTIC_CODE(0x0062a700, nfs::init::QueueCommand_62a700);
NFS_BIND_CODE(0x00630bc0, nfs::init::QueueCommand_630bc0);
NFS_DIAGNOSTIC_CODE(0x00630bc0, nfs::init::QueueCommand_630bc0);
NFS_BIND_CODE(0x0062b320, nfs::init::QueueCommand_62b320);
NFS_DIAGNOSTIC_CODE(0x0062b320, nfs::init::QueueCommand_62b320);
NFS_BIND_CODE(0x0062de40, nfs::init::QueueCommand_62de40);
NFS_DIAGNOSTIC_CODE(0x0062de40, nfs::init::QueueCommand_62de40);
