#pragma once
namespace nfs::file {
class GameDataLocation {
public:
    static unsigned Initialize();
    static unsigned char StreamingInstallFlag();
    static unsigned WaitForMedia();
    static char SelectedDrive();
    static void SetRoot(char letter);
    static char (&Root())[260];
    static bool ProbeDrive(char letter);
    static char SelectDrive();
    static bool Available();
    static int ListDrivers();
    static void ResolveInstalledFile(char* name);
    static void BuildMoviePath(char* path, int size, const char* name, int language);
    static void CreateParentDirectories(const char* path);
    static void StartArchives();
    static bool StartArchives(const char* table, const char* stem);
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern char gameDataRootPath[260] __asm__("gameDataRootPath");
#endif

inline char (&GameDataLocation::Root())[260] {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gameDataRootPath;
#else
    return *reinterpret_cast<char (*)[260]>(0x0093dc08u);
#endif
}
}  // namespace nfs::file
