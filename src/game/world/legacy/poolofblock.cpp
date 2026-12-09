#include "core/hook.h"
#include "core/original.h"

// The car loader's question to the heap: which pool a block came from.

namespace nfs::world {

// 0x00460B00, 16 bytes. Pool byte of the block header, twelve bytes in front
// of the block (header +0x08 of 20); zero for a null block. Called by
// 0x00759FF0 (world/carloader.cpp). cdecl, `ret`.
unsigned PoolOf_460b00(const unsigned char* block) {
    if (block == nullptr) {
        return 0;
    }
    return block[-0xc];
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00460b00, nfs::world::PoolOf_460b00);
NFS_DIAGNOSTIC_CODE(0x00460b00, nfs::world::PoolOf_460b00);
