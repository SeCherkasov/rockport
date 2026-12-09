#include "core/hook.h"
#include "core/original.h"

// DiamondAngle, zAI.obj.

namespace nfs::ai {
// 0x0040AAA0. An angle without a trigonometric function in it: the ratio of
// the smaller component to the larger, offset by which eighth of the plane the
// pair falls in. Zero is along the first axis, two is along the second, and
// the wrap is at plus and minus four -- so one unit is forty-five degrees and
// the answer is monotone in the true angle without being equal to it.
//
// Each of the four quadrants splits again on which component is larger, which
// is what keeps the divisor from being the small one. The comparisons are
// written the way the original writes them, on the negated component rather
// than on an absolute value.
float DiamondAngle_40aaa0(float across, float along) {
    if (across > 0.0f) {
        if (along > 0.0f) {
            // 0x00890D3C holds two.
            return across <= along ? 2.0f - across / along : along / across;
        }
        return -along < across ? along / across : -2.0f - across / along;
    }

    if (along > 0.0f) {
        // 0x00890E98 holds four.
        return -across <= along ? 2.0f - across / along
                                : along / across + 4.0f;
    }
    return -along >= -across ? -2.0f - across / along
                             : along / across - 4.0f;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0040aaa0, nfs::ai::DiamondAngle_40aaa0);
NFS_DIAGNOSTIC_CODE(0x0040aaa0, nfs::ai::DiamondAngle_40aaa0);
