#pragma once
#include <cstddef>
namespace nfs::net {
// Sixteen function/context pairs used by the network polling service.
struct __attribute__((may_alias)) CallbackRegistry {
    // The native dispatcher also supplies a trailing tick word. The reporting
    // callback consumes only the context and leaves both words to the caller.
    using Function = int(void* context);

    struct Entry {
        Function* volatile function;
        void* volatile context;
    };
    Entry entries[16];
    __attribute__((noipa, force_align_arg_pointer)) static int Add(Function* function, void* context);
    __attribute__((noipa, force_align_arg_pointer)) static int Remove(Function* function, void* context);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Clear();
    // Empty traversal preserves incoming EAX; callbacks receive the entry in ESI.
    __attribute__((naked)) static unsigned Run();
    __attribute__((naked, noipa)) static unsigned Poll();
private:
    static CallbackRegistry& Shared();
};
static_assert(sizeof(CallbackRegistry::Entry) == 8 &&
    offsetof(CallbackRegistry::Entry, context) == 4 && sizeof(CallbackRegistry) == 128);
}  // namespace nfs::net
