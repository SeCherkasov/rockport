#pragma once

namespace nfs::attrib {

// Resolves the current vehicle's camera profile and reads its mode flag.
class CameraModeAvailability {
public:
    static unsigned char IsAllowed(unsigned mode);

private:
    struct Query;
    static unsigned char ReadBorrowed(const volatile unsigned* mode);
    static void Complete(void* payload);
    static void ReleaseOnUnwind(void* payload);
    static void RefreshModelKey(unsigned modelPresent);
};

}  // namespace nfs::attrib
