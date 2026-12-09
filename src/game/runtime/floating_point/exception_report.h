#pragma once

namespace nfs::runtime {
#pragma pack(push, 4)
struct __attribute__((may_alias)) FloatingPointReport {
    int type;
    const char* name;
    double first;
    double second;
    double answer;
};

struct __attribute__((may_alias)) ExceptionReportStorage {
    unsigned char unk_00[0x30];
    double second;
    unsigned char unk_38[8];
    unsigned secondKind;
    unsigned char unk_44[0x34];
    int routineCode;
};

struct __attribute__((may_alias)) TwoReportArguments {
    int kind;
    int code;
    double first;
    double answer;
    unsigned control;
};
struct __attribute__((may_alias)) ThreeReportArguments {
    int kind;
    int code;
    double first;
    double second;
    double answer;
    unsigned control;
};
struct __attribute__((may_alias)) RecordReportArguments {
    int code;
    volatile FloatingPointReport* report;
    const volatile unsigned short* control;
};
struct __attribute__((may_alias)) ValueReportFrame {
    unsigned char unk_00[0x0c];
    int failure;
    ExceptionReportStorage record;
    unsigned cookie;
};
struct __attribute__((may_alias)) RecordReportFrame {
    unsigned char unk_00[0x0c];
    int handled;
    ExceptionReportStorage record;
    int kind;
    unsigned typeIndex;
    volatile unsigned* controlAddress;
    unsigned control;
    unsigned cookie;
};
#pragma pack(pop)
static_assert(sizeof(FloatingPointReport) == 0x20);
static_assert(__builtin_offsetof(FloatingPointReport, first) == 8);
static_assert(__builtin_offsetof(FloatingPointReport, answer) == 0x18);
static_assert(sizeof(ExceptionReportStorage) == 0x7c);
static_assert(__builtin_offsetof(ExceptionReportStorage, second) == 0x30);
static_assert(__builtin_offsetof(ExceptionReportStorage, secondKind) == 0x40);
static_assert(__builtin_offsetof(ExceptionReportStorage, routineCode) == 0x78);
static_assert(sizeof(TwoReportArguments) == 0x1c);
static_assert(__builtin_offsetof(TwoReportArguments, answer) == 0x10);
static_assert(__builtin_offsetof(TwoReportArguments, control) == 0x18);
static_assert(sizeof(ThreeReportArguments) == 0x24);
static_assert(__builtin_offsetof(ThreeReportArguments, answer) == 0x18);
static_assert(__builtin_offsetof(ThreeReportArguments, control) == 0x20);
static_assert(sizeof(RecordReportArguments) == 12);
static_assert(sizeof(ValueReportFrame) == 0x90);
static_assert(__builtin_offsetof(ValueReportFrame, failure) == 0x0c);
static_assert(__builtin_offsetof(ValueReportFrame, record) == 0x10);
static_assert(__builtin_offsetof(ValueReportFrame, cookie) == 0x8c);
static_assert(sizeof(RecordReportFrame) == 0xa0);
static_assert(__builtin_offsetof(RecordReportFrame, record) == 0x10);
static_assert(__builtin_offsetof(RecordReportFrame, kind) == 0x8c);
static_assert(__builtin_offsetof(RecordReportFrame, typeIndex) == 0x90);
static_assert(__builtin_offsetof(RecordReportFrame, controlAddress) == 0x94);
static_assert(__builtin_offsetof(RecordReportFrame, control) == 0x98);
static_assert(__builtin_offsetof(RecordReportFrame, cookie) == 0x9c);

class FloatingPointExceptionReport {
public:
    static double ReportTwo(int kind, int code, double first, double answer,
                            int control);
    static double ReportThree(int kind, int code, double first, double second,
                              double answer, int control);
    static void ReportRecord(int code, void* report, const unsigned short* control);

private:
    static double TwoIncoming(const volatile TwoReportArguments*,
                              volatile ValueReportFrame*);
    static double ThreeIncoming(const volatile ThreeReportArguments*,
                                volatile ValueReportFrame*);
    static void RecordIncoming(const volatile RecordReportArguments*,
                               volatile RecordReportFrame*);
    static void SetSecondKind(volatile ExceptionReportStorage*, bool present);
    static void SelectRecordKind(const volatile RecordReportArguments*,
                                 volatile RecordReportFrame*);
};
}  // namespace nfs::runtime
