#include "game/containers/sorted_pair_lookup.h"
#include "core/field.h"
#include "game/anim/legacy/canimworldscene.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::dead {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00457890, 179 bytes. Asks an exported value's handler (index): with a
// table at +0x28, the key is the word +0x10 of its 20-byte record, and the
// sorted 8-byte pairs of the vector at +0x4 (begin +0x0, count +0x8) are
// searched for {key, 0} with SortedPairLookup; a hit before the end gives the
// handler +0x4 of that pair (no equality test, as in the original).
// Without the table, the entry number +0x8 of the 16-byte record at +0x2C
// indexes the same vector directly, handler and key both 0 when out of
// range. No handler answers 0; otherwise the handler's slot +0x4
// (thiscall: this object, the key's frame word, +0x30 plus index * 4)
// answers. Thiscall, `ret 0x4`.
using Export457890AskFn = unsigned char NFS_THISCALL(void* self,
                                                     void* owner,
                                                     unsigned* key,
                                                     void* slot);

unsigned char NFS_THISCALL AskExport_457890(void* self, int index) {
    unsigned key = 0u;
    void* handler;
    unsigned char* const table = At<unsigned char*>(self, 0x28);
    void* const vector = At<void*>(self, 0x4);
    if (table != nullptr) {
        key = At<unsigned>(table, index * 20 + 0x10);
        unsigned pair[2];
        pair[0] = key;
        pair[1] = 0u;
        unsigned* const first = At<unsigned*>(vector, 0x0);
        unsigned* const last = first + At<unsigned>(vector, 0x8) * 2u;
        unsigned* const found = reinterpret_cast<unsigned*>(
            ::nfs::containers::SortedPairLookup::LowerBound(first, last, pair));
        if (found >= last) {
            return 0;
        }
        handler = reinterpret_cast<void*>(found[1]);
    } else {
        const unsigned entry =
            At<unsigned>(At<unsigned char*>(self, 0x2c), index * 16 + 0x8);
        handler = entry < At<unsigned>(vector, 0x8)
                      ? reinterpret_cast<void*>(
                            At<unsigned*>(vector, 0x0)[entry * 2u + 1u])
                      : nullptr;
        key = entry < At<unsigned>(vector, 0x8)
                  ? At<unsigned*>(vector, 0x0)[entry * 2u]
                  : 0u;
    }
    if (handler == nullptr) {
        return 0;
    }
    return Slot<Export457890AskFn>(handler, 0x4)(
        handler, self, &key, At<unsigned char*>(self, 0x30) + index * 4);
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x00457890, nfs::dead::AskExport_457890);
NFS_DIAGNOSTIC_CODE(0x00457890, nfs::dead::AskExport_457890);
