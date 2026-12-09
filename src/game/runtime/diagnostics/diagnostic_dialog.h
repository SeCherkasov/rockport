#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) DiagnosticDialogArguments {
    int kind;
    const char* file;
    const char* line;
    char* module;
    const char* message;
};
static_assert(sizeof(DiagnosticDialogArguments) == 20);
static_assert(offsetof(DiagnosticDialogArguments, message) == 16);

class DiagnosticDialog {
public:
    static int Show(int kind, const char* file, const char* line,
                    char* module, const char* message);
    static int ShowIncoming(const volatile DiagnosticDialogArguments* input);
    static void Break();
};
}  // namespace nfs::runtime
