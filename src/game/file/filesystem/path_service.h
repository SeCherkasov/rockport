#pragma once

namespace nfs::file {

// Path operations shared by profile storage and the archive/file clients.
// A null output requests runtime-owned storage, released by runtime::Release.
class PathService {
public:
    // The drive prefix of the working directory, in the game's 1=A convention.
    static int CurrentDrive();
    // The native entry returns a full integer 0 or 1.
    static int HasDrive(int drive);
    static int ChangeDrive(int drive);
    static char* CurrentDirectory(char* output, int room);
    static char* DriveDirectory(int drive, char* output, int room);
    // Caller holds the directory/environment lock.
    static char* DriveDirectoryUnlocked(int drive, char* output, int room);
    static char* Resolve(char* output, const char* path, unsigned room);
};

}  // namespace nfs::file
