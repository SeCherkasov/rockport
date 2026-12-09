#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/floating_point/exception_policy.h"
#include "game/runtime/diagnostics/math_errors.h"
#include "game/runtime/floating_point/exception_report.h"
#include "game/runtime/floating_point/ieee_exception_record.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace {

int ReportMode() {
    return *reinterpret_cast<volatile int*>(NFS_AT(data_00907390));
}
void CarryDouble(volatile double* destination, const volatile double* source) {
    asm volatile("fldl %1\n\tfstpl %0"
                 : "=m"(*destination) : "m"(*source) : "memory");
}
unsigned ReadSecondKind(volatile ExceptionReportStorage* record) {
    // The native parent owns this word before any C++ initialization.
    unsigned value;
    asm volatile("movl %1,%0" : "=r"(value) : "m"(record->secondKind) : "memory");
    return value;
}
}  // namespace

void FloatingPointExceptionReport::SetSecondKind(
    volatile ExceptionReportStorage* record, bool present) {
    if (present) {
        record->secondKind = ReadSecondKind(record) | 1u;
        record->secondKind = (ReadSecondKind(record) & 0xffffffe1u) | 2u;
    } else {
        record->secondKind = ReadSecondKind(record) & 0xfffffffeu;
    }
}

__attribute__((noipa, force_align_arg_pointer))
double FloatingPointExceptionReport::TwoIncoming(
    const volatile TwoReportArguments* args, volatile ValueReportFrame* frame) {
    if (::nfs::runtime::FloatingPointExceptionPolicy::SettleMasked(
            args->kind, const_cast<double*>(&args->answer), args->control) == 0) {
        SetSecondKind(&frame->record, false);
        IeeeExceptionRecord::Raise(
            const_cast<ExceptionReportStorage*>(&frame->record),
            const_cast<unsigned*>(&args->control), args->kind, args->code,
            const_cast<const double*>(&args->first),
            const_cast<double*>(&args->answer));
    }
    frame->failure = ::nfs::runtime::FloatingPointExceptionPolicy::Classify(args->kind);
    if (ReportMode() == 0 && frame->failure != 0) {
        return ::nfs::runtime::FloatingPointExceptionPolicy::DispatchMatherr(
            frame->failure, args->code, args->first,
            *reinterpret_cast<const volatile double*>(NFS_AT(sharedDoubleZero)),
            args->answer, args->control);
    }
    ::nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber(frame->failure);
    ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(args->control, 0xffff);
    return args->answer;
}

__attribute__((noipa, force_align_arg_pointer))
double FloatingPointExceptionReport::ThreeIncoming(
    const volatile ThreeReportArguments* args, volatile ValueReportFrame* frame) {
    if (::nfs::runtime::FloatingPointExceptionPolicy::SettleMasked(
            args->kind, const_cast<double*>(&args->answer), args->control) == 0) {
        SetSecondKind(&frame->record, true);
        CarryDouble(&frame->record.second, &args->second);
        IeeeExceptionRecord::Raise(
            const_cast<ExceptionReportStorage*>(&frame->record),
            const_cast<unsigned*>(&args->control), args->kind, args->code,
            const_cast<const double*>(&args->first),
            const_cast<double*>(&args->answer));
    }
    frame->failure = ::nfs::runtime::FloatingPointExceptionPolicy::Classify(args->kind);
    if (ReportMode() == 0 && frame->failure != 0) {
        return ::nfs::runtime::FloatingPointExceptionPolicy::DispatchMatherr(
            frame->failure, args->code, args->first, args->second,
            args->answer, args->control);
    }
    ::nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber(frame->failure);
    ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(args->control, 0xffff);
    return args->answer;
}

void FloatingPointExceptionReport::SelectRecordKind(
    const volatile RecordReportArguments* args, volatile RecordReportFrame* frame) {
    frame->typeIndex = static_cast<unsigned>(args->report->type) - 1u;
    switch (frame->typeIndex) {
        case 0:
        case 4: frame->kind = 8; break;
        case 1: frame->kind = 4; break;
        case 2: frame->kind = 0x11; break;
        case 3: frame->kind = 0x12; break;
        case 7: frame->kind = 0x10; break;
        case 6:
            args->report->type = 1;
            frame->kind = 0;
            break;
        default: frame->kind = 0; break;
    }
}

__attribute__((noipa, force_align_arg_pointer))
void FloatingPointExceptionReport::RecordIncoming(
    const volatile RecordReportArguments* args, volatile RecordReportFrame* frame) {
    frame->control = *args->control;
    frame->controlAddress = &frame->control;
    SelectRecordKind(args, frame);
    if (frame->kind != 0 &&
        ::nfs::runtime::FloatingPointExceptionPolicy::SettleMasked(
            frame->kind, const_cast<double*>(&args->report->answer),
            *frame->controlAddress) == 0) {
        // This native scratch word also occupies the final word of the record.
        frame->record.routineCode = args->code;
        if (frame->record.routineCode == 0x10 ||
            frame->record.routineCode == 0x16 ||
            frame->record.routineCode == 0x1d) {
            SetSecondKind(&frame->record, true);
            CarryDouble(&frame->record.second, &args->report->second);
        } else {
            SetSecondKind(&frame->record, false);
        }
        IeeeExceptionRecord::Raise(
            const_cast<ExceptionReportStorage*>(&frame->record),
            const_cast<unsigned*>(frame->controlAddress), frame->kind, args->code,
            const_cast<const double*>(&args->report->first),
            const_cast<double*>(&args->report->answer));
    }
    ::nfs::runtime::FloatingPointExceptionPolicy::ExchangeControl(
        *frame->controlAddress, 0xffff);
    frame->handled = 0;
    if (args->report->type != 8 && ReportMode() == 0) {
        frame->handled = MathErrors::DefaultHandler(
            const_cast<FloatingPointReport*>(args->report));
    }
    if (frame->handled == 0) {
        ::nfs::runtime::FloatingPointExceptionPolicy::SetErrorNumber(args->report->type);
    }
}
}  // namespace nfs::runtime
