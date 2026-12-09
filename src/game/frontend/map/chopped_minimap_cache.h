#pragma once
#include <cstddef>

namespace nfs::frontend {
// The manager owns packed registrations separately from resident chunk storage.
struct ChoppedMinimapCache {
    unsigned registrationCount;
    int residentCapacity;
    char textureStem[0x40];
    void* packedPieces[0x40];
    struct Resident { int piece; void* data; unsigned size; } residents[9];

    static ChoppedMinimapCache* Shared();
    static ChoppedMinimapCache* EnsureShared();
    static void ReleaseSharedStorage();
    static ChoppedMinimapCache* InitializeAt(void* storage, int capacity);
    ChoppedMinimapCache* __attribute__((noipa, force_align_arg_pointer))
    InitializeArguments(volatile unsigned* incoming);
    void ClearMetadata();
    ChoppedMinimapCache* __attribute__((noipa, force_align_arg_pointer))
    DeleteArguments(volatile unsigned* incoming);
    int RegisterPacked(void* chunk);
    int UnregisterPacked(void* chunk);
    static int __attribute__((noipa, force_align_arg_pointer)) LoadPacked(void* chunk);
    static int __attribute__((noipa, force_align_arg_pointer)) UnloadPacked(void* chunk);
    int SetTextureStem(const char* format);
    int FormatTextureName(char* buffer, int size, int piece);
    unsigned Reconcile(const short* wanted, int count);
    unsigned __attribute__((noipa, force_align_arg_pointer))
    ReconcileArguments(volatile unsigned* incoming);

private:
    static ChoppedMinimapCache*& SharedSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return sharedCache;
#else
        return *reinterpret_cast<ChoppedMinimapCache**>(0x0091cefcu);
#endif
    }
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static ChoppedMinimapCache* sharedCache;
#endif

    void ClearResidentDescriptors();
    void PublishRegistrationCapacity(int capacity);
    int AppendPackedPayload(void* chunk);
    void ClearPackedAndRelease(unsigned index);
    Resident* ResidentAt(unsigned index);
    void ReleaseResident(Resident*, void* data, unsigned size);
    void DropUnwanted(volatile unsigned* incoming);
    void LoadWantedPiece(int piece);
    unsigned LoadWanted(volatile unsigned* incoming);
};
static_assert(offsetof(ChoppedMinimapCache, packedPieces) == 0x48);
static_assert(offsetof(ChoppedMinimapCache, residents) == 0x148);
static_assert(sizeof(ChoppedMinimapCache::Resident) == 12);
static_assert(sizeof(ChoppedMinimapCache) == 0x1b4);
}
