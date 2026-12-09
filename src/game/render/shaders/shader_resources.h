#pragma once

namespace nfs::render {
struct ShaderBase;
struct ShaderResourceEntries;

// Manages parameter bindings and the resources held by a shader object.
class ShaderResources final {
public:
    static void BindParameters(ShaderBase& shader);
    static void ApplyDefaults(ShaderBase& shader);
    static void Release(ShaderBase& shader);
    static ShaderBase* Delete(ShaderBase& shader, unsigned flags);

private:
    friend struct ShaderResourceEntries;
    static ShaderBase* DeleteBorrowed(ShaderBase& shader, const volatile unsigned char& flags);
};

}  // namespace nfs::render
