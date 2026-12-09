#include "game/runtime/exceptions/exception_object.h"
#include "game/stl/original_data/low_rdata.h"

#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/fast_memory.h"
#include "game/string/byte_string.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/stl/original_data/objects.h"

#include <new>

namespace nfs::runtime {
ExceptionObject* ExceptionObject::InitializeAllocationFailure(const char* const* source) {
    InitializeOwned(source);
    vtable = NFS_AT(rdata_008B80D8,
        offsetof(::nfs::copy::Rdata_008B80D8, field_24));
    return this;
}

namespace {
unsigned BaseVtable() {
    return NFS_AT(rdata_008B8054,
        __builtin_offsetof(::nfs::copy::Rdata_008B8054, field_7C));
}
unsigned MessageVtable() {
    return NFS_AT(rdata_008BF27C,
        __builtin_offsetof(::nfs::copy::Rdata_008BF27C, field_20));
}

void PublishDerivedMessageTable(MessageException& object, MessageExceptionKind kind) {
    volatile unsigned& table = object.base.vtable;
    switch (kind) {
    case MessageExceptionKind::LogicError:
        break;
    case MessageExceptionKind::LengthError:
        table = NFS_AT(rdata_008BF27C, offsetof(copy::Rdata_008BF27C, field_14));
        break;
    case MessageExceptionKind::OutOfRange:
        table = NFS_AT(rdata_008BF2A4, offsetof(copy::Rdata_008BF2A4, field_1C));
        break;
    }
}

struct MessageConstruction {
    MessageException* object;
    const str::GameString* source;
    bool baseArmed;
};

void ReleaseBaseAfterFailure(void* payload) {
    auto& construction = *static_cast<MessageConstruction*>(payload);
    if (construction.baseArmed) {
        construction.baseArmed = false;
        // FuncInfo 8c9ae0 invokes base destructor 7c5880 via 868660.
        // The original cleanup does not destroy the embedded string.
        construction.object->base.Destroy();
    }
}

void ConstructMessage(void* payload) {
    auto& construction = *static_cast<MessageConstruction*>(payload);
    MessageException* const object = construction.object;
    object->base.Initialize();
    object->base.vtable = MessageVtable();
    object->message.size = 0;
    object->message.capacity = 15;
    // State 0 is armed at 432d8a, before the inline terminator store.
    construction.baseArmed = true;
    object->message.storage.inlineText[0] = '\0';
    object->message.AssignSlice(construction.source, 0, ~0u);
    construction.baseArmed = false;
}

struct MessageCopy {
    MessageConstruction construction;
    const MessageException* source;
};

void CopyMessage(void* payload) {
    auto& copy = *static_cast<MessageCopy*>(payload);
    auto& construction = copy.construction;
    MessageException* const object = construction.object;
    object->base.CopyFrom(&copy.source->base);
    object->base.vtable = MessageVtable();
    object->message.capacity = 15;
    object->message.size = 0;
    // 433e94 arms only the completed base, before copying the string.
    construction.baseArmed = true;
    object->message.storage.inlineText[0] = '\0';
    object->message.AssignSlice(&copy.source->message, 0, ~0u);
    construction.baseArmed = false;
}

void ReleaseCopiedBaseAfterFailure(void* payload) {
    auto& copy = *static_cast<MessageCopy*>(payload);
    ReleaseBaseAfterFailure(&copy.construction);
}

void DestroyMessage(void* payload) {
    auto& destruction = *static_cast<MessageConstruction*>(payload);
    MessageException* const object = destruction.object;
    object->base.vtable = MessageVtable();
    const unsigned capacity = object->message.capacity;
    // 42e109 arms the base after capturing the string capacity.
    destruction.baseArmed = true;
    if (capacity >= 16) {
        char* const text = object->message.storage.heapText;
        if (text != nullptr) {
            memory::FastMem::Global().Free(text, capacity + 1u,
                reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
        }
    }
    object->message.capacity = 15;
    object->message.size = 0;
    object->message.storage.inlineText[0] = '\0';
    destruction.baseArmed = false;
    object->base.Destroy();
}
}  // namespace

ExceptionObject* ExceptionObject::Initialize() {
    vtable = BaseVtable();
    text = nullptr;
    ownsText = 0;
    return this;
}

ExceptionObject* ExceptionObject::CopyFrom(const ExceptionObject* source) {
    vtable = BaseVtable();
    ownsText = source->ownsText;
    if (ownsText != 0) {
        const unsigned length = str::bytes::Length(source->text);
        text = static_cast<char*>(memory::runtime::Allocate(length + 1u));
        if (text != nullptr) {
            str::bytes::Copy(const_cast<char*>(text), source->text);
        }
    } else {
        text = source->text;
    }
    return this;
}

ExceptionObject* ExceptionObject::InitializeOwned(const char* const* source) {
    vtable = BaseVtable();
    const unsigned size = str::bytes::Length(*source) + 1u;
    text = static_cast<char*>(memory::runtime::Allocate(size));
    if (text != nullptr) {
        // 7c5799 reloads the source slot after allocation callbacks.
        str::bytes::Copy(const_cast<char*>(text), *source);
    }
    ownsText = 1;
    return this;
}

const char* ExceptionObject::Message() const {
    return text != nullptr ? text
        : reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B80D8));
}

void ExceptionObject::Destroy() {
    vtable = BaseVtable();
    if (ownsText != 0) {
        ::nfs::memory::runtime::Release(const_cast<char*>(text));
    }
}

// The native throw records own their unwind procedure and catch type list.
const void* MessageException::LengthErrorThrowInfo() {
    return reinterpret_cast<const void*>(
        NFS_AT(rdata_008C9C44, offsetof(copy::Rdata_008C9C44, unk_64)));
}

const void* MessageException::OutOfRangeThrowInfo() {
    return reinterpret_cast<const void*>(
        NFS_AT(rdata_008C9F4C, offsetof(copy::Rdata_008C9F4C, unk_2C)));
}

const char* MessageException::Message() const {
    return message.Data();
}

MessageException* MessageException::Construct(void* storage,
        const str::GameString* source, MessageExceptionKind kind) {
    auto* const object = new (storage) MessageException;
    object->Initialize(source);
    PublishDerivedMessageTable(*object, kind);
    return object;
}

MessageException* MessageException::Initialize(const str::GameString* source) {
    MessageConstruction construction{this, source, false};
    platform::RunWithRuntimeCleanup(
        ConstructMessage, ReleaseBaseAfterFailure, &construction);
    return this;
}

MessageException* MessageException::ConstructCopy(
        void* storage, const MessageException* source, MessageExceptionKind kind) {
    auto* const object = new (storage) MessageException;
    object->CopyFrom(source);
    PublishDerivedMessageTable(*object, kind);
    return object;
}

MessageException* MessageException::CopyFrom(const MessageException* source) {
    MessageCopy copy{{this, nullptr, false}, source};
    platform::RunWithRuntimeCleanup(CopyMessage, ReleaseCopiedBaseAfterFailure, &copy);
    return this;
}

void MessageException::Destroy(MessageExceptionKind kind) {
    // 432DF0/432E40 publish the derived table before 42E0E0 handles the base.
    PublishDerivedMessageTable(*this, kind);
    MessageConstruction destruction{this, nullptr, false};
    platform::RunWithRuntimeCleanup(DestroyMessage, ReleaseBaseAfterFailure, &destruction);
}

}  // namespace nfs::runtime
