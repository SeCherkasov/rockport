#pragma once

namespace nfs::frontend {
// A publication stage borrowing the address of a package-pointer cell. The
// cell can change during callbacks; no screen layout or inheritance is implied.
class ProfileStatisticsPublication {
public:
    explicit ProfileStatisticsPublication(const volatile void* packageCell)
        : packageCell_(packageCell) {}
    void PublishCareer(bool includeSecondName) const;
private:
    const char* ReadPackage() const;
    const volatile void* packageCell_;
};
} // namespace nfs::frontend
