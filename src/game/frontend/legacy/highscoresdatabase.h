#pragma once

#include <cstddef>

namespace nfs::frontend {

// HighScoresDatabase, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct HighScoresDatabase {
    unsigned char pad_0[0xb44];
    int field_b44;
    int field_b48;
    int field_b4c;
    int field_b50;
    int field_b54;
    int field_b58;
    int field_b5c;
    int field_b60;
    int field_b64;
    int field_b68;
    int field_b6c;
    int field_b70;
    int field_b74;
    int field_b78;
    int field_b7c;
    int field_b80;
    int field_b84;
    int field_b88;
    int field_b8c;
    int field_b90;
    int field_b94;
    int field_b98;
    int field_b9c;
    int field_ba0;
    int field_ba4;
    int field_ba8;
    int field_bac;
    int field_bb0;
    int field_bb4;
    int field_bb8;
    int field_bbc;
    int field_bc0;
    int field_bc4;
    int field_bc8;
    int field_bcc;
    int field_bd0;
    int field_bd4;
};
static_assert(offsetof(HighScoresDatabase, field_b44) == 0xb44);
static_assert(offsetof(HighScoresDatabase, field_b48) == 0xb48);
static_assert(offsetof(HighScoresDatabase, field_b4c) == 0xb4c);
static_assert(offsetof(HighScoresDatabase, field_b50) == 0xb50);
static_assert(offsetof(HighScoresDatabase, field_b54) == 0xb54);
static_assert(offsetof(HighScoresDatabase, field_b58) == 0xb58);
static_assert(offsetof(HighScoresDatabase, field_b5c) == 0xb5c);
static_assert(offsetof(HighScoresDatabase, field_b60) == 0xb60);
static_assert(offsetof(HighScoresDatabase, field_b64) == 0xb64);
static_assert(offsetof(HighScoresDatabase, field_b68) == 0xb68);
static_assert(offsetof(HighScoresDatabase, field_b6c) == 0xb6c);
static_assert(offsetof(HighScoresDatabase, field_b70) == 0xb70);
static_assert(offsetof(HighScoresDatabase, field_b74) == 0xb74);
static_assert(offsetof(HighScoresDatabase, field_b78) == 0xb78);
static_assert(offsetof(HighScoresDatabase, field_b7c) == 0xb7c);
static_assert(offsetof(HighScoresDatabase, field_b80) == 0xb80);
static_assert(offsetof(HighScoresDatabase, field_b84) == 0xb84);
static_assert(offsetof(HighScoresDatabase, field_b88) == 0xb88);
static_assert(offsetof(HighScoresDatabase, field_b8c) == 0xb8c);
static_assert(offsetof(HighScoresDatabase, field_b90) == 0xb90);
static_assert(offsetof(HighScoresDatabase, field_b94) == 0xb94);
static_assert(offsetof(HighScoresDatabase, field_b98) == 0xb98);
static_assert(offsetof(HighScoresDatabase, field_b9c) == 0xb9c);
static_assert(offsetof(HighScoresDatabase, field_ba0) == 0xba0);
static_assert(offsetof(HighScoresDatabase, field_ba4) == 0xba4);
static_assert(offsetof(HighScoresDatabase, field_ba8) == 0xba8);
static_assert(offsetof(HighScoresDatabase, field_bac) == 0xbac);
static_assert(offsetof(HighScoresDatabase, field_bb0) == 0xbb0);
static_assert(offsetof(HighScoresDatabase, field_bb4) == 0xbb4);
static_assert(offsetof(HighScoresDatabase, field_bb8) == 0xbb8);
static_assert(offsetof(HighScoresDatabase, field_bbc) == 0xbbc);
static_assert(offsetof(HighScoresDatabase, field_bc0) == 0xbc0);
static_assert(offsetof(HighScoresDatabase, field_bc4) == 0xbc4);
static_assert(offsetof(HighScoresDatabase, field_bc8) == 0xbc8);
static_assert(offsetof(HighScoresDatabase, field_bcc) == 0xbcc);
static_assert(offsetof(HighScoresDatabase, field_bd0) == 0xbd0);
static_assert(offsetof(HighScoresDatabase, field_bd4) == 0xbd4);

}  // namespace nfs::frontend
