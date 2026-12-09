#pragma once
#include <cstddef>
#include <type_traits>
#include "core/original.h"

namespace nfs::frontend {
// The published descriptor at 8F5128. Unnamed words retain their file layout.
struct DialogDescriptor {
    char caption[0x200];
    unsigned kind;
    unsigned char unk_204[0x24];
    const char* packageName;
    unsigned char unk_22c[6];
    unsigned char literalDialog;
    unsigned char unk_233[5];
    unsigned ownerToken;
    unsigned unk_23c;
};
static_assert(sizeof(DialogDescriptor) == 0x240);
static_assert(offsetof(DialogDescriptor, packageName) == 0x228);
static_assert(offsetof(DialogDescriptor, literalDialog) == 0x232);
static_assert(offsetof(DialogDescriptor, ownerToken) == 0x238);

class OwnedDialogSession {
public:
    __attribute__((always_inline)) static DialogDescriptor& Published() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return published_;
#else
        return *reinterpret_cast<DialogDescriptor*>(0x008f5128u);
#endif
    }
    static void* Show(void* descriptor);
    static unsigned Dismiss(void* owner);
    static unsigned Resolve(unsigned ownerToken);
    template<class T> static unsigned Word(T value) {
        if constexpr (std::is_same_v<T, std::nullptr_t>) return 0;
        else if constexpr (std::is_pointer_v<T>) return reinterpret_cast<unsigned>(value);
        else return static_cast<unsigned>(value);
    }
    template<class T> static unsigned Dismiss(T owner) {
        return Dismiss(reinterpret_cast<void*>(Word(owner)));
    }
    template<class T> static unsigned Resolve(T owner) { return Resolve(Word(owner)); }
    template<class Signature, class T> static auto ResolveAs(T owner) {
        using Reply = decltype(Result(static_cast<Signature*>(nullptr)));
        unsigned result = Resolve(Word(owner));
        if constexpr (std::is_pointer_v<Reply>) return reinterpret_cast<Reply>(result);
        else return static_cast<Reply>(result);
    }
    template<class Signature, class T> static auto ShowAs(T descriptor) {
        using Reply = decltype(Result(static_cast<Signature*>(nullptr)));
        void* result = Show(reinterpret_cast<void*>(Word(descriptor)));
        if constexpr (std::is_void_v<Reply>) return;
        else if constexpr (std::is_pointer_v<Reply>) return reinterpret_cast<Reply>(result);
        else return static_cast<Reply>(reinterpret_cast<unsigned>(result));
    }
private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static DialogDescriptor published_;
#endif
    template<class Reply, class... Args> static Reply Result(Reply(*)(Args...));
    static void NormalizePackage(DialogDescriptor* descriptor);
    static void Publish(DialogDescriptor* descriptor);
    static void OpenPublished();
};
namespace owned_dialog_entries {
void* Show(void* descriptor) asm("nfs_owned_dialog_show");
unsigned Dismiss(void* owner) asm("nfs_owned_dialog_dismiss");
unsigned Resolve(unsigned ownerToken) asm("nfs_owned_dialog_resolve");
}
}  // namespace nfs::frontend
