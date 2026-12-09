#pragma once

#include "core/original.h"

namespace nfs::file {

struct ModelKindAppendArguments;
struct ModelSlotCollectArguments;
struct ModelAddressAppendArguments;

// Slot enumeration produces raw resource words. Resolving them to resident
// addresses is a separate final stage owned by the existing pack registry.
class ModelResourceCollection final {
public:
    static int AppendKinds(void* source, unsigned* output, int count, int capacity,
                           int firstKind, int lastKind)
        __attribute__((naked, noinline));
    static int NFS_THISCALL CollectUnique(void* model, unsigned* output, int capacity)
        __attribute__((naked, noinline));
    // Native 753250 does not consume ECX: all three arguments are on the stack.
    static int NFS_STDCALL AppendLoadedAddresses(void* record, unsigned* output,
                                                 int written)
        __attribute__((naked, noinline));

private:
    static int AppendKindsBorrowed(const ModelKindAppendArguments* arguments)
        __attribute__((noipa));
    static int CollectUniqueBorrowed(void* model,
        const ModelSlotCollectArguments* arguments) __attribute__((noipa));
    static int AppendLoadedBorrowed(const ModelAddressAppendArguments* arguments)
        __attribute__((noipa));
};

}  // namespace nfs::file
