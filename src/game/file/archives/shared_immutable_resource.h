#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace nfs::file {
namespace detail {
template<class Resource> struct ImmutableResourceCache {
    std::mutex mutex;
    std::map<std::filesystem::path,std::weak_ptr<const Resource>> entries;
};
template<class Resource> ImmutableResourceCache<Resource>& ImmutableCache() {
    static ImmutableResourceCache<Resource> cache;
    return cache;
}
}
// Shares only a loaded, immutable source image. Owners retain it while their
// vehicles are alive; the cache itself cannot extend a session's lifetime.
template<class Resource,class Loader>
std::shared_ptr<const Resource> ShareImmutableResource(
        const std::filesystem::path& path,Loader&& load,std::string& error) {
    auto& cache=detail::ImmutableCache<Resource>();
    auto& entries=cache.entries;
    const auto key=std::filesystem::absolute(path).lexically_normal();
    std::lock_guard lock(cache.mutex);
    for(auto at=entries.begin();at!=entries.end();)
        if(at->second.expired())at=entries.erase(at);else ++at;
    if(const auto found=entries.find(key);found!=entries.end())
        if(auto resource=found->second.lock())return resource;
    auto resource=std::make_shared<Resource>();
    if(!load(*resource,error))return {};
    entries[key]=resource;
    return resource;
}
}
