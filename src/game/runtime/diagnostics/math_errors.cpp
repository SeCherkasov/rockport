#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/diagnostics/math_errors.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/thread_errors.h"
#include "core/original.h"
#include "game/expr/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {
enum class AnswerPreparation { None, Retain, ScaleFirst, One };
struct ErrorSelection {
    int kind;
    const char* name;
    int error;
    AnswerPreparation preparation;
    bool replayLoads;
};
ErrorSelection SelectError(int code) {
    int kind = 0;
    unsigned name = 0;
    int error = 0;
    bool scale = false;
    bool replayLoads = false;
    switch (code) {
    // 0x007D7E55..0x007D7F3D: log and log10, sign and domain.
    case 2: kind = 2; name = NFS_AT(rdata_008A359C, 0x8); error = 0x22; break;
    case 3: kind = 1; name = NFS_AT(rdata_008A359C, 0x8); error = 0x21; break;
    case 8: kind = 2; name = NFS_AT(rdata_008A359C); error = 0x22; break;
    case 9: kind = 1; name = NFS_AT(rdata_008A359C); error = 0x21; break;
    // 0x007D7F91..0x007D801B: exp; the underflow leaves errno alone.
    case 14: kind = 3; name = NFS_AT(rdata_008A359C, 0xc); error = 0x22; break;
    case 15: kind = 4; name = NFS_AT(rdata_008A359C, 0xc); break;
    // 0x007D8020..0x007D81D5: pow.
    case 24: kind = 3; name = NFS_AT(rdata_008A358C, 0x8); error = 0x22; break;
    case 25: kind = 4; name = NFS_AT(rdata_008A358C, 0x8); break;
    case 26: return {0, nullptr, 0, AnswerPreparation::One, false};
    case 27: kind = 2; name = NFS_AT(rdata_008A358C, 0x8); error = 0x22; break;
    case 28: kind = 1; name = NFS_AT(rdata_008A358C, 0x8); error = 0x21; break;
    case 29:
        kind = 1; name = NFS_AT(rdata_008A358C, 0x8); error = 0x21;
        scale = true; replayLoads = true;
        break;
    // 0x007D81DA..0x007D8360: log2, exp2, exp10.
    case 0xaa: kind = 2; name = NFS_AT(rdata_008BD2F0); error = 0x22; break;
    case 0xab: kind = 1; name = NFS_AT(rdata_008BD2F0); error = 0x21; break;
    case 0xa2: kind = 4; name = NFS_AT(rdata_008BD2E8); error = 0x22; break;
    case 0xa1: kind = 3; name = NFS_AT(rdata_008BD2E8); error = 0x22; break;
    case 0xa6: kind = 3; name = NFS_AT(rdata_008BD2E0); error = 0x22; break;
    // 0x007D8365..0x007D8643: domain errors that keep first * 1.0.
    case 0x3e8: kind = 1; name = NFS_AT(rdata_008A359C, 0x8); error = 0x21; scale = true;
        break;
    case 0x3e9: kind = 1; name = NFS_AT(rdata_008A359C); error = 0x21; scale = true;
        break;
    case 0x3ea: kind = 1; name = NFS_AT(rdata_008A359C, 0xc); error = 0x21; scale = true;
        break;
    case 0x3eb: kind = 1; name = NFS_AT(rdata_008A35CC); error = 0x21; scale = true;
        break;
    case 0x3ec: kind = 1; name = NFS_AT(rdata_008A3584); error = 0x21; scale = true;
        break;
    case 0x3ed: kind = 1; name = NFS_AT(rdata_008A3578); error = 0x21; scale = true;
        break;
    case 0x3ee: kind = 1; name = NFS_AT(rdata_008A358C, 0x8); error = 0x21; break;
    case 0x3ef: kind = 1; name = NFS_AT(rdata_008BD2D8); error = 0x21; scale = true;
        break;
    default: return {0, nullptr, 0, AnswerPreparation::None, false};
    }

    return {kind, reinterpret_cast<const char*>(name), error,
            scale ? AnswerPreparation::ScaleFirst : AnswerPreparation::Retain,
            replayLoads};
}
// These qword transfers must execute through x87 even for dead destinations:
// loading a signalling NaN can quiet it and raise the native invalid flag.
void CopyDouble(double* destination, const double* source) {
    asm volatile("fldl %1\n\tfstpl %0"
                 : "=m"(*destination) : "m"(*source) : "st", "memory");
}
void ScaleFirst(const volatile MathErrorArguments& input) {
    // Native reads the answer cell after the first load and multiplication;
    // the store can alias the original argument homes or either input value.
    asm volatile("mov 0(%[input]),%%eax\n\tfldl (%%eax)\n\t"
                 "fmull %[one]\n\tmov 8(%[input]),%%ecx\n\tfstpl (%%ecx)"
                 : : [input] "r"(&input),
                     [one] "m"(*reinterpret_cast<const double*>(NFS_AT(sharedDoubleOne)))
                 : "eax", "ecx", "st", "memory");
}
void CaptureArguments(MathErrorRecord& record,
                      const volatile MathErrorArguments& input) {
    CopyDouble(&record.first, input.first);
    CopyDouble(&record.second, input.second);
    CopyDouble(&record.answer, input.answer);
}
void InvokeHook(MathErrorRecord& record, int error) {
    // The SSE2 report reads a callback slot, unlike the direct x87 reports.
    auto* hook = *reinterpret_cast<MathErrors::Handler* const volatile*>(NFS_AT(data_00906CD0));
    if (hook(&record) == 0 && error != 0)
        ThreadErrors::Number() = error;
}
}  // namespace

// 0x007E4DF0 is the default handler; a zero result leaves errno to the caller.
int MathErrors::DefaultHandler(void*) {
    return 0;
}

void MathErrors::ReportIncoming(const volatile MathErrorArguments* input) {
    const unsigned cookie = ::nfs::runtime::ReadSecurityCookie();
    const ErrorSelection selection = SelectError(input->code);
    if (selection.preparation == AnswerPreparation::One) {
        CopyDouble(input->answer,
                   reinterpret_cast<const double*>(NFS_AT(sharedDoubleOne)));
    } else if (selection.preparation != AnswerPreparation::None) {
        MathErrorRecord record;
        record.kind = selection.kind;
        record.name = selection.name;
        if (selection.replayLoads) {
            // Code29, 7D8179..8186: both discarded loads still execute.
            CopyDouble(&record.first, input->first);
            CopyDouble(&record.first, input->second);
        }
        if (selection.preparation == AnswerPreparation::ScaleFirst)
            ScaleFirst(*input);
        CaptureArguments(record, *input);
        InvokeHook(record, selection.error);
        // The hook and errno provider can change the caller's original home.
        CopyDouble(input->answer, &record.answer);
    }
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}
}  // namespace nfs::runtime
