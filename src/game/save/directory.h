#pragma once

namespace nfs::save {

// Executable-local profile storage. Backups remain alongside profiles but
// do not make the profile chooser report that a playable profile exists.
class SaveDirectory {
public:
    static void PrepareAndFindProfiles(unsigned char& present);

private:
    bool EnsureCreated();
    void FindProfiles(unsigned char& present);
    char path_[0x104];
};

}  // namespace nfs::save
