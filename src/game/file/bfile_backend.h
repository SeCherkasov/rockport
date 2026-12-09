#pragma once

#include "core/original.h"
#include "game/string/shared_string_pool.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/operations.h"

namespace nfs::file {
inline void ReleaseName(const char* name) {
    str::SharedStringPool::Current().Release(name);
}

}  // namespace nfs::file
