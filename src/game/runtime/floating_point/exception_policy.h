#pragma once

namespace nfs::runtime {
// The accepted CRT policy: masked defaults, error classification and matherr.
// The hardware control exchange returns the sign-extended previous WORD.
class FloatingPointExceptionPolicy {
public:
    static int SettleMasked(int flags, double* value, int control);
    static int Classify(int flags);
    static void SetErrorNumber(int kind);
    static int ExchangeControl(int value, int mask);
    static double DispatchMatherr(int type, int code, double first, double second,
                                 double answer, int saved);
    static double ReportDomain(int code, double value, int saved);
    static double ReportDomainWithSum(int code, double first, double second, int saved);

private:
    static void RaiseHardwareExceptions(int flags);
    static const char* RoutineName(int code);
};
}  // namespace nfs::runtime
