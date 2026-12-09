#pragma once

namespace nfs::frontend {
struct FEController;
}

namespace nfs::copy {

// The frontend publishes the controller after its engine is initialized.
extern frontend::FEController* publishedFrontendController __asm__("publishedFrontendController");

namespace raw {
extern unsigned char publishedFrontendController[] __asm__("publishedFrontendController");
}
namespace at {
inline constexpr unsigned publishedFrontendController = 0x0091cadcu;
}

}  // namespace nfs::copy
