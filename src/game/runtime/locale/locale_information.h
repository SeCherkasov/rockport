#pragma once

namespace nfs::runtime {
struct LocaleInformationFrame;

// Locale information in either character width, with the CRT's existing
// OS-capability cache and conversion-buffer recovery policy.
class LocaleInformation final {
public:
    static int Wide(unsigned locale, unsigned type, unsigned short* output,
                    int capacity, unsigned codePage);
    static int Narrow(unsigned locale, unsigned type, char* output,
                      int capacity, unsigned codePage);
private:
    // EDX indicates that a conversion buffer is needed; otherwise EAX is
    // the complete direct API reply. No hidden result object is introduced.
    static unsigned long long PrepareWide(volatile LocaleInformationFrame& frame);
    static unsigned long long PrepareNarrow(volatile LocaleInformationFrame& frame);
    static int ConvertWide(volatile LocaleInformationFrame& frame);
    static int ConvertNarrow(volatile LocaleInformationFrame& frame);
};
} // namespace nfs::runtime
