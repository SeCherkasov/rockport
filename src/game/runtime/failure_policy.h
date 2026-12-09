#pragma once

namespace nfs::runtime {
struct FailureArguments;
// Runtime failure reporting and its configured termination callbacks. These
// entries retain void returns: a callback returning does not invent a result.
class FailurePolicy final {
public:
    static void ReportAndExit(int code);
    static void PureVirtualCall();
    static void Abort();
private:
    static void ReportIncoming(const volatile FailureArguments& arguments);
};
} // namespace nfs::runtime
