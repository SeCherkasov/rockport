#pragma once

#include "core/original.h"

namespace nfs::frontend {
struct CarCustomizeManager;

// Availability of the two customization channel families. The native entries
// borrow both incoming words: code becomes scratch, and flag stays a late read.
class CustomizationChannelAvailability {
public:
    static unsigned char CheckAttribute(CarCustomizeManager* owner, int code,
                                        unsigned flag);
    static unsigned char CheckKind(CarCustomizeManager* owner, int code,
                                   unsigned flag);
    static unsigned char CheckAttributeIncoming(CarCustomizeManager* owner,
                                                volatile unsigned* arguments);
    static unsigned char CheckKindIncoming(CarCustomizeManager* owner,
                                           volatile unsigned* arguments);
};
}  // namespace nfs::frontend
