#pragma once

namespace nfs::render {

struct ShaderBindingCache {
    void* volatile primaryPass;
    void* volatile secondInput;
    void* volatile thirdInput;
    void* volatile fourthInput;
    void* volatile fifthInput;
    void* volatile shaderHost;
};
static_assert(sizeof(ShaderBindingCache) == 24);
static_assert(__builtin_offsetof(ShaderBindingCache, shaderHost) == 0x14);

class RenderState final {
public:
    static int ApplyDefaults();
    static void ClearTextures();
    static int FilteringLevel();
    static unsigned ResetBindingCache();

    static ShaderBindingCache& BindingCache() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return bindingCache_;
#else
        return *reinterpret_cast<ShaderBindingCache*>(0x00982cb4u);
#endif
    }

    static volatile unsigned& BindingFlags() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return bindingFlags_;
#else
        // The original's independent screen-pass gate occupies 0x00982ccc.
        return *reinterpret_cast<volatile unsigned*>(0x00982cd0u);
#endif
    }

    static void* CachedVertexBuffer() { return VertexBufferSlot(); }
    static void RememberVertexBuffer(void* buffer) { VertexBufferSlot() = buffer; }
    static void ForgetVertexBuffer() { RememberVertexBuffer(nullptr); }
    static unsigned CachedIndexBuffer() { return IndexBufferSlot(); }
    static void RememberIndexBuffer(unsigned buffer) { IndexBufferSlot() = buffer; }
    static void ForgetIndexBuffer() { RememberIndexBuffer(0); }

private:
    static void* vertexBuffer_;
    static unsigned indexBuffer_;
    static ShaderBindingCache bindingCache_;
    static unsigned bindingFlags_;

    static void* volatile& VertexBufferSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return vertexBuffer_;
#else
        return *reinterpret_cast<void* volatile*>(0x00982ca0u);
#endif
    }
    static volatile unsigned& IndexBufferSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return indexBuffer_;
#else
        return *reinterpret_cast<volatile unsigned*>(0x00982ca4u);
#endif
    }
};

}  // namespace nfs::render
