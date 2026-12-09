#include "game/runtime/exceptions/exception_object.h"

#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
void* NFS_THISCALL ConstructAllocationFailure(void* self, const char* message) {
    // The owned-text constructor receives the physical incoming pointer cell.
    const char* const* source;
    asm volatile("leal %1,%0" : "=r"(source) : "m"(message) : "memory");
    return static_cast<ExceptionObject*>(self)->InitializeAllocationFailure(source);
}

MessageException* NFS_THISCALL ConstructLogicErrorEntry(
        void* storage, const str::GameString* source) {
    return MessageException::Construct(storage, source, MessageExceptionKind::LogicError);
}

namespace {
enum class ExceptionKind { Base, BadCast, BadTypeId, NonRttiObject };
using ExceptionVtables = copy::Rdata_008B80D8;

template <ExceptionKind Kind>
__attribute__((noipa, force_align_arg_pointer))
ExceptionObject* DeleteException(ExceptionObject* object, const volatile unsigned char* flags) {
    // 0x7C5970, 0x7C5A20 and 0x7C5AD0 publish the derived tables before
    // the base destructor replaces them.
    volatile unsigned& table = object->vtable;
    if constexpr (Kind == ExceptionKind::BadCast) {
        table = NFS_AT(rdata_008B80D8, offsetof(ExceptionVtables, field_18));
    } else if constexpr (Kind != ExceptionKind::Base) {
        if constexpr (Kind == ExceptionKind::NonRttiObject) {
            table = NFS_AT(rdata_008B80D8, offsetof(ExceptionVtables, field_30));
        }
        table = NFS_AT(rdata_008B80D8, offsetof(ExceptionVtables, field_24));
    }
    object->Destroy();
    // The native destructors read the original caller's flags after destroying
    // the base. Only bit zero controls release of the outer allocation.
    if ((*flags & 1u) != 0u) memory::runtime::Release(object);
    return object;
}

template <ExceptionKind Kind>
__attribute__((naked, noipa))
ExceptionObject* NFS_THISCALL DeleteExceptionEntry(ExceptionObject*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&DeleteException<Kind>) : "memory");
}

// The native records borrow these entries for construction, copying, unwind
// and virtual deletion. Leave their thiscall signatures and addresses intact.
template <MessageExceptionKind Kind>
MessageException* NFS_THISCALL ConstructMessageEntry(
        void* storage, const str::GameString* source) {
    return MessageException::Construct(storage, source, Kind);
}

template <MessageExceptionKind Kind>
MessageException* NFS_THISCALL CopyMessageEntry(
        void* storage, const MessageException* source) {
    return MessageException::ConstructCopy(storage, source, Kind);
}

template <MessageExceptionKind Kind>
__attribute__((force_align_arg_pointer))
void NFS_THISCALL DestroyMessageEntry(MessageException* object) {
    object->Destroy(Kind);
}

template <MessageExceptionKind Kind>
__attribute__((naked, noipa, no_icf))
MessageException* NFS_THISCALL DeleteMessageEntry(MessageException*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(
        &DestroyMessageEntry<Kind>, &memory::runtime::Release);
}

ExceptionObject* NFS_THISCALL CopyExceptionEntry(
        ExceptionObject* object, const ExceptionObject* source) {
    return object->CopyFrom(source);
}

const char* NFS_THISCALL LogicErrorMessageEntry(const MessageException* object) {
    return object->Message();
}

const char* NFS_THISCALL ExceptionMessageEntry(const ExceptionObject* object) {
    return object->Message();
}

}  // namespace
}  // namespace nfs::runtime

