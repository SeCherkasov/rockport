#include "game/attrib/collections/array.h"

#include "core/fill.h"
#include "game/attrib/database/database.h"

namespace nfs::attrib {
namespace {

using DestroyFn = void NFS_THISCALL(void* handler, void* value);
using CopyFn = void* NFS_THISCALL(void* handler, const void* value);

unsigned DataAddress(const Array* array) {
    return reinterpret_cast<unsigned>(array) + kArrayHeaderSize +
           ((array->flags >> 12) & 8u);
}

void* const* VtableOf(void* handler) {
    return *static_cast<void* const* const*>(handler);
}

}  // namespace

unsigned Array::CopyElement(unsigned index, const void* source) {
    unsigned reply = count;
    void* target = nullptr;
    if (index < reply) {
        const unsigned stride = element_size;
        reply = stride;
        if (stride == 0) {
            target = *reinterpret_cast<void**>(DataAddress(this) + index * 4u);
        } else {
            reply = stride * index;
            target = reinterpret_cast<void*>(DataAddress(this) + reply);
        }
    }

    // Original 457bba replaces only AX after calculating the old target.
    const unsigned stride = element_size;
    reply = (reply & 0xffff0000u) | stride;
    if (stride == 0) {
        void* const handler = database::ValueTypeAt(database::Root(),
            flags & kArrayTypeIndexMask)->handler;
        reinterpret_cast<DestroyFn*>(VtableOf(handler)[3])(handler, target);

        // Destruction can replace the vtable and array shape. Capture the
        // output slot before the copy callback, then publish its reply there.
        void* const* const copyVtable = VtableOf(handler);
        auto** const destination =
            reinterpret_cast<void**>(DataAddress(this) + index * 4u);
        void* const copied =
            reinterpret_cast<CopyFn*>(copyVtable[1])(handler, source);
        *destination = copied;
        return reinterpret_cast<unsigned>(copied);
    }

    // An invalid index still reaches the original copy/fill with null target.
    if (source != nullptr) {
        CopyBlock(target, source, stride);
        return reply;
    }
    FillBlock(target, 0, stride);
    return 0;
}

}  // namespace nfs::attrib
