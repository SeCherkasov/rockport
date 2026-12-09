#include "game/runtime/floating_point/double_classification.h"
#include "core/hook.h"

namespace nfs::runtime {

// 0x007CA1B0, _isnan. The original works on the raw bits and so does this.
//
// The top sixteen bits masked with 0x7FF8 leave the eleven exponent bits and
// the quiet bit. 0x7FF0 means an all-ones exponent with the quiet bit clear:
// a signalling NaN if any mantissa bit is set, and an infinity if none is, and
// the original separates the two by shifting the high dword left by thirteen
// (dropping sign, exponent and quiet bit) and looking at the low dword.
// 0x7FF8 is a quiet NaN outright.
int DoubleClassification::IsNaN(double value) {
    unsigned words[2];
    __builtin_memcpy(words, &value, sizeof(words));
    const unsigned top = (words[1] >> 16) & 0x7ff8u;
    if (top == 0x7ff0u && ((words[1] << 13) != 0u || words[0] != 0u)) {
        return 1;
    }
    return top == 0x7ff8u ? 1 : 0;
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x007ca1b0, nfs::runtime::DoubleClassification::IsNaN);
NFS_DIAGNOSTIC_CODE(0x007ca1b0, nfs::runtime::DoubleClassification::IsNaN);
