#pragma once

namespace nfs::attrib {

struct ValueType;

struct ValueLifecycle {
    static void Destroy(bool isArray, void* value, bool ownsStorage,
                        const ValueType* type);
};

}  // namespace nfs::attrib
