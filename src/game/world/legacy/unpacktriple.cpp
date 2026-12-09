#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/roads/roadspline.h"
#include "game/world/streaming/streamed_record_ring.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "game/ai/navigation/wroadsegment.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::b17 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;

}  // namespace nfs::stl

namespace nfs::world {

// ======================================================= unknown ====

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x00727170, 6 callers. cdecl, plain `ret`.
//
// A circular list whose sentinel is the address of its own head word,
// 0x009AA494 (`81 f9 94 a4 9a 00` compares against the address, not against
// what is stored there). Empty means head == sentinel, and the original does
// not even push esi in that case.
unsigned CountNodes_727170(const void* key, const void* tag) {
    unsigned found = 0u;
    auto* const head = StreamedRecordRing::Head();
    const void* node = head->next;
    while (node != head) {
        if (At<const void*>(node, 8) == tag &&
            (key == nullptr || At<const void*>(node, 0x24) == key)) {
            ++found;
        }
        node = At<const void*>(node, 0);
    }
    return found;
}

using nfs::b17::At;

// 0x0073CFE0, 6 callers. cdecl, plain `ret`.
//
// Three exits and they do not all answer the same kind of thing: with a zero
// second argument the original hands back the RAW dword at +0x23C
// (`8b 80 3c 02 00 00` then `ret`), not a 0/1. A caller that only looks at
// "nonzero" cannot tell, but the return type has to stay int.
//
// The original writes eax and ecx and never edx. If `make regs` names edx,
// this needs the thunk from core/preserve.h rather than a baseline line.
int AmIinATunnel(const void* owner, int strict) {
    const void* const inner = At<const void*>(owner, 0x68);
    if (inner == nullptr) {
        return 0;
    }
    if (strict == 0) {
        return At<int>(inner, 0x23c);
    }
    if (At<int>(inner, 0x23c) != 0) {
        return 1;
    }
    if (At<int>(inner, 0x240) != 0) {
        return 1;
    }
    return 0;
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::world

// ======================================================== hooks ====

NFS_BIND_CODE(0x00727170, nfs::world::CountNodes_727170);
NFS_DIAGNOSTIC_CODE(0x00727170, nfs::world::CountNodes_727170);
NFS_BIND_CODE(0x0073cfe0, nfs::world::AmIinATunnel);
NFS_DIAGNOSTIC_CODE(0x0073cfe0, nfs::world::AmIinATunnel);
