#pragma once

// Award, debug and front-end event vtables share this immutable image.
namespace nfs::copy::raw {
extern unsigned char rdata_008A7A9C[] __asm__("rdata_008A7A9C");
extern unsigned char fadeScreenOffEventDispatch[] __asm__("fadeScreenOffEventDispatch");
extern unsigned char aiEngineRevEventDispatch[] __asm__("aiEngineRevEventDispatch");
extern unsigned char eventClientDispatch[] __asm__("eventClientDispatch");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned rdata_008A7A9C = 0x008A7A9Cu;
inline constexpr unsigned fadeScreenOffEventDispatch = 0x008A6C34u;
inline constexpr unsigned aiEngineRevEventDispatch = 0x008A7C10u;
inline constexpr unsigned eventClientDispatch = 0x008A7E18u;
}  // namespace nfs::copy::at
