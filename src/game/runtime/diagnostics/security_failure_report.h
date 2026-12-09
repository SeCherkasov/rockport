#pragma once
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) SecurityFailureArguments {
    int code;
    void* data;
};
static_assert(sizeof(SecurityFailureArguments) == 8);
static_assert(offsetof(SecurityFailureArguments, data) == 4);

// A narrow view of the original reporting frame, based at parent EBP-0x144.
// Native EH3 owns the tail; the message stages use the named prefix only.
struct __attribute__((may_alias)) SecurityFailureFrame {
    char* allocatedMessage;
    int code;
    const char* title;
    char module[0x104];
    char moduleEnd;
    unsigned char unk_111[7];
    unsigned cookie;
    char* programName;
    char* message;
    const char* text;
    unsigned textLength;
    unsigned savedStack;
};
static_assert(offsetof(SecurityFailureFrame, module) == 0x0c);
static_assert(offsetof(SecurityFailureFrame, moduleEnd) == 0x110);
static_assert(offsetof(SecurityFailureFrame, cookie) == 0x118);
static_assert(offsetof(SecurityFailureFrame, programName) == 0x11c);
static_assert(offsetof(SecurityFailureFrame, message) == 0x120);
static_assert(offsetof(SecurityFailureFrame, text) == 0x124);
static_assert(offsetof(SecurityFailureFrame, textLength) == 0x128);
static_assert(offsetof(SecurityFailureFrame, savedStack) == 0x12c);
static_assert(sizeof(SecurityFailureFrame) == 0x130);

class SecurityFailureReport final {
public:
    static unsigned Report(int code, void* data);
    static unsigned ReportOverrun();
    static unsigned ReportUnknownFailure();

private:
    static int HasUserHandler();
    static void InvokeUserHandlerIncoming(
        const volatile SecurityFailureArguments* input);
    static unsigned PrepareDialogIncoming(
        const volatile SecurityFailureArguments* input,
        volatile SecurityFailureFrame* frame);
    static void ShowDialog(volatile SecurityFailureFrame* frame);
};
}  // namespace nfs::runtime
