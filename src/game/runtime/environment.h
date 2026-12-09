#pragma once

namespace nfs::runtime {
// The game owns a narrow environment table independently of the host process.
// Assign transfers an entry on success and clears the caller's pointer.
class Environment {
public:
    static void InstallNarrowBlock(char** block);
    // Remember the block after runtime initializers have run.
    static void CaptureInitialBlock();
    static char* Read(const char* name);
    static char* Find(const char* name);
    static int FindSlot(const char* name, unsigned length);
    static int ImportWide();
    static int Assign(char** option, int primary);
    static char** Clone(char** source);
};
}
