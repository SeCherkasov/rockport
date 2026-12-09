#include "game/runtime/exceptions/exception_catch_object.h"
#include "game/runtime/exceptions/exception_type_metadata.h"
#include "game/runtime/thread_exception_handlers.h"
#include "game/memory/byte_memory.h"
#include "platform/native_catch_frame.h"
#include "platform/address_access.h"
#include <cstdint>

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) Handler {
    unsigned flags;
    void* descriptor;
    unsigned displacement;
};
struct __attribute__((may_alias)) TypeName {
    unsigned unk_00[2];
    signed char firstCharacter;
};
struct __attribute__((may_alias)) ExceptionObject {
    unsigned unk_00[6];
    void* object;
};
struct __attribute__((may_alias)) Catchable {
    unsigned flags;
    void* descriptor;
    ExceptionMemberDisplacement adjustment;
    unsigned size;
    void* constructor;
};
struct __attribute__((may_alias)) PointerValue { void* value; };
static_assert(offsetof(Handler, descriptor) == 4);
static_assert(offsetof(Handler, displacement) == 8);
static_assert(offsetof(TypeName, firstCharacter) == 8);
static_assert(offsetof(ExceptionObject, object) == 24);
static_assert(offsetof(Catchable, adjustment) == 8);
static_assert(offsetof(Catchable, size) == 20);
static_assert(offsetof(Catchable, constructor) == 24);
template<class T> volatile T& View(void* value) {
    return *static_cast<volatile T*>(value);
}
const ExceptionMemberDisplacement* Adjustment(volatile CatchObjectArguments& input) {
    return &static_cast<const Catchable*>(input.catchable)->adjustment;
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
int ExceptionCatchObject::PrepareIncoming(
    volatile CatchObjectArguments* input, void** destination) {
    if (View<Handler>(input->handler).descriptor == nullptr) return 0;
    if (View<TypeName>(View<Handler>(input->handler).descriptor).firstCharacter
        == 0) return 0;
    if (View<Handler>(input->handler).displacement == 0 &&
        (View<Handler>(input->handler).flags & 0x80000000u) == 0) return 0;
    if ((View<Handler>(input->handler).flags & 0x80000000u) != 0) {
        *destination = input->registration;
    } else {
        const unsigned displacement = View<Handler>(input->handler).displacement;
        *destination = reinterpret_cast<void*>(
            reinterpret_cast<std::uintptr_t>(input->registration) +
            displacement + 12u);
    }
    return 1;
}

bool ExceptionCatchObject::CheckStorage(
    volatile CatchObjectArguments& input, void* destination) {
    void* const object = View<ExceptionObject>(input.exception).object;
    if (!platform::CanReadAddressRange(object, 1u)) return false;
    return platform::CanWriteAddressRange(destination, 1u);
}

void ExceptionCatchObject::CopyReference(
    volatile CatchObjectArguments& input, void* destination) {
    View<PointerValue>(destination).value =
        View<ExceptionObject>(input.exception).object;
    const ExceptionMemberDisplacement* const adjustment = Adjustment(input);
    void* const object = View<PointerValue>(destination).value;
    void* const adjusted = ExceptionMemberDisplacement::Adjust(
        static_cast<char*>(object), adjustment);
    View<PointerValue>(destination).value = adjusted;
}

void ExceptionCatchObject::CopySimple(
    volatile CatchObjectArguments& input, void* destination) {
    const unsigned count = View<Catchable>(input.catchable).size;
    void* const object = View<ExceptionObject>(input.exception).object;
    memory::Copy(destination, object, count);
    if (View<Catchable>(input.catchable).size == 4u &&
        View<PointerValue>(destination).value != nullptr) {
        const ExceptionMemberDisplacement* const adjustment = Adjustment(input);
        void* const objectPointer = View<PointerValue>(destination).value;
        void* const adjusted = ExceptionMemberDisplacement::Adjust(
            static_cast<char*>(objectPointer), adjustment);
        View<PointerValue>(destination).value = adjusted;
    }
}

void ExceptionCatchObject::CopyAdjusted(
    volatile CatchObjectArguments& input, void* destination) {
    unsigned count = View<Catchable>(input.catchable).size;
    // Native pushes this count before the adjustment callback.
    asm volatile("" : "+r"(count) : : "memory");
    const ExceptionMemberDisplacement* const adjustment = Adjustment(input);
    void* const object = View<ExceptionObject>(input.exception).object;
    void* const adjusted = ExceptionMemberDisplacement::Adjust(
        static_cast<char*>(object), adjustment);
    memory::Copy(destination, adjusted, count);
}

void ExceptionCatchObject::CopyConstructed(
    volatile CatchObjectArguments& input, void* destination) {
    void* const constructor = View<Catchable>(input.catchable).constructor;
    if (ThreadExceptionHandlers::IsValidCodePointer(constructor) == 0) {
        ThreadExceptionHandlers::Inconsistency();
        return;
    }
    if ((View<Catchable>(input.catchable).flags & 4u) != 0) {
        const ExceptionMemberDisplacement* const adjustment = Adjustment(input);
        void* const object = View<ExceptionObject>(input.exception).object;
        void* const adjusted = ExceptionMemberDisplacement::Adjust(
            static_cast<char*>(object), adjustment);
        void* const freshConstructor = View<Catchable>(input.catchable).constructor;
        platform::InvokeCxxExceptionVirtualBaseCopyConstructor(
            destination, freshConstructor, adjusted, 1);
    } else {
        const ExceptionMemberDisplacement* const adjustment = Adjustment(input);
        void* const object = View<ExceptionObject>(input.exception).object;
        void* const adjusted = ExceptionMemberDisplacement::Adjust(
            static_cast<char*>(object), adjustment);
        void* const freshConstructor = View<Catchable>(input.catchable).constructor;
        platform::InvokeCxxExceptionCopyConstructor(
            destination, freshConstructor, adjusted);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void ExceptionCatchObject::CopyIncoming(
    volatile CatchObjectArguments* input, void* destination) {
    // The destination belongs to the parent's native local, not a late home.
    asm volatile("" : "+r"(destination) : : "memory");
    if ((View<Handler>(input->handler).flags & 8u) != 0) {
        if (CheckStorage(*input, destination)) CopyReference(*input, destination);
        else ThreadExceptionHandlers::Inconsistency();
    } else if ((View<Catchable>(input->catchable).flags & 1u) != 0) {
        if (CheckStorage(*input, destination)) CopySimple(*input, destination);
        else ThreadExceptionHandlers::Inconsistency();
    } else if (View<Catchable>(input->catchable).constructor == nullptr) {
        if (CheckStorage(*input, destination)) CopyAdjusted(*input, destination);
        else ThreadExceptionHandlers::Inconsistency();
    } else {
        if (CheckStorage(*input, destination)) CopyConstructed(*input, destination);
        else ThreadExceptionHandlers::Inconsistency();
    }
}

__attribute__((noipa, force_align_arg_pointer))
void ExceptionCatchObject::TerminateCopyFault() {
    ThreadExceptionHandlers::Terminate();
}
}  // namespace nfs::runtime
