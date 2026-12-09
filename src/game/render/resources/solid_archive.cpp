#include "game/render/resources/solid_archive.h"

#include "game/file/archives/resource_bundle.h"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace nfs::render {
namespace {
using Bytes = std::span<const std::uint8_t>;

std::uint32_t Word(const std::uint8_t* p) {
    std::uint32_t result;
    std::memcpy(&result, p, sizeof(result));
    return result;
}

template<std::size_t N>
void Floats(std::array<float, N>& result, const std::uint8_t* source) {
    std::memcpy(result.data(), source, N * sizeof(float));
}

bool Fail(std::string& error, const char* reason) {
    error = reason;
    return false;
}

template<class Visitor>
bool Chunks(Bytes bytes, std::size_t offset, Visitor&& visitor, std::string& error) {
    while (!bytes.empty()) {
        if (bytes.size() < 8) return Fail(error, "truncated solid chunk header");
        const auto tag = Word(bytes.data());
        const auto length = Word(bytes.data() + 4);
        if (length > bytes.size() - 8) return Fail(error, "truncated solid chunk payload");
        if (!visitor(tag, bytes.subspan(8, length), offset + 8)) return false;
        bytes = bytes.subspan(8 + length);
        offset += 8 + length;
    }
    return true;
}

bool Align(Bytes& bytes, std::size_t offset, std::size_t mask, std::string& error) {
    const auto padding = (0 - offset) & mask;
    if (padding > bytes.size()) return Fail(error, "truncated solid alignment");
    bytes = bytes.subspan(padding);
    return true;
}

bool Name(Bytes bytes, std::string& result, std::string& error) {
    const auto* end = static_cast<const std::uint8_t*>(
        std::memchr(bytes.data(), 0, bytes.size()));
    if (!end) return Fail(error, "unterminated solid name");
    result.assign(reinterpret_cast<const char*>(bytes.data()), end - bytes.data());
    return true;
}

bool Geometry(Bytes bytes, std::size_t offset, SolidModel& model, std::string& error) {
    bool header = false, elements = false, indices = false;
    std::uint32_t elementCount = 0, indexCount = 0;
    std::size_t vertexIndex = 0, materialIndex = 0;
    if (!Chunks(bytes, offset, [&](std::uint32_t tag, Bytes data, std::size_t at) {
        if (tag == 0x00134900u || tag == 0x00134b02u ||
            tag == 0x00134b03u || tag == 0x00134b01u) {
            if (!Align(data, at, tag == 0x00134b01u ? 127 : 15, error)) return false;
        }
        if (tag == 0x00134900u) {
            if (header || data.size() < 0x30) return Fail(error, "invalid solid geometry header");
            header = true;
            elementCount = Word(data.data() + 0x10);
            indexCount = Word(data.data() + 0x2c);
        } else if (tag == 0x00134b02u) {
            if (!header || elements || elementCount > data.size() / 0x68)
                return Fail(error, "invalid solid element table");
            elements = true;
            model.meshes.resize(elementCount);
            for (auto& mesh : model.meshes) {
                const auto* p = data.data();
                std::copy_n(p, mesh.record.size(), mesh.record.begin());
                Floats(mesh.minimum, p);
                Floats(mesh.maximum, p + 0x0c);
                std::copy_n(p + 0x18, 5, mesh.textureSlots.begin());
                mesh.lightmapSlot = p[0x1d];
                mesh.shaderIndex = Word(p + 0x30);
                if (mesh.shaderIndex >= 31) return Fail(error, "invalid solid shader index");
                mesh.flags = Word(p + 0x38);
                mesh.authoredVertexCount = Word(p + 0x3c);
                mesh.triangleCount = Word(p + 0x40);
                mesh.indexOffset = Word(p + 0x44);
                mesh.indexCount = Word(p + 0x5c);
                data = data.subspan(0x68);
            }
        } else if (tag == 0x00134b03u) {
            if (!header || indices || indexCount > data.size() / 2)
                return Fail(error, "invalid solid index buffer");
            indices = true;
            model.indices.resize(indexCount);
            if (indexCount) std::memcpy(model.indices.data(), data.data(), indexCount * 2u);
        } else if (tag == 0x00134b01u && !data.empty()) {
            if (!elements || vertexIndex >= model.meshes.size())
                return Fail(error, "solid vertex buffer has no element");
            const auto buffer = model.vertexBuffers.size();
            model.vertexBuffers.emplace_back(data.begin(), data.end());
            const auto shader = model.meshes[vertexIndex].shaderIndex;
            do {
                model.meshes[vertexIndex++].vertexBuffer = buffer;
            } while (vertexIndex < model.meshes.size() &&
                     model.meshes[vertexIndex].shaderIndex == shader);
        } else if (tag == 0x00134c02u) {
            if (!elements || materialIndex >= model.meshes.size())
                return Fail(error, "solid material has no element");
            return Name(data, model.meshes[materialIndex++].materialName, error);
        }
        return true;
    }, error)) return false;
    if (!header || !elements || (indexCount && !indices) || vertexIndex != model.meshes.size())
        return Fail(error, "incomplete solid geometry");
    for (const auto& mesh : model.meshes) {
        if (mesh.indexOffset > model.indices.size() ||
            mesh.indexCount > model.indices.size() - mesh.indexOffset)
            return Fail(error, "solid element index range exceeds buffer");
    }
    return true;
}

bool Object(Bytes bytes, std::size_t offset, SolidModel& model, std::string& error) {
    bool object = false, geometry = false, textures = false, lightmaps = false;
    unsigned textureCount = 0, lightmapCount = 0;
    if (!Chunks(bytes, offset, [&](std::uint32_t tag, Bytes data, std::size_t at) {
        if (tag == 0x00134011u) {
            if (object || !Align(data, at, 15, error) || data.size() < 0xa1)
                return Fail(error, "invalid solid object record");
            object = true;
            model.flags = static_cast<std::uint16_t>(data[0x0e] | data[0x0f] << 8);
            std::memcpy(&model.unk_14,data.data()+0x14,2);
            std::memcpy(&model.lodSpan,data.data()+0x9c,4);
            model.key = Word(data.data() + 0x10);
            textureCount = static_cast<std::int8_t>(data[0x19]) > 0 ? data[0x19] : 0;
            lightmapCount = static_cast<std::int8_t>(data[0x1a]) > 0 ? data[0x1a] : 0;
            Floats(model.minimum, data.data() + 0x20);
            Floats(model.maximum, data.data() + 0x30);
            Floats(model.transform, data.data() + 0x40);
            return Name(data.subspan(0xa0), model.name, error);
        }
        if (!object) return Fail(error, "solid child precedes object record");
        if (tag == 0x00134012u || tag == 0x00134013u) {
            const auto count = tag == 0x00134012u ? textureCount : lightmapCount;
            if (count > data.size() / 8) return Fail(error, "truncated solid resource table");
            auto& keys = tag == 0x00134012u ? model.textureKeys : model.lightmapKeys;
            keys.resize(count);
            for (unsigned i = 0; i < count; ++i) keys[i] = Word(data.data() + i * 8);
            (tag == 0x00134012u ? textures : lightmaps) = true;
        } else if (tag == 0x0013401au) {
            if (!Align(data, at, 15, error))
                return Fail(error, "truncated solid marker table");
            // ObjectPackage 5070E0 replaces the header count after alignment.
            model.markers.resize(data.size() / 80);
            for (auto& marker : model.markers) {
                std::copy_n(data.data(), 80, marker.begin());
                data = data.subspan(80);
            }
        } else if (tag == 0x80134100u) {
            if (geometry) return Fail(error, "duplicate solid geometry");
            geometry = true;
            return Geometry(data, at, model, error);
        }
        return true;
    }, error)) return false;
    if (!object || (textureCount && !textures) || (lightmapCount && !lightmaps))
        return Fail(error, "incomplete solid object");
    return true;
}

bool List(Bytes bytes, std::size_t offset, std::vector<SolidModel>& models, std::string& error,
          std::span<const std::uint32_t> selectedKeys = {}) {
    return Chunks(bytes, offset, [&](std::uint32_t tag, Bytes payload, std::size_t at) {
        if (tag != 0x80134010u) return true;
        if (!selectedKeys.empty()) {
            bool selected=false;
            // ObjectPackage's header precedes its heavy geometry buffers.
            // Read its key without allocating unrelated shared part models.
            if (!Chunks(payload,at,[&](std::uint32_t child,Bytes data,std::size_t position) {
                if (child != 0x00134011u) return true;
                if (!Align(data,position,15,error) || data.size()<0xa1)
                    return Fail(error,"invalid solid object record");
                const auto key=Word(data.data()+0x10);
                selected=std::find(selectedKeys.begin(),selectedKeys.end(),key)!=selectedKeys.end();
                return true;
            },error)) return false;
            if (!selected) return true;
        }
        SolidModel model;
        if (!Object(payload, at, model, error)) return false;
        models.push_back(std::move(model));
        return true;
    }, error);
}
}  // namespace

