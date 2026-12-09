#include "core/hook.h"

namespace nfs {
namespace {

unsigned g_registered = 0;

// The list is built at static initialization, so its head lives inside a
// function -- otherwise the initialization order of global objects is
// undefined and some of the registrations would be lost.
HookRegistration*& ListHead() {
    static HookRegistration* head = nullptr;
    return head;
}

}  // namespace

HookRegistration::HookRegistration(Address original, const void* replacement,
                                   const char* name)
    : original_(original), replacement_(replacement), name_(name),
      next_(ListHead()) {
    // In no particular order: both lookups below walk the whole list.
    ListHead() = this;
    ++g_registered;
}

bool OwnerOfOurCode(const void* address, Address* original, const char** name) {
    const unsigned char* const target = static_cast<const unsigned char*>(address);
    const HookRegistration* best = nullptr;
    const unsigned char* best_code = nullptr;
    for (const HookRegistration* hook = ListHead(); hook != nullptr;
         hook = hook->next_) {
        const unsigned char* const code =
            static_cast<const unsigned char*>(hook->replacement_);
        if (code <= target && (best == nullptr || code > best_code)) {
            best = hook;
            best_code = code;
        }
    }
    if (best == nullptr) {
        return false;
    }
    *original = best->original_;
    *name = best->name_;
    return true;
}

bool OwnerOfGameCode(Address address, Address* original, const char** name) {
    const HookRegistration* best = nullptr;
    for (const HookRegistration* hook = ListHead(); hook != nullptr;
         hook = hook->next_) {
        if (hook->original_ <= address &&
            (best == nullptr || hook->original_ > best->original_)) {
            best = hook;
        }
    }
    if (best == nullptr) {
        return false;
    }
    *original = best->original_;
    *name = best->name_;
    return true;
}

unsigned RegisteredCount() { return g_registered; }

}  // namespace nfs
