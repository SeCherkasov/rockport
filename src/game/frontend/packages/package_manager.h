#pragma once

#include "game/frontend/packages/package_data.h"

namespace nfs::frontend {

struct FEPackageManager {
    unsigned table;
    FEPackageDataLink records;

    static FEPackageManager* Current();
    static FEPackageManager* EnsureCurrent();
    FEPackageManager* Initialize();
    static void NFS_THISCALL Destroy(FEPackageManager*);
    static FEPackageManager* NFS_THISCALL DeleteEntry(FEPackageManager*, unsigned flags);

    static const char* BaseName(const char* path);
    FEPackageData* FindData(const char* path);
    FEPackageData* FindByHeader(const FEPackageChunk* chunk);
    FEPackage* FindPackage(const char* name);
    void* Image(const char* name);
    static FEPackageDataLink* AddHeaderToCurrent(FEPackageChunk* chunk);
    static bool SetCurrentArgument(unsigned nameWord, unsigned argumentWord);
    unsigned OnPackageLoaded(FEPackage* package);
    void UnloadByHeader(unsigned headerWord);
    void CloseNamed(const FEPackage* holder);
    static bool IsCurrentlyHotChunking();
    static bool CloseScreen(FEPackageChunk* chunk);

    int SumPageHashes();
    void ReleaseAll(int keep);
    FEPackageData* SetPermanent(const char* name, unsigned short value);
    bool UsesIdleList(const char* name);
    FEPackageData* SetUseIdleList(const char* name, unsigned char value);
    unsigned HandlerWord(const char* name);
    static void* CurrentHandler(const char* name);
    unsigned char SetPackageFlag(const char* name, unsigned char value);
    void Relay(unsigned first, unsigned second, unsigned third, unsigned key);
    void NotifyListeners(unsigned key);
    void Tick();

private:
    enum class ImageKind : unsigned { Raw = 0x30203u, Compressed = 0x30210u };
    static unsigned RecordNameHash(FEPackageData* record);
    void PromoteRecord(FEPackageData* record);
};

static_assert(offsetof(FEPackageManager, records) == 4);
static_assert(sizeof(FEPackageManager) == 0xc);

}  // namespace nfs::frontend
