#pragma once

namespace nfs::frontend {

inline constexpr unsigned kPackageTextCapacity = 0x400;
char* PackageTextBuffer();

// Formats text into a package object or into the text children of a group.
// The package name can still come from an opaque field in legacy screens.
int FormatPackageText(const void* packageName, unsigned objectHash,
                      const char* format, ...);
int FormatObjectText(const void* packageName, void* object,
                     const char* format, ...);

} // namespace nfs::frontend
