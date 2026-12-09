#pragma once

#include <cstddef>

namespace nfs::attrib {

struct ChunkImage;
class GameplayVault;

// Header of the separately allocated gameplay object arena, never a file record.
struct __attribute__((may_alias)) GameplayVaultRuntime {
    enum class Group : unsigned {
        Activities, Characters, MessageHandlers, Markers, States, Triggers
    };

    GameplayVault* vault;
    unsigned char* recordsBegin;
    unsigned counts[6];
    unsigned strides[6];
    unsigned char* bases[6];

    void Initialize(GameplayVault* owner);
    void Layout();
    unsigned LayoutGroup(Group group, ChunkImage* const* imageSlot, unsigned char* records);
    void Clear();
    void ClearGroup(Group group);
    void Destroy();
    static GameplayVaultRuntime* Delete(GameplayVaultRuntime* runtime, unsigned flags);

private:
    struct LayoutOperation;
    static void BuildGroup(void* payload);
    static void ReleaseFailedKeys(void* payload);
};

static_assert(offsetof(GameplayVaultRuntime, vault) == 0);
static_assert(offsetof(GameplayVaultRuntime, recordsBegin) == 4);
static_assert(offsetof(GameplayVaultRuntime, counts) == 8);
static_assert(offsetof(GameplayVaultRuntime, strides) == 0x20);
static_assert(offsetof(GameplayVaultRuntime, bases) == 0x38);
static_assert(offsetof(GameplayVaultRuntime, counts) + 5 * sizeof(unsigned) == 0x1c);
static_assert(offsetof(GameplayVaultRuntime, strides) + 5 * sizeof(unsigned) == 0x34);
static_assert(offsetof(GameplayVaultRuntime, bases) + 5 * sizeof(void*) == 0x4c);
static_assert(sizeof(GameplayVaultRuntime) == 0x50);

}  // namespace nfs::attrib
