#pragma once

#include "core/target.h"
#include "core/code_binding.h"

// Optional diagnostic ownership records, independent of link-time bindings.
// NFS_BIND_CODE/NFS_BIND_ENTRY live in code_binding.h and require no registry.
// The records below describe sampled/crashing instruction pointers; they do
// not select implementations or redirect calls.

namespace nfs {

class HookRegistration {
public:
    HookRegistration(Address original, const void* replacement, const char* name);

private:
    friend bool OwnerOfOurCode(const void*, Address*, const char**);
    friend bool OwnerOfGameCode(Address, Address*, const char**);

    Address                 original_;
    const void*             replacement_;
    const char*             name_;
    const HookRegistration* next_;
};

// How many bodies are registered.
unsigned RegisteredCount();

// Which body an address inside our code belongs to: the one whose code
// starts nearest below it. Used by the sampler, which knows only an eip and
// has to turn it into a name.
//
// The answer is an approximation and says so: we know where each body
// begins but not where it ends, and the linker puts our own helpers --
// anything carrying no diagnostic record -- between them. An address inside such a
// helper is credited to the body above it. That is good enough for the
// question being asked, which is where the frame time goes.
bool OwnerOfOurCode(const void* address, Address* original, const char** name);

// The same by the original's address: the body whose original starts
// nearest below it. Says nothing about how far the body extends; the caller
// prints the distance so that can be judged.
bool OwnerOfGameCode(Address address, Address* original, const char** name);

}  // namespace nfs

// Keep this declaration beside a binding when the body should be visible to
// crash reports and the sampler. Binding alone never adds a diagnostic record.
// Short entries retain their original absence from this registry.
#define NFS_CONCAT_IMPL(a, b) a##b
#define NFS_CONCAT(a, b) NFS_CONCAT_IMPL(a, b)
#define NFS_DIAGNOSTIC_CODE(address, ...)                                    \
    static const ::nfs::HookRegistration NFS_CONCAT(g_nfs_hook_, __LINE__)(   \
        (address), reinterpret_cast<const void*>(&__VA_ARGS__), #__VA_ARGS__)
