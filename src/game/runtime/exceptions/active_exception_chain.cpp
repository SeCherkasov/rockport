#include "game/runtime/exceptions/active_exception_chain.h"
#include "game/runtime/thread_record.h"
#include "game/runtime/thread_exception_handlers.h"

namespace nfs::runtime {
namespace {

volatile ThreadRecord& CurrentThread() {
    return *ThreadRecord::Current();
}

template <class T>
T* Hold(T* pointer) {
    // A callback may replace the caller's home. Subsequent stages use this
    // already selected object, rather than reloading that home.
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}

volatile ExceptionChainNode& Node(ExceptionChainNode* node) {
    return *node;
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer))
ExceptionChainNode* ActiveExceptionChain::Link(ExceptionChainNode* node,
                                               void* value) {
    node = Hold(node);
    Node(node).value = value;
    Node(node).next = CurrentThread().activeExceptionChain;
    CurrentThread().activeExceptionChain = node;
    return node;
}

__attribute__((noipa, force_align_arg_pointer))
int ActiveExceptionChain::IsAbsentIncoming(void* const volatile* input) {
    ExceptionChainNode* node = CurrentThread().activeExceptionChain;
    if (node == nullptr) {
        return 1;
    }
    void* const wanted = *input;
    do {
        if (Node(node).value == wanted) {
            return 0;
        }
        node = Node(node).next;
    } while (node != nullptr);
    return 1;
}

__attribute__((noipa, force_align_arg_pointer))
void ActiveExceptionChain::UnlinkIncoming(
    ExceptionChainNode* const volatile* input) {
    volatile ThreadRecord& initial = CurrentThread();
    ExceptionChainNode* const node = Hold(*input);
    if (node == initial.activeExceptionChain) {
        volatile ThreadRecord& publication = CurrentThread();
        publication.activeExceptionChain = Node(node).next;
        return;
    }
    ExceptionChainNode* walk = CurrentThread().activeExceptionChain;
    // Native assumes a head on this path; no new empty-chain fallback.
    ExceptionChainNode* next = Node(walk).next;
    while (next != nullptr) {
        next = Node(walk).next;
        if (next == node) {
            Node(walk).next = Node(node).next;
            return;
        }
        walk = next;
        next = Node(walk).next;
    }
    ThreadExceptionHandlers::Inconsistency();
}
}  // namespace nfs::runtime
