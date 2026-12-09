#pragma once

namespace nfs::frontend {

// Global backing allocation and general-heap pool used by front-end storage.
class FrontEndHeap {
public:
    static void Open();
    static void Release();

private:
    static void* AcquireBackingBlock();
    static void InitializePool(void* block);
    static void ConfigureTracing();
};

}  // namespace nfs::frontend
