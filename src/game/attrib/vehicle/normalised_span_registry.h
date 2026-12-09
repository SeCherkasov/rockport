#pragma once

namespace nfs::attrib {

// Queries over the existing normalized-span registry. This is a stateless
// collection-key policy, not a physical registry/record layout or owner claim.
class NormalisedSpanRegistry final {
public:
    // Keep the native raw-word output port: callers provide three DWORD cells.
    // It carries float representations at known tuning callers; no conversion
    // or general volatile/MMIO publication contract is added here.
    static bool __attribute__((force_align_arg_pointer))
        ReadLowerWords(void* handle, unsigned* out);
    static bool __attribute__((force_align_arg_pointer))
        ReadUpperWords(void* handle, unsigned* out);

private:
    static bool SelectCollectionKey(void* handle, unsigned& key);
    static bool CopyRecordWords(unsigned key, unsigned* out, unsigned offset);
};

}  // namespace nfs::attrib
