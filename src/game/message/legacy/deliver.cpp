#include "game/lua/state/value_stack.h"
#include "game/message/events/arena.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::message {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0060B060: cdecl, two stack words, answers a float loaded from memory.

}  // namespace

// 0x0062AD20, 105 bytes. Lua binding: with exactly two arguments takes
// the next 0x10-byte record from the cursor 0x00920390 (advancing it even
// when it is null) and fills it: vtable 0x008A6844, size 0x10, +0x0C the
// truncated second argument and +0x08 the truncated first, in that order.
// Always answers zero. cdecl, bare ret.
int Bind_62ad20(void* state) {
    if (::nfs::lua::ValueStack::Count(
            static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = EventArena::ReserveRecord(0x10);
    if (record == nullptr) {
        return 0;
    }
    const int second = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<int>(record, 0xc) = second;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x10;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A6834, __builtin_offsetof(::nfs::copy::Rdata_008A6834, field_10));
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062ad20, nfs::message::Bind_62ad20);
NFS_DIAGNOSTIC_CODE(0x0062ad20, nfs::message::Bind_62ad20);
