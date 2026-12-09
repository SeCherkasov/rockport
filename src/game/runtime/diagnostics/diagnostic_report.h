#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) DiagnosticReportArguments {
    int kind;
    const char* file;
    int line;
    const char* module;
    const char* format;
};
static_assert(sizeof(DiagnosticReportArguments) == 20);
static_assert(offsetof(DiagnosticReportArguments, format) == 16);

// These three consecutive native buffers retain their relationship to the
// borrowed hook-reply word and the incoming variadic argument list.
struct DiagnosticReportBuffers {
    char message[0x1000];
    char assembled[0x1000];
    char output[0x1000];
};
static_assert(sizeof(DiagnosticReportBuffers) == 0x3000);
class DiagnosticReport {
public:
    static int Report(int kind, const char* file, int line,
                      const char* module, const char* format, ...);
    static int RunIncoming(const volatile DiagnosticReportArguments* input,
                           DiagnosticReportBuffers* buffers,
                           volatile int* hookReply, int carriedReply);
};
}  // namespace nfs::runtime
