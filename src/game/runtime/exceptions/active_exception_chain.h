#pragma once
#include <cstddef>

namespace nfs::runtime {

struct __attribute__((may_alias)) ExceptionChainNode {
    void* value;
    ExceptionChainNode* next;
};
static_assert(sizeof(ExceptionChainNode) == 8);
static_assert(offsetof(ExceptionChainNode, next) == 4);

// Active borrowed catch objects.
// Fixed symbols let the existing native catch frame name these typed methods.
class ActiveExceptionChain final {
public:
    static ExceptionChainNode* Link(ExceptionChainNode* node, void* value)
        __asm__("nfs_active_exception_chain_link");
    static int IsAbsent(void* value)
        __asm__("nfs_active_exception_chain_absent");
    static void Unlink(ExceptionChainNode* node)
        __asm__("nfs_active_exception_chain_unlink");

private:
    static int IsAbsentIncoming(void* const volatile* value);
    static void UnlinkIncoming(ExceptionChainNode* const volatile* node);
};
}  // namespace nfs::runtime
