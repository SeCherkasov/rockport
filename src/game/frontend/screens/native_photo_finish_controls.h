#pragma once

#include "game/frontend/packages/native_package.h"
#include <array>

namespace nfs::frontend::native::photo_finish_controls {
// InGamePhotoMaster.fng owns these PC groups and their language/key images.
// Console groups carry 0x40 and stay suppressed on PC (516230/514CC0).
inline constexpr std::array<unsigned, 3> Buttons{0x6cd6a337u, 0xd6463141u, 0xc0acb81au};
inline constexpr std::array<unsigned, 3> Actions{0x0c407210u, 0xc519bfc3u, 0xc519bfc4u};

inline void Bind(NativePackage& package) {
    const auto show = [&](auto&& self, NativeObject& object) -> void {
        if (object.flags & 0x40u) return;
        object.flags = (object.flags & ~1u) | 0x02400000u;
        for (auto child : object.children) self(self, package.Objects()[child]);
    };
    for (auto key : Buttons)
        if (auto* object = package.FindHash(key)) show(show, *object);
    // Keep authored SHOW/OUT and parent alpha. SPEEDTRAP hides Statistics
    // and Restart together at 37ACA28C; Continue has its separate parent.
}

inline unsigned ButtonGuid(const NativePackage& package, unsigned hit, bool speedCamera) {
    const auto* object = package.FindGuid(hit);
    unsigned result = 0;
    for (std::size_t remaining = package.Objects().size(); object && remaining; --remaining) {
        if ((object->flags & 0x41u) || object->WordAt(0x0c, 255) == 0) return 0;
        for (std::size_t i = 0; i < Buttons.size(); ++i)
            if (object->kind == 5 && object->hash == Buttons[i]) {
                if (speedCamera && i != 0) return 0;
                result = object->guid;
            }
        object = object->parent < package.Objects().size() ? &package.Objects()[object->parent] : nullptr;
    }
    return result;
}

inline unsigned ClickAction(const NativePackage& package, unsigned hit, bool speedCamera) {
    const auto* button = package.FindGuid(ButtonGuid(package, hit, speedCamera));
    if (button)
        for (std::size_t i = 0; i < Buttons.size(); ++i)
            if (button->hash == Buttons[i]) return Actions[i];
    return 0;
}
} // namespace nfs::frontend::native::photo_finish_controls
