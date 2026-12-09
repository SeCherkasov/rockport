#pragma once

#include <type_traits>

namespace nfs::audio {

// Keep the class tag and its details together wherever registry walks can
// reach them. Some source objects also carry data before or after the
// four-word descriptor; keep those members with their original objects.
template <class Prefix, class Details>
struct AudioFactoryStorage {
    static_assert(std::is_standard_layout_v<Prefix> &&
                  std::is_standard_layout_v<Details>);
    static_assert(sizeof(Prefix) % alignof(Details) == 0);
    static_assert((sizeof(Prefix) + sizeof(Details)) %
                      alignof(Prefix) == 0);

    Prefix prefix;
    Details details;
};

}  // namespace nfs::audio
