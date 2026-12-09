#pragma once

#include "core/original.h"

#include "game/string/game_string.h"

#define NFS_ASSIGN_GAME_STRING_CHARS_SYMBOL "nfs_assign_game_string_chars"
#define NFS_CLEAR_GAME_STRING_SYMBOL "nfs_clear_game_string"

namespace nfs::str {

// Native list construction and unwind pass their original thiscall frames.
GameString* NFS_THISCALL AssignGameStringCharactersEntry(
        GameString* self, const char* text, unsigned count)
    __asm__(NFS_ASSIGN_GAME_STRING_CHARS_SYMBOL);

void NFS_THISCALL ClearGameStringEntry(GameString* self)
    __asm__(NFS_CLEAR_GAME_STRING_SYMBOL);
}
