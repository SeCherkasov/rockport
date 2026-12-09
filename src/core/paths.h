#pragma once

// Files we read and write live next to our own executable, not in the
// current directory: the executable enters the game's directory before the
// game starts, so a relative path would land among the game's files.

// The stem every file of ours is named with: rockport.exe writes
// rockport.log and reads rockport.cfg beside it.
#define NFS_FILE_STEM "rockport"

namespace nfs {

// Builds <folder of the process executable>/<filename> into out.
// Falls back to the bare filename if the executable path cannot be obtained.
void PathNextToModule(const char* filename, char* out, unsigned size);

}  // namespace nfs
