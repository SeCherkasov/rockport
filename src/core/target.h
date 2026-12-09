#pragma once

// The one speed.exe that every address in data/symbols.txt is tied to. The
// executable carries none of it; the numbers are the layout the addresses
// in our code are written in, and the diff bench loads that image to
// compare against.

namespace nfs {

using Address = unsigned int;

// Retail PC release, sha256 80774c2e...
inline constexpr Address kImageBase   = 0x00400000u;
inline constexpr unsigned kSizeOfImage  = 0x00678e4eu;
inline constexpr unsigned kEntryPointRva = 0x003c4040u;
inline constexpr unsigned kTimeDateStamp = 0x438e4c8cu;

inline constexpr Address kTextStart = 0x00401000u;
inline constexpr Address kTextEnd   = 0x0088f2a5u;

inline bool IsCodeAddress(Address va) {
    return va >= kTextStart && va < kTextEnd;
}

}  // namespace nfs
