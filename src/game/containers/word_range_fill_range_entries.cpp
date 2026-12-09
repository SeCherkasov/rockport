#include "game/containers/word_range.h"
#include "core/hook.h"

namespace nfs::containers {
template <unsigned Identity>
struct WordRangeFillEntries {
    // Keep the realigned frame while calling the ordinary C++ range operation.
    __attribute__((force_align_arg_pointer, noipa, no_icf,
                   optimize("no-optimize-sibling-calls")))
    static unsigned* Fill(unsigned* first, unsigned* last, const unsigned* value) {
        if (first == last) return first;
        // Native S12 is read only after the empty-range gate, once as a pointer.
        const unsigned* const source =
            *reinterpret_cast<const unsigned* volatile*>(&value);
        return FillWordRange(first, last, source);
    }
};
}  // namespace nfs::containers

NFS_BIND_CODE(0x00579170, nfs::containers::WordRangeFillEntries<0x00579170u>::Fill);
NFS_DIAGNOSTIC_CODE(0x00579170, nfs::containers::WordRangeFillEntries<0x00579170u>::Fill);
NFS_BIND_CODE(0x005cda70, nfs::containers::WordRangeFillEntries<0x005cda70u>::Fill);
NFS_DIAGNOSTIC_CODE(0x005cda70, nfs::containers::WordRangeFillEntries<0x005cda70u>::Fill);
NFS_BIND_CODE(0x005e1a80, nfs::containers::WordRangeFillEntries<0x005e1a80u>::Fill);
NFS_DIAGNOSTIC_CODE(0x005e1a80, nfs::containers::WordRangeFillEntries<0x005e1a80u>::Fill);
NFS_BIND_CODE(0x005e1ae0, nfs::containers::WordRangeFillEntries<0x005e1ae0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x005e1ae0, nfs::containers::WordRangeFillEntries<0x005e1ae0u>::Fill);
NFS_BIND_CODE(0x005e1b10, nfs::containers::WordRangeFillEntries<0x005e1b10u>::Fill);
NFS_DIAGNOSTIC_CODE(0x005e1b10, nfs::containers::WordRangeFillEntries<0x005e1b10u>::Fill);
NFS_BIND_CODE(0x005e1b30, nfs::containers::WordRangeFillEntries<0x005e1b30u>::Fill);
NFS_DIAGNOSTIC_CODE(0x005e1b30, nfs::containers::WordRangeFillEntries<0x005e1b30u>::Fill);
NFS_BIND_CODE(0x005e1b80, nfs::containers::WordRangeFillEntries<0x005e1b80u>::Fill);
NFS_DIAGNOSTIC_CODE(0x005e1b80, nfs::containers::WordRangeFillEntries<0x005e1b80u>::Fill);
NFS_BIND_CODE(0x00609cb0, nfs::containers::WordRangeFillEntries<0x00609cb0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x00609cb0, nfs::containers::WordRangeFillEntries<0x00609cb0u>::Fill);
NFS_BIND_CODE(0x00629d40, nfs::containers::WordRangeFillEntries<0x00629d40u>::Fill);
NFS_DIAGNOSTIC_CODE(0x00629d40, nfs::containers::WordRangeFillEntries<0x00629d40u>::Fill);
NFS_BIND_CODE(0x006ebc70, nfs::containers::WordRangeFillEntries<0x006ebc70u>::Fill);
NFS_DIAGNOSTIC_CODE(0x006ebc70, nfs::containers::WordRangeFillEntries<0x006ebc70u>::Fill);
NFS_BIND_CODE(0x006ebcd0, nfs::containers::WordRangeFillEntries<0x006ebcd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x006ebcd0, nfs::containers::WordRangeFillEntries<0x006ebcd0u>::Fill);
NFS_BIND_CODE(0x00703520, nfs::containers::WordRangeFillEntries<0x00703520u>::Fill);
NFS_DIAGNOSTIC_CODE(0x00703520, nfs::containers::WordRangeFillEntries<0x00703520u>::Fill);
NFS_BIND_CODE(0x00703590, nfs::containers::WordRangeFillEntries<0x00703590u>::Fill);
NFS_DIAGNOSTIC_CODE(0x00703590, nfs::containers::WordRangeFillEntries<0x00703590u>::Fill);
NFS_BIND_CODE(0x007035b0, nfs::containers::WordRangeFillEntries<0x007035b0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x007035b0, nfs::containers::WordRangeFillEntries<0x007035b0u>::Fill);
NFS_BIND_CODE(0x007035d0, nfs::containers::WordRangeFillEntries<0x007035d0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x007035d0, nfs::containers::WordRangeFillEntries<0x007035d0u>::Fill);
NFS_BIND_CODE(0x0073ff90, nfs::containers::WordRangeFillEntries<0x0073ff90u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0073ff90, nfs::containers::WordRangeFillEntries<0x0073ff90u>::Fill);
NFS_BIND_CODE(0x0076bc00, nfs::containers::WordRangeFillEntries<0x0076bc00u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0076bc00, nfs::containers::WordRangeFillEntries<0x0076bc00u>::Fill);
NFS_BIND_CODE(0x0076bc20, nfs::containers::WordRangeFillEntries<0x0076bc20u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0076bc20, nfs::containers::WordRangeFillEntries<0x0076bc20u>::Fill);
NFS_BIND_CODE(0x0076bca0, nfs::containers::WordRangeFillEntries<0x0076bca0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0076bca0, nfs::containers::WordRangeFillEntries<0x0076bca0u>::Fill);
NFS_BIND_CODE(0x0076bd20, nfs::containers::WordRangeFillEntries<0x0076bd20u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0076bd20, nfs::containers::WordRangeFillEntries<0x0076bd20u>::Fill);

// Remaining range-fill seats; preserve the existing five aliases of 4B7BD0.
NFS_BIND_CODE(0x004b7bd0, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x004b7bd0, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_BIND_CODE(0x004b7c40, nfs::containers::WordRangeFillEntries<0x004b7c40u>::Fill);
NFS_DIAGNOSTIC_CODE(0x004b7c40, nfs::containers::WordRangeFillEntries<0x004b7c40u>::Fill);
NFS_BIND_CODE(0x004b7c60, nfs::containers::WordRangeFillEntries<0x004b7c60u>::Fill);
NFS_DIAGNOSTIC_CODE(0x004b7c60, nfs::containers::WordRangeFillEntries<0x004b7c60u>::Fill);
NFS_BIND_CODE(0x0040e870, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0040e870, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_BIND_CODE(0x0040e890, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0040e890, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_BIND_CODE(0x0040e900, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0040e900, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_BIND_CODE(0x0040e920, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0040e920, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_BIND_CODE(0x0040e980, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
NFS_DIAGNOSTIC_CODE(0x0040e980, nfs::containers::WordRangeFillEntries<0x004b7bd0u>::Fill);
