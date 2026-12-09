#pragma once

#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

inline constexpr unsigned kDefaultLobbyHostCapacity =
    sizeof(copy::Data_008F42C8::text_prefix);

inline char* DefaultLobbyHost() {
    constexpr auto host = NFS_COPY_LOCATION(
        data_008F42C8, offsetof(copy::Data_008F42C8, text_prefix));
    return reinterpret_cast<char*>(host.Address());
}

inline unsigned short& DefaultLobbyPort() {
    constexpr auto port = NFS_COPY_LOCATION(
        data_008F42E8, offsetof(copy::Data_008F42E8, unk_00));
    return *reinterpret_cast<unsigned short*>(port.Address());
}

}  // namespace nfs::frontend
