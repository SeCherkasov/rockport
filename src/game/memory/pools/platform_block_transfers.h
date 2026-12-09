#pragma once

namespace nfs::memory {

// Owns the platform library's selected transfer pair. Counts are byte counts;
// fill patterns are whole words, and successful transfers return the end cursor.
// Copy always walks forward with ordered loads/stores, including overlap.
class PlatformBlockTransfers {
public:
    static void SelectFeatures(unsigned features);
    static void* CopyScalar(void* destination, const void* source, unsigned bytes);
    static void* FillScalar(void* destination, unsigned pattern, unsigned bytes);

    // Physical dispatch fronts retain the caller's argument packet. Clear builds
    // the native (destination, zero, bytes) packet before calling the chosen fill.
    static void* Copy(void* destination, const void* source, unsigned bytes);
    static void* Fill(void* destination, unsigned pattern, unsigned bytes);
    static void* Clear(void* destination, unsigned bytes);

private:
    static void SelectIncoming(const volatile unsigned char* features);
    static void* CopyRun(unsigned destination, unsigned source, unsigned bytes,
                         volatile unsigned* reply);
    static void* FillRun(unsigned destination, unsigned pattern, unsigned bytes,
                         volatile unsigned* reply);
};

}  // namespace nfs::memory
