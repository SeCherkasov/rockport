#pragma once

#include <cstdint>

namespace nfs::attrib {

class ReferenceWalk {
public:
    using Reporter = unsigned char(const char* message, int fatal);

    static void Begin(std::uint32_t step) noexcept {
        StepSlot() = step;
        ActiveSlot() = 1;
    }

    static void End() noexcept {
        ActiveSlot() = 0;
    }

    static std::uint32_t Step() noexcept {
        return StepSlot();
    }

    static Reporter* CurrentReporter() noexcept {
        return ReporterSlot();
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    // Keep the original publication order and reloads across callbacks.
    struct State {
        Reporter* volatile reporter;
        volatile std::uint8_t active;
        volatile std::uint32_t step;
    };
    static State state_;
#endif

    static Reporter* volatile& ReporterSlot() noexcept {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return state_.reporter;
#else
        return *reinterpret_cast<Reporter* volatile*>(0x0091dd8cu);
#endif
    }

    static volatile std::uint8_t& ActiveSlot() noexcept {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return state_.active;
#else
        return *reinterpret_cast<volatile std::uint8_t*>(0x0091dd90u);
#endif
    }

    static volatile std::uint32_t& StepSlot() noexcept {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return state_.step;
#else
        return *reinterpret_cast<volatile std::uint32_t*>(0x0091dd94u);
#endif
    }
};

}  // namespace nfs::attrib
