#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/chunk_handlers.h"

// FillSlots, zMain.obj.

namespace nfs::expr {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using BuildFn = void*(void*, const void*, void*, void**);

}  // namespace

// 0x006341F0. Every record of the table gets its own slot, and the whole set of
// sixty-four goes on to 0x005D7FE0.
//
// A record is twenty bytes and the table starts sixteen bytes into the block;
// the data each record points at lies past the end of the table, at an offset
// the block carries at +8 plus the one the record carries at +0x10. The slot a
// record writes into is named by the record itself (+8), not by its position,
// which is why the fallback below -- written for a record that names no work --
// uses the position instead.
//
// The block pointer is read again on every turn: the call inside the loop may
// move it.
void* NFS_THISCALL FillSlots_6341f0(void* self, void* holder, void* fallback,
                                    void* context) {
    void* block = At<void*>(holder, 0x04);
    if (block == nullptr) {
        return fallback;
    }

    void* slots[64];

    unsigned index = 0u;
    unsigned offset = 0u;
    if (At<unsigned>(block, 0x00) != 0u) {
        do {
            unsigned char* const record =
                static_cast<unsigned char*>(block) + 0x10 + offset;
            const unsigned kind = At<unsigned>(record, 0x00);
            if (kind != 0u) {
                const unsigned count = At<unsigned>(block, 0x00);
                const unsigned char* const data =
                    static_cast<unsigned char*>(block) + 0x10 + count * 0x14u +
                    At<unsigned>(block, 0x08) + At<unsigned>(record, 0x10);

                // Slot eight of our own table -- the record says what to do
                // and this says who does it.
                void* const* const table = *reinterpret_cast<void* const**>(self);
                ::nfs::message::chunk_handlers::DispatchFive(
                    kind, reinterpret_cast<unsigned>(table[8]),
                    reinterpret_cast<unsigned>(context), reinterpret_cast<unsigned>(data),
                    At<unsigned>(record, 0x0c),
                    reinterpret_cast<unsigned>(&slots[At<unsigned>(record, 0x08)]));
            } else {
                slots[index] = fallback;
            }

            block = At<void*>(holder, 0x04);
            ++index;
            offset += 0x14u;
        } while (index < At<unsigned>(block, 0x00));
    }

    block = At<void*>(holder, 0x04);
    unsigned char* const past =
        static_cast<unsigned char*>(block) + 0x10 + At<unsigned>(block, 0x00) * 0x14u;
    return ::nfs::CodeAt<BuildFn>(0x005d7fe0u)(
        past, ::nfs::OpaqueAt<const unsigned char>(CodeAddress(0x00634030u)),
        block, slots);
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x006341f0, nfs::expr::FillSlots_6341f0);
NFS_DIAGNOSTIC_CODE(0x006341f0, nfs::expr::FillSlots_6341f0);
