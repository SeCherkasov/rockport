#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// PostRecordAt, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00524E20. Copies five words of the record at +0x2C of the item into a
// block on the stack, puts a position at the head of it and hands the block to
// 0x005B8190. The item itself stays in ecx across the whole body and is what
// 0x005B8190 takes as its object -- the original never reloads it, and the
// call here passes it for the same reason.
//
// Whether the position is used as it comes or pulled back by half the pair at
// +0x38 and +0x3C is decided by a jump table: the kind at +0x18 is stepped
// down by one, bounded at eleven, and read through the byte table at
// 0x00524EC8, whose twelve entries are 0,1,1,1,1,1,0,1,0,1,1,0. The zeros are
// kinds 1, 7, 9 and 12, and those four are the ones that pull back.
//
// The two halves are read here out of the record rather than out of the block,
// which is where the original reads them. Nothing writes between the copy and
// the read, so the words are the same words; the record is simply the place
// where they say what they are.
void PostRecordAt_524e20(void* item, float x, float y) {
    if (item == nullptr) { return; }

    void* const record = At<void*>(item, 0x2c);

    unsigned block[5];
    block[0] = At<unsigned>(record, 0x1c);
    block[1] = At<unsigned>(record, 0x20);
    block[2] = At<unsigned>(record, 0x24);
    block[3] = At<unsigned>(record, 0x38);
    block[4] = At<unsigned>(record, 0x3c);

    const int kind = At<int>(item, 0x18);
    if (kind == 1 || kind == 7 || kind == 9 || kind == 12) {
        ::nfs::StoreWord(block, 0x0, x - At<float>(record, 0x38) * 0.5f);
        ::nfs::StoreWord(block, 0x4, y - At<float>(record, 0x3c) * 0.5f);
    } else {
        ::nfs::StoreWord(block, 0x0, x);
        ::nfs::StoreWord(block, 0x4, y);
    }

    ::nfs::frontend::FEObject::PublishVector3Storage<0x1c, 2>(
        static_cast<::nfs::frontend::FEObject*>(item),
        reinterpret_cast<const float*>(block), 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00524e20, nfs::frontend::PostRecordAt_524e20);
NFS_DIAGNOSTIC_CODE(0x00524e20, nfs::frontend::PostRecordAt_524e20);
