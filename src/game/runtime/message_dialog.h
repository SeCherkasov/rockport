#pragma once

namespace nfs::runtime {

// Reports runtime failures through the existing host dialog adapters.
class RuntimeMessageDialog {
public:
    static int Show(const char* text, const char* caption, unsigned kind);
private:
    static int ShowIncoming(volatile unsigned* incoming);
};

}  // namespace nfs::runtime
