#pragma once

namespace nfs::frontend::memory_card_dialog_detail {

struct MemoryCardChoiceKeys {
    unsigned group;
    unsigned caption;
};

inline unsigned ChoiceKey(unsigned index, bool caption) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    constexpr unsigned caption0 = 0xf9363f30u;
    constexpr unsigned caption1 = 0xfb8b67d1u;
    constexpr unsigned caption2 = 0xfde09072u;
    constexpr auto PackKey = [](const char (&text)[5]) {
        return static_cast<unsigned>(text[0]) |
               (static_cast<unsigned>(text[1]) << 8) |
               (static_cast<unsigned>(text[2]) << 16) |
               (static_cast<unsigned>(text[3]) << 24);
    };
    // The boot pane uses row 5 (stock 0x00559DF0). Its key pair and the
    // intervening rows came from the caption table and the bytes of the
    // following status name, "STATUS_EXIT_TO_CARD_MANAGER".
    static constexpr MemoryCardChoiceKeys keys[] = {
        {0xb8a7c6ccu, caption0},
        {0xb8a7c6cdu, caption1},
        {0xb8a7c6ceu, caption2},
        {caption0, PackKey("STAT")},
        {caption1, PackKey("US_E")},
        {caption2, PackKey("XIT_")},
    };
    static_assert(keys[5].caption == 0x5f544958u);
    return caption ? keys[index].caption : keys[index].group;
#else
    const unsigned table = caption ? 0x0089a650u : 0x0089a644u;
    return *reinterpret_cast<const unsigned*>(table + index * 4u);
#endif
}

}  // namespace nfs::frontend::memory_card_dialog_detail
