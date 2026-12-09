#pragma once
#include "core/original.h"
#include <type_traits>
#include <cstddef>

namespace nfs::frontend {

unsigned RememberDialogReply(unsigned message);
struct FEngine;
struct FEPackage;

// Package requests belong to the controller prefix; argument views borrow the
// original stack cells so callbacks can change words not yet consumed.
struct ScreenPackageStack {
    FEngine* engine;
    static ScreenPackageStack* Current();
    enum class OpenKind { Push, Switch };
    static FEPackage* FindPackage(const ScreenPackageStack* stack, const char* name);
    static FEPackage* FindCurrentPackage(const char* name);
    struct OpenArguments {
        volatile unsigned* cells;
        const char* Name() const;
        void* Payload() const;
        void* Extra() const;
        unsigned char SuppressBackground() const;
    };
    unsigned OpenBorrowed(OpenKind kind, OpenArguments arguments);
    unsigned PopBorrowed(volatile unsigned* count);
    unsigned Pop(int count);
    FEPackage* PushUncontrolledPackage(const char* name, unsigned char mode);
    unsigned char PopUncontrolledPackage(const char* name);
    template<class Value> static unsigned Word(Value value) {
        if constexpr (std::is_same_v<Value, std::nullptr_t>) return 0;
        else if constexpr (std::is_pointer_v<Value>) return reinterpret_cast<unsigned>(value);
        else return static_cast<unsigned>(value);
    }
    template<class Self, class Name, class Payload, class Extra, class Quiet>
    static unsigned Push(Self self, Name name, Payload payload, Extra extra, Quiet quiet) {
        return OpenWords(OpenKind::Push, Word(self), Word(name), Word(payload), Word(extra), Word(quiet));
    }
    template<class Self, class Name, class Payload, class Extra, class Quiet>
    static unsigned Switch(Self self, Name name, Payload payload, Extra extra, Quiet quiet) {
        return OpenWords(OpenKind::Switch, Word(self), Word(name), Word(payload), Word(extra), Word(quiet));
    }
    template<class Self> static unsigned Pop(Self self, int count) {
        return reinterpret_cast<ScreenPackageStack*>(Word(self))->Pop(count);
    }
    template<class Reply, class... Parameters>
    static Reply ResultType(Reply (NFS_THISCALL *)(Parameters...));
    template<class Signature>
    using Result = decltype(ResultType(static_cast<Signature*>(nullptr)));
    // Existing typed call packets retain their declared return width. This
    // adapter only transports the owner's physical reply to that caller type.
    template<class Signature, class... Args>
    static Result<Signature> PushAs(Args... args) {
        return ReplyAs<Result<Signature>>(Push(args...));
    }
    template<class Signature, class... Args>
    static Result<Signature> SwitchAs(Args... args) {
        return ReplyAs<Result<Signature>>(Switch(args...));
    }
    template<class Signature, class... Args>
    static Result<Signature> PopAs(Args... args) {
        return ReplyAs<Result<Signature>>(Pop(args...));
    }
private:
    template<class Reply> static Reply ReplyAs(unsigned word) {
        if constexpr (std::is_void_v<Reply>) return;
        else if constexpr (std::is_pointer_v<Reply>) return reinterpret_cast<Reply>(word);
        else return static_cast<Reply>(word);
    }
    static unsigned OpenWords(OpenKind kind, unsigned self, unsigned name,
                              unsigned payload, unsigned extra, unsigned quiet) {
        volatile unsigned cells[4] = {name, payload, extra, quiet};
        return reinterpret_cast<ScreenPackageStack*>(self)->OpenBorrowed(kind, {cells});
    }
    FEngine* CurrentEngine() const;
    void RaiseBackground(const char* name, OpenArguments arguments, int mode);
    static void Remember(const char* name, void* payload);
    static unsigned ActivateInput(bool allowMissing);
    static unsigned DeactivateInput();
};

namespace screen_stack_entries {
// These entries also serve callers that retain their original assembly frames.
FEPackage* NFS_THISCALL PushUncontrolled(void*, const char*, unsigned) asm("nfs_screen_stack_push_uncontrolled");
unsigned char NFS_THISCALL PopUncontrolled(void*, const char*) asm("nfs_screen_stack_pop_uncontrolled");
unsigned NFS_THISCALL Push(void*, const void*, void*, void*, unsigned) asm("nfs_screen_stack_push");
unsigned NFS_THISCALL Switch(void*, const void*, void*, void*, unsigned) asm("nfs_screen_stack_switch");
unsigned NFS_THISCALL Pop(void*, int) asm("nfs_screen_stack_pop");
}
}  // namespace nfs::frontend
