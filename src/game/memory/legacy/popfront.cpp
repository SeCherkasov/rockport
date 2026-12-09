#include "core/field.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"
#include "game/file/archives/chunk_loader.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00457980 and 0x004579C0: take the first node off a circular list and give
// its twelve bytes back to the pool under the tag at 0x00890F10.
void NFS_THISCALL PopFront(void* self) {
    unsigned char* const head = At<unsigned char*>(self, 0x4);
    unsigned char* const node = At<unsigned char*>(head, 0x0);
    if (node == head) {
        return;
    }
    At<void*>(At<unsigned char*>(node, 0x4), 0x0) = At<void*>(node, 0x0);
    At<void*>(At<unsigned char*>(node, 0x0), 0x4) = At<void*>(node, 0x4);
    ::nfs::memory::PoolFree(node, 0xcu,
                            reinterpret_cast<const char*>(NFS_AT_INT(stlPoolTag)));
    At<unsigned>(self, 0x8) -= 1u;
}

// ---------------------------------------------------------------------------
// 0x0045D680 and 0x0045D6F0: walk a run of records, each of them an id, a
// length and that many bytes, and give every id its handler out of the
// chunk loader registry. A record with no handler, or one
// whose handler answers zero, stops the walk and yields its own id when the
// flag says so; otherwise the walk goes on. The two copies take the handler
// from two different slots of the same node.
template <auto Handler>
unsigned ScanRecords(unsigned char* first, unsigned length,
                     unsigned char stop_on_miss) {
    unsigned char* const end = first + length;
    if (first >= end) {
        return 0u;
    }
    unsigned char* scan = first;
    for (;;) {
        const unsigned id = At<unsigned>(scan, 0x0);
        const auto* const node = ::nfs::file::ChunkLoaderRegistry::Find(id);
        if ((node == nullptr || (node->*Handler)(scan) == 0) && stop_on_miss != 0) {
            return At<unsigned>(scan, 0x0);
        }
        scan += At<unsigned>(scan, 0x4) + 8u;
        if (scan >= end) {
            return 0u;
        }
    }
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x00457980, nfs::sweep25::PopFront);
NFS_DIAGNOSTIC_CODE(0x00457980, nfs::sweep25::PopFront);
NFS_BIND_CODE(0x004579c0, nfs::sweep25::PopFront);
NFS_DIAGNOSTIC_CODE(0x004579c0, nfs::sweep25::PopFront);

NFS_BIND_CODE(0x0045d680, nfs::sweep25::ScanRecords<&nfs::file::ChunkLoaderRegistration::load>);
NFS_DIAGNOSTIC_CODE(0x0045d680, nfs::sweep25::ScanRecords<&nfs::file::ChunkLoaderRegistration::load>);
NFS_BIND_CODE(0x0045d6f0, nfs::sweep25::ScanRecords<&nfs::file::ChunkLoaderRegistration::unload>);
NFS_DIAGNOSTIC_CODE(0x0045d6f0, nfs::sweep25::ScanRecords<&nfs::file::ChunkLoaderRegistration::unload>);
