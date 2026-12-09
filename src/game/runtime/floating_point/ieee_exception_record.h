#pragma once

#include <cstddef>

namespace nfs::runtime {
#pragma pack(push, 4)
struct __attribute__((may_alias)) IeeeRecordPrefix {
    unsigned attributes;
    unsigned raised;
    unsigned enabled;
    unsigned sticky;
    double operand;
    unsigned char unk18[8];
    unsigned operandKind;
    unsigned char unk24[0x2c];
    double result;
    unsigned char unk58[8];
    unsigned resultKind;
};
struct __attribute__((may_alias)) IeeeRecordArguments {
    volatile IeeeRecordPrefix* record;
    volatile unsigned* control;
    unsigned exceptions;
    unsigned opcode;
    const volatile double* operand;
    volatile double* result;
};
struct __attribute__((may_alias)) IeeeRecordFrame {
    unsigned replyPrecision;
    unsigned replyRounding;
    unsigned precision;
    unsigned rounding;
    unsigned status;
    unsigned exceptionCode;
};
#pragma pack(pop)
static_assert(offsetof(IeeeRecordPrefix, raised) == 4);
static_assert(offsetof(IeeeRecordPrefix, enabled) == 8);
static_assert(offsetof(IeeeRecordPrefix, sticky) == 12);
static_assert(offsetof(IeeeRecordPrefix, operand) == 0x10);
static_assert(offsetof(IeeeRecordPrefix, operandKind) == 0x20);
static_assert(offsetof(IeeeRecordPrefix, result) == 0x50);
static_assert(offsetof(IeeeRecordPrefix, resultKind) == 0x60);
static_assert(sizeof(IeeeRecordPrefix) == 0x64);
static_assert(sizeof(IeeeRecordArguments) == 24);
static_assert(offsetof(IeeeRecordArguments, control) == 4);
static_assert(offsetof(IeeeRecordArguments, exceptions) == 8);
static_assert(offsetof(IeeeRecordArguments, opcode) == 12);
static_assert(offsetof(IeeeRecordArguments, operand) == 16);
static_assert(offsetof(IeeeRecordArguments, result) == 20);
static_assert(sizeof(IeeeRecordFrame) == 24);
static_assert(offsetof(IeeeRecordFrame, status) == 16);
static_assert(offsetof(IeeeRecordFrame, exceptionCode) == 20);

class IeeeExceptionRecord {
public:
    // Six native caller homes remain borrowed during RaiseException; EAX is raw.
    static unsigned Raise(void* record, unsigned* control, unsigned exceptions,
                          unsigned opcode, const double* operand, double* result);
    static unsigned RaiseIncoming(const volatile IeeeRecordArguments* args,
                                  volatile IeeeRecordFrame* frame,
                                  unsigned originalExceptionCode);
private:
    static void BuildCause(const volatile IeeeRecordArguments* args,
                           volatile IeeeRecordFrame* frame);
    static void BuildControlState(const volatile IeeeRecordArguments* args,
                                  volatile IeeeRecordFrame* frame);
    static void AttachValues(const volatile IeeeRecordArguments* args);
    static unsigned Recover(const volatile IeeeRecordArguments* args,
                            volatile IeeeRecordFrame* frame);
};
}  // namespace nfs::runtime