bool SolidArchive::RegisterList(Bytes payload, std::size_t offset, std::string& error) {
    std::vector<SolidModel> added;
    if (!List(payload, offset, added, error)) return false;
    models_.insert(models_.end(), std::make_move_iterator(added.begin()),
                   std::make_move_iterator(added.end()));
    error.clear();
    return true;
}

bool SolidArchive::Load(const std::filesystem::path& path, std::string& error) {
    file::ResourceBundle bundle;
    if (!bundle.Read(path, error)) return false;
    return RegisterBundle(bundle.Bytes(),error);
}

bool SolidArchive::RegisterBundle(Bytes bytes,std::string& error,
                                  std::span<const std::uint32_t> selectedKeys) {
    std::vector<SolidModel> added;
    if (!Chunks(bytes, 0, [&](std::uint32_t tag, Bytes payload, std::size_t at) {
        return tag != 0x80134000u || List(payload, at, added, error,selectedKeys);
    }, error)) return false;
    models_.insert(models_.end(), std::make_move_iterator(added.begin()),
                   std::make_move_iterator(added.end()));
    error.clear();
    return true;
}

const SolidModel* SolidArchive::Find(std::uint32_t key) const {
    for (auto i = models_.rbegin(); i != models_.rend(); ++i) if (i->key == key) return &*i;
    return nullptr;
}

const SolidModel* SolidArchive::Find(std::string_view name) const {
    for (auto i = models_.rbegin(); i != models_.rend(); ++i) if (i->name == name) return &*i;
    return nullptr;
}
}  // namespace nfs::render
