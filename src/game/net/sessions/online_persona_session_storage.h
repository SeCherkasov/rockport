#pragma once

#include "game/net/documents/document_parser_slot.h"

#include <cstddef>
#include <cstdint>

namespace nfs::net {

struct OnlinePersonaSession {
    DocumentParserSlot parser;
    struct {
        char names[4][0x20];
        int count;
    } directory;
    std::uint8_t field88;
    std::uint8_t unknown89[0x47];
    std::uint8_t fieldD0;
    std::uint8_t unknownD1[0x5f];
    std::uint8_t field130;
    std::uint8_t unknown131[7];
    std::uint8_t field138;
    std::uint8_t unknown139[0x0b];
    std::uint8_t field144;
    std::uint8_t unknown145[0x2f];
};

struct OnlinePersonaSessionStorage {
    OnlinePersonaSession session;
    std::uint32_t startupFlags;
};

static_assert(offsetof(OnlinePersonaSession, parser) == 0);
static_assert(offsetof(OnlinePersonaSession, directory) == 4);
static_assert(offsetof(OnlinePersonaSession, field88) == 0x88);
static_assert(offsetof(OnlinePersonaSession, fieldD0) == 0xd0);
static_assert(offsetof(OnlinePersonaSession, field130) == 0x130);
static_assert(offsetof(OnlinePersonaSession, field138) == 0x138);
static_assert(offsetof(OnlinePersonaSession, field144) == 0x144);
static_assert(offsetof(OnlinePersonaSessionStorage, startupFlags) == 0x174);
static_assert(sizeof(OnlinePersonaSessionStorage) == 0x178);

}  // namespace nfs::net
