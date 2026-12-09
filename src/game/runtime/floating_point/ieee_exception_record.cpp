#include "game/runtime/floating_point/ieee_exception_record.h"
#include "platform/native_exception.h"

namespace nfs::runtime {
namespace {
// 0x007DABE0 observes pending exceptions before storing the word.
int ReadStatusWord() {
    short status;
    asm volatile("fstsw %0" : "=m"(status) : : "memory");
    return status;
}

// 0x007DABF0 takes the nonwaiting snapshot before clearing exceptions.
void ClearStatusWord() {
    short status;
    asm volatile("fnstsw %0\n\tfnclex" : "=m"(status) : : "memory");
}

unsigned Unmasked(const volatile unsigned* control, unsigned bit) {
    return (*control & bit) == 0u ? 1u : 0u;
}

void CarryDouble(volatile double* destination, const volatile double* source) {
    // Keep the native x87 load/store, including signaling-value conversion.
    asm volatile("fldl %1\n\tfstpl %0"
                 : "=m"(*destination) : "m"(*source) : "memory");
}
}  // namespace

void IeeeExceptionRecord::BuildCause(const volatile IeeeRecordArguments* args,
                                     volatile IeeeRecordFrame* frame) {
    args->record->raised = 0u;
    args->record->enabled = 0u;
    args->record->sticky = 0u;

    if ((args->exceptions & 0x10u) != 0u) {
        frame->exceptionCode = 0xc000008fu;
        args->record->raised |= 0x1u;
    }
    if ((args->exceptions & 0x2u) != 0u) {
        frame->exceptionCode = 0xc0000093u;
        args->record->raised |= 0x2u;
    }
    if ((args->exceptions & 0x1u) != 0u) {
        frame->exceptionCode = 0xc0000091u;
        args->record->raised |= 0x4u;
    }
    if ((args->exceptions & 0x4u) != 0u) {
        frame->exceptionCode = 0xc000008eu;
        args->record->raised |= 0x8u;
    }
    if ((args->exceptions & 0x8u) != 0u) {
        frame->exceptionCode = 0xc0000090u;
        args->record->raised |= 0x10u;
    }
}

void IeeeExceptionRecord::BuildControlState(
    const volatile IeeeRecordArguments* args, volatile IeeeRecordFrame* frame) {
    args->record->enabled =
        (args->record->enabled & 0xffffffefu) | (Unmasked(args->control, 0x1u) << 4);
    args->record->enabled =
        (args->record->enabled & 0xfffffff7u) | (Unmasked(args->control, 0x4u) << 3);
    args->record->enabled =
        (args->record->enabled & 0xfffffffbu) | (Unmasked(args->control, 0x8u) << 2);
    args->record->enabled =
        (args->record->enabled & 0xfffffffdu) | (Unmasked(args->control, 0x10u) << 1);
    args->record->enabled =
        (args->record->enabled & 0xfffffffeu) | Unmasked(args->control, 0x20u);

    frame->status = static_cast<unsigned>(ReadStatusWord());
    if ((frame->status & 0x1u) != 0u) {
        args->record->sticky |= 0x10u;
    }
    if ((frame->status & 0x4u) != 0u) {
        args->record->sticky |= 0x8u;
    }
    if ((frame->status & 0x8u) != 0u) {
        args->record->sticky |= 0x4u;
    }
    if ((frame->status & 0x10u) != 0u) {
        args->record->sticky |= 0x2u;
    }
    if ((frame->status & 0x20u) != 0u) {
        args->record->sticky |= 0x1u;
    }

    frame->rounding = *args->control & 0xc00u;
    switch (frame->rounding) {
        case 0xc00u:
            args->record->attributes |= 0x3u;
            break;
        case 0x800u:
            args->record->attributes =
                (args->record->attributes & 0xfffffffcu) | 0x2u;
            break;
        case 0x400u:
            args->record->attributes =
                (args->record->attributes & 0xfffffffcu) | 0x1u;
            break;
        case 0x0u:
            args->record->attributes &= 0xfffffffcu;
            break;
        default:
            break;
    }

    frame->precision = *args->control & 0x300u;
    switch (frame->precision) {
        case 0x0u:
            args->record->attributes =
                (args->record->attributes & 0xffffffe3u) | 0x8u;
            break;
        case 0x200u:
            args->record->attributes =
                (args->record->attributes & 0xffffffe3u) | 0x4u;
            break;
        case 0x300u:
            args->record->attributes &= 0xffffffe3u;
            break;
        default:
            break;
    }

    args->record->attributes =
        (args->record->attributes & 0xfffe001fu) | ((args->opcode & 0xfffu) << 5);
}

void IeeeExceptionRecord::AttachValues(const volatile IeeeRecordArguments* args) {
    args->record->operandKind |= 1u;
    args->record->operandKind = (args->record->operandKind & 0xffffffe1u) | 2u;
    volatile double* const operandDestination = &args->record->operand;
    const volatile double* const operandSource = args->operand;
    CarryDouble(operandDestination, operandSource);

    args->record->resultKind |= 1u;
    args->record->resultKind = (args->record->resultKind & 0xffffffe1u) | 2u;
    volatile double* const resultDestination = &args->record->result;
    const volatile double* const resultSource = args->result;
    CarryDouble(resultDestination, resultSource);
}

unsigned IeeeExceptionRecord::Recover(const volatile IeeeRecordArguments* args,
                                      volatile IeeeRecordFrame* frame) {
    if (((args->record->enabled >> 4) & 1u) != 0u) {
        *args->control &= 0xfffffffeu;
    }
    if (((args->record->enabled >> 3) & 1u) != 0u) {
        *args->control &= 0xfffffffbu;
    }
    if (((args->record->enabled >> 2) & 1u) != 0u) {
        *args->control &= 0xfffffff7u;
    }
    if (((args->record->enabled >> 1) & 1u) != 0u) {
        *args->control &= 0xffffffefu;
    }
    if ((args->record->enabled & 1u) != 0u) {
        *args->control &= 0xffffffdfu;
    }

    frame->replyRounding = args->record->attributes & 0x3u;
    switch (frame->replyRounding) {
        case 0x0u:
            *args->control &= 0xfffff3ffu;
            break;
        case 0x1u:
            *args->control = (*args->control & 0xfffff3ffu) | 0x400u;
            break;
        case 0x2u:
            *args->control = (*args->control & 0xfffff3ffu) | 0x800u;
            break;
        case 0x3u:
            *args->control = (*args->control & 0xfffff3ffu) | 0xc00u;
            break;
        default:
            break;
    }

    frame->replyPrecision = (args->record->attributes >> 2) & 0x7u;
    unsigned answer = frame->replyPrecision;
    switch (answer) {
        case 0x0u: {
            const unsigned value = (*args->control & 0xfffff3ffu) | 0x300u;
            volatile unsigned* const destination = args->control;
            *destination = value;
            answer = reinterpret_cast<unsigned>(destination);
            break;
        }
        case 0x1u: {
            const unsigned value = (*args->control & 0xfffff3ffu) | 0x200u;
            volatile unsigned* const destination = args->control;
            *destination = value;
            answer = reinterpret_cast<unsigned>(destination);
            break;
        }
        case 0x2u: {
            const unsigned value = *args->control & 0xfffff3ffu;
            volatile unsigned* const destination = args->control;
            *destination = value;
            answer = reinterpret_cast<unsigned>(destination);
            break;
        }
        default:
            break;
    }

    // The native tail loads the original result home before the fresh record.
    volatile double* const destination = args->result;
    const volatile double* const source = &args->record->result;
    CarryDouble(destination, source);
    return answer;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned IeeeExceptionRecord::RaiseIncoming(
    const volatile IeeeRecordArguments* args, volatile IeeeRecordFrame* frame,
    unsigned originalExceptionCode) {
    // Only flagged causes overwrite this native parent word; no fallback code.
    frame->exceptionCode = originalExceptionCode;
    BuildCause(args, frame);
    BuildControlState(args, frame);
    AttachValues(args);
    ClearStatusWord();
    const unsigned code = frame->exceptionCode;
    // The handler receives the actual first caller home, not a copied array.
    platform::RaiseNativeException(
        code, 0u, 1u, const_cast<const IeeeRecordArguments*>(args));
    return Recover(args, frame);
}
}  // namespace nfs::runtime
