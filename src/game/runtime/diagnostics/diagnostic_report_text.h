#pragma once

#include <cstddef>

namespace nfs::runtime {

// Report and dialog share formatFailure. The other fields belong to report
// assembly, including the carriage return formerly reached past the format.
struct alignas(4) DiagnosticReportText {
    char fileAndLineFormat[0x0c];
    char fileCarriageReturn[0x04];
    char assertionFailure[0x14];
    char assertionPrefix[0x14];
    char formatFailure[0x2c];
    char recursiveAssertionFormat[0x34];
    char recursiveFormatterName[0x0c];
};
static_assert(offsetof(DiagnosticReportText, fileCarriageReturn) == 0x0c);
static_assert(offsetof(DiagnosticReportText, assertionFailure) == 0x10);
static_assert(offsetof(DiagnosticReportText, assertionPrefix) == 0x24);
static_assert(offsetof(DiagnosticReportText, formatFailure) == 0x38);
static_assert(offsetof(DiagnosticReportText, recursiveAssertionFormat) == 0x64);
static_assert(offsetof(DiagnosticReportText, recursiveFormatterName) == 0x98);
static_assert(sizeof(DiagnosticReportText) == 0xa4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
inline constexpr DiagnosticReportText diagnosticReportText{
    "%s(%d) : %s",
    "\r",
    "Assertion failed!",
    "Assertion failed: ",
    "_CrtDbgReport: String too long or IO Error",
    "Second Chance Assertion Failed: File %s, Line %d\n",
    "wsprintfA",
};
#endif

inline const DiagnosticReportText& ReportText() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return diagnosticReportText;
#else
    return *reinterpret_cast<const DiagnosticReportText*>(0x008bcd0cu);
#endif
}

}  // namespace nfs::runtime