NFS_BIND_CODE(0x00432d50, nfs::runtime::ConstructLogicErrorEntry);
NFS_DIAGNOSTIC_CODE(0x00432d50, nfs::runtime::ConstructLogicErrorEntry);
NFS_BIND_CODE(0x00432db0, nfs::runtime::ConstructMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_DIAGNOSTIC_CODE(0x00432db0, nfs::runtime::ConstructMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_BIND_CODE(0x00432e00, nfs::runtime::ConstructMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_DIAGNOSTIC_CODE(0x00432e00, nfs::runtime::ConstructMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_BIND_CODE(0x00433e50, nfs::runtime::CopyMessageEntry<nfs::runtime::MessageExceptionKind::LogicError>);
NFS_DIAGNOSTIC_CODE(0x00433e50, nfs::runtime::CopyMessageEntry<nfs::runtime::MessageExceptionKind::LogicError>);
NFS_BIND_CODE(0x00433ec0, nfs::runtime::CopyMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_DIAGNOSTIC_CODE(0x00433ec0, nfs::runtime::CopyMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_BIND_CODE(0x00434bd0, nfs::runtime::CopyMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_DIAGNOSTIC_CODE(0x00434bd0, nfs::runtime::CopyMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_BIND_CODE(0x0042e160, nfs::runtime::LogicErrorMessageEntry);
NFS_DIAGNOSTIC_CODE(0x0042e160, nfs::runtime::LogicErrorMessageEntry);
NFS_BIND_CODE(0x0042e0e0, nfs::runtime::DestroyMessageEntry<nfs::runtime::MessageExceptionKind::LogicError>);
NFS_DIAGNOSTIC_CODE(0x0042e0e0, nfs::runtime::DestroyMessageEntry<nfs::runtime::MessageExceptionKind::LogicError>);
NFS_BIND_CODE(0x00432df0, nfs::runtime::DestroyMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_DIAGNOSTIC_CODE(0x00432df0, nfs::runtime::DestroyMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_BIND_CODE(0x00432e40, nfs::runtime::DestroyMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_DIAGNOSTIC_CODE(0x00432e40, nfs::runtime::DestroyMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_BIND_CODE(0x0042e170, nfs::runtime::DeleteMessageEntry<nfs::runtime::MessageExceptionKind::LogicError>);
NFS_DIAGNOSTIC_CODE(0x0042e170, nfs::runtime::DeleteMessageEntry<nfs::runtime::MessageExceptionKind::LogicError>);
NFS_BIND_CODE(0x00432dd0, nfs::runtime::DeleteMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_DIAGNOSTIC_CODE(0x00432dd0, nfs::runtime::DeleteMessageEntry<nfs::runtime::MessageExceptionKind::LengthError>);
NFS_BIND_CODE(0x00432e20, nfs::runtime::DeleteMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_DIAGNOSTIC_CODE(0x00432e20, nfs::runtime::DeleteMessageEntry<nfs::runtime::MessageExceptionKind::OutOfRange>);
NFS_BIND_CODE(0x007c57d0, nfs::runtime::CopyExceptionEntry);
NFS_DIAGNOSTIC_CODE(0x007c57d0, nfs::runtime::CopyExceptionEntry);
NFS_BIND_CODE(0x007c58b0, nfs::runtime::ExceptionMessageEntry);
NFS_DIAGNOSTIC_CODE(0x007c58b0, nfs::runtime::ExceptionMessageEntry);
NFS_BIND_CODE(0x007c5990, nfs::runtime::ConstructAllocationFailure);
NFS_DIAGNOSTIC_CODE(0x007c5990, nfs::runtime::ConstructAllocationFailure);
NFS_BIND_CODE(0x007c5730, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::Base>);
NFS_DIAGNOSTIC_CODE(0x007c5730, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::Base>);
NFS_BIND_CODE(0x007c5910, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::BadCast>);
NFS_DIAGNOSTIC_CODE(0x007c5910, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::BadCast>);
NFS_BIND_CODE(0x007c59c0, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::BadTypeId>);
NFS_DIAGNOSTIC_CODE(0x007c59c0, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::BadTypeId>);
NFS_BIND_CODE(0x007c5a70, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::NonRttiObject>);
NFS_DIAGNOSTIC_CODE(0x007c5a70, nfs::runtime::DeleteExceptionEntry<nfs::runtime::ExceptionKind::NonRttiObject>);
