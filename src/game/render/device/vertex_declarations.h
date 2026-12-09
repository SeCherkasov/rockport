#pragma once

namespace nfs::render {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern void* transformedVertexDeclaration __asm__("transformedVertexDeclaration");
#endif

class VertexDeclarations final {
public:
    static void Create();
};

}  // namespace nfs::render
