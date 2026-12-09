#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) MathErrorArguments {
    double* first;
    double* second;
    double* answer;
    int code;
};
static_assert(sizeof(MathErrorArguments) == 16);
static_assert(offsetof(MathErrorArguments, answer) == 8);
static_assert(offsetof(MathErrorArguments, code) == 12);

struct MathErrorRecord {
    int kind;
    const char* name;
    double first;
    double second;
    double answer;
};
static_assert(sizeof(MathErrorRecord) == 0x20);
static_assert(offsetof(MathErrorRecord, first) == 8);
static_assert(offsetof(MathErrorRecord, answer) == 0x18);

class MathErrors {
public:
    using Handler = int(void* record);
    static int DefaultHandler(void* record);
    static void Report(double* first, double* second, double* answer, int code);
    static void ReportIncoming(const volatile MathErrorArguments* input);
};
}  // namespace nfs::runtime
