#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/string/game_string.h"

#define NFS_CONSTRUCT_LOGIC_ERROR_SYMBOL "nfs_construct_logic_error"

namespace nfs::runtime {

// Exception payloads retain their game layout while host cleanup scopes
// control construction failures. No implicit destructor changes raw copies.
struct ExceptionObject {
    unsigned vtable;
    const char* text;
    int ownsText;

    ExceptionObject* Initialize();
    ExceptionObject* InitializeOwned(const char* const* source);
    ExceptionObject* InitializeAllocationFailure(const char* const* source);
    ExceptionObject* CopyFrom(const ExceptionObject* source);
    const char* Message() const;
    void Destroy();
};

// These three native types share the same object layout and construction.
enum class MessageExceptionKind { LogicError, LengthError, OutOfRange };

struct MessageException {
    ExceptionObject base;
    str::GameString message;

    static MessageException* Construct(void* storage, const str::GameString* source,
        MessageExceptionKind kind = MessageExceptionKind::LogicError);
    static MessageException* ConstructCopy(void* storage, const MessageException* source,
        MessageExceptionKind kind = MessageExceptionKind::LogicError);
    static const void* LengthErrorThrowInfo();
    static const void* OutOfRangeThrowInfo();
    const char* Message() const;
    MessageException* Initialize(const str::GameString* source);
    MessageException* CopyFrom(const MessageException* source);
    void Destroy(MessageExceptionKind kind = MessageExceptionKind::LogicError);
};

MessageException* NFS_THISCALL ConstructLogicErrorEntry(
    void* storage, const str::GameString* source)
    __asm__(NFS_CONSTRUCT_LOGIC_ERROR_SYMBOL);

static_assert(sizeof(ExceptionObject) == 0x0c);
static_assert(offsetof(ExceptionObject, text) == 4);
static_assert(offsetof(ExceptionObject, ownsText) == 8);
static_assert(offsetof(MessageException, message) == 0x0c);
static_assert(offsetof(MessageException, message) + offsetof(str::GameString, size) == 0x20);
static_assert(offsetof(MessageException, message) + offsetof(str::GameString, capacity) == 0x24);
static_assert(sizeof(MessageException) == 0x28);

}  // namespace nfs::runtime
