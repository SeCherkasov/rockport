#include "game/render/resources/texture_archive.h"

#include "game/file/archives/resource_bundle.h"
#include "game/file/archives/resource_block.h"
#include "platform/render/native.h"
#include "platform/read_only_file_view.h"

#include <algorithm>
#include <bit>
#include <iterator>
#include <utility>
#include <stdexcept>

namespace nfs::render {
namespace {
using Bytes = std::span<const unsigned char>;
using Format = platform::render::gpu::Format;

unsigned Read32(Bytes bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw std::runtime_error("truncated texture field");
    return unsigned(bytes[offset]) | unsigned(bytes[offset + 1]) << 8 |
           unsigned(bytes[offset + 2]) << 16 | unsigned(bytes[offset + 3]) << 24;
}

template<class Visitor> void Chunks(Bytes bytes, Visitor visit) {
    std::size_t offset = 0;
    while (offset != bytes.size()) {
        if (bytes.size() - offset < 8)
            throw std::runtime_error("truncated texture chunk");
        const unsigned tag = Read32(bytes, offset);
        const unsigned size = Read32(bytes, offset + 4);
        offset += 8;
        if (size > bytes.size() - offset)
            throw std::runtime_error("texture chunk exceeds its parent");
        visit(tag, bytes.subspan(offset, size));
        offset += size;
    }
}

unsigned BlockBytes(Format format) {
    return format == Format::BC1 ? 8 :
           format == Format::BC2 || format == Format::BC3 ? 16 : 0;
}

std::size_t LevelBytes(Format format, unsigned width, unsigned height) {
    const unsigned block = BlockBytes(format);
    return block ? std::size_t((width + 3) / 4) * ((height + 3) / 4) * block :
                   std::size_t(width) * height * 4;
}

TextureAsset ParseTexture(Bytes record, Bytes platform, Bytes pixels, bool retainTopLevels, unsigned origin = 0) {
    const unsigned dimensions = Read32(record, 0x44);
    TextureAsset texture;
    texture.key = Read32(record, 0x24);
    texture.effectKey = Read32(record, 0x28);
    const char* name = reinterpret_cast<const char*>(record.data() + 12);
    const auto end = std::find(name, name + 24, '\0');
    texture.name.assign(name, end);
    texture.width = dimensions & 65535;
    texture.height = dimensions >> 16;
    texture.levels = record[0x4e];
    texture.retainTopLevels = retainTopLevels;
    texture.addressMode = record[0x4f];
    texture.sortPriority = record[0x51];
    texture.sortMode = record[0x54];
    texture.alphaTest = record[0x55];
    texture.blendType = record[0x56];
    texture.surfaceFlags = record[0x57];
    texture.uvAnimation.kind = std::bit_cast<std::int8_t>(record[0x52]);
    const auto signedShort = [&](unsigned offset) {
        return std::bit_cast<std::int16_t>(std::uint16_t(unsigned(record[offset]) |
            unsigned(record[offset + 1]) << 8));
    };
    texture.uvAnimation.period = signedShort(0x58);
    for (unsigned axis = 0; axis < 2; ++axis) {
        texture.uvAnimation.speed[axis] = signedShort(0x5a + axis * 2);
        texture.uvAnimation.offset[axis] = signedShort(0x5e + axis * 2);
    }
    unsigned maxLevels = 1;
    for (unsigned extent = std::max(texture.width, texture.height); extent > 1; extent >>= 1)
        ++maxLevels;
    if (!texture.width || !texture.height || !texture.levels || texture.levels > maxLevels)
        throw std::runtime_error("invalid texture dimensions or mip count: " + texture.name);
    const unsigned format = Read32(platform, 20);
    switch (format) {
    case 21: case 22: case 41: texture.format = Format::BGRA8; break;
    case 0x31545844u: texture.format = Format::BC1; break;
    case 0x33545844u: texture.format = Format::BC2; break;
    case 0x35545844u: texture.format = Format::BC3; break;
    default: throw std::runtime_error("unsupported PC texture format: " + texture.name);
    }
    const unsigned start = Read32(record, 0x30);
    if(start < origin) throw std::runtime_error("invalid texture pixel origin");
    const unsigned offset = start - origin;
    const unsigned size = Read32(record, 0x38);
    if (offset > pixels.size() || size > pixels.size() - offset)
        throw std::runtime_error("texture pixels exceed their chunk: " + texture.name);
    std::size_t total = 0;
    for (unsigned level = 0; level < texture.levels; ++level)
        total += LevelBytes(texture.format, std::max(1u, texture.width >> level),
                            std::max(1u, texture.height >> level));
    const std::size_t stored = format == 41 ? total / 4 : total;
    if (stored > size)
        throw std::runtime_error("truncated texture mip chain: " + texture.name);
    if (format == 41) {
        // 0x006DDD90 expands P8 through the palette bound from +0x34.
        const unsigned paletteStart = Read32(record, 0x34);
        if(paletteStart < origin) throw std::runtime_error("invalid texture palette origin");
        const unsigned palette = paletteStart - origin;
        if (Read32(record, 0x3c) < 1024 || palette > pixels.size() ||
            pixels.size() - palette < 1024)
            throw std::runtime_error("truncated texture palette: " + texture.name);
        texture.pixels.resize(total);
        for (std::size_t pixel = 0; pixel < stored; ++pixel)
            std::copy_n(pixels.data() + palette + pixels[offset + pixel] * 4,
                        4, texture.pixels.data() + pixel * 4);
    } else {
        texture.pixels.assign(pixels.begin() + offset, pixels.begin() + offset + total);
        if (format == 22)
            for (std::size_t alpha = 3; alpha < total; alpha += 4)
                texture.pixels[alpha] = 255;
    }
    return texture;
}

void ParsePack(Bytes pack, std::vector<TextureAsset>& textures, std::size_t fileOffset = 8,
               std::span<const std::uint32_t> keys = {}) {
    const auto wanted=[keys](std::uint32_t key) {
        return keys.empty() || std::find(keys.begin(),keys.end(),key)!=keys.end();
    };
    Bytes records, platforms, pixels, streamed;
    bool retainTopLevels = false;
    Chunks(pack, [&](unsigned section, Bytes body) {
        if (section != 0xb3310000u && section != 0xb3320000u) return;
        Chunks(body, [&](unsigned tag, Bytes data) {
            if (tag == 0x33310001u && data.size() >= 0x20) {
                // AcquireStreamStrings (507A08) hashes the pack name at header+4.
                unsigned hash = 0xffffffffu;
                for (auto byte : data.subspan(4, 0x1c)) {
                    if (!byte) break;
                    hash = hash * 33u + byte;
                }
                retainTopLevels = hash == 0x03e871f1u;
            }
            Bytes* slot = tag == 0x33310004u ? &records :
                          tag == 0x33310005u ? &platforms :
                          tag == 0x33310003u ? &streamed :
                          tag == 0x33320002u ? &pixels : nullptr;
            if (!slot) return;
            if (!slot->empty()) throw std::runtime_error("duplicate texture table");
            *slot = data;
        });
    });
    if (!streamed.empty()) {
        if (!records.empty() || streamed.size() % 24)
            throw std::runtime_error("invalid streamed texture table");
        // 503240 binds TextureInfo at decoded end-0x9c and its platform
        // record at end-0x20. Pixels precede both records in the stream.
        for (std::size_t offset = 0; offset < streamed.size(); offset += 24) {
            const auto entry = streamed.subspan(offset, 24);
            if (!wanted(Read32(entry,0))) continue;
            const std::size_t source = Read32(entry, 4), size = Read32(entry, 8);
            if (source < fileOffset || source - fileOffset > pack.size() ||
                size > pack.size() - (source - fileOffset))
                throw std::runtime_error("streamed texture exceeds its pack");
            std::vector<unsigned char> decoded;
            if (!file::DecodeResourceBlock(pack.subspan(source - fileOffset, size), decoded) ||
                decoded.size() != Read32(entry, 12) || decoded.size() < 156)
                throw std::runtime_error("cannot decode streamed texture");
            const auto image = Bytes(decoded);
            const auto record = image.subspan(image.size() - 156, 124);
            if (Read32(record, 0x24) != Read32(entry, 0))
                throw std::runtime_error("streamed texture key mismatch");
            textures.push_back(ParseTexture(record,image.last(32),image.first(image.size()-156),retainTopLevels,
                                             Read32(record,0x30)));
        }
        return;
    }
    if (records.empty()) return;
    // PC pack tables, read by 0x00507B50/0x00506090. Pixel payload begins
    // 120 bytes into 0x33320002, as in the existing native TPK writer.
    if (records.size() % 124 || platforms.size() != records.size() / 124 * 32 ||
        pixels.size() < 120)
        throw std::runtime_error("invalid PC texture table extents");
    pixels = pixels.subspan(120);
    for (std::size_t index = 0; index < records.size() / 124; ++index) {
        const Bytes record = records.subspan(index * 124, 124);
        if (!wanted(Read32(record,0x24))) continue;
        const Bytes platform = platforms.subspan(index * 32, 32);
        textures.push_back(ParseTexture(record,platform,pixels,retainTopLevels));
    }
}
}  // namespace

TextureArchive::~TextureArchive() { ReleaseImages(); }

bool TextureArchive::Load(const std::filesystem::path& path, std::string& error,
                          std::optional<std::uint32_t> selectedKey) {
    const auto first=textures_.size();
    const auto keys=selectedKey ? std::span(&*selectedKey,1) : std::span<std::uint32_t>();
    if (!LoadMatching(path,keys,error)) return false;
    if (selectedKey && textures_.size()==first) {
        error=path.string()+": missing requested authored texture";
        return false;
    }
    return true;
}

bool TextureArchive::LoadMatching(const std::filesystem::path& path,
                                  std::span<const std::uint32_t> keys,std::string& error) {
    error.clear();
    try {
        // StreamEntryTransfer::Begin (500D80) reads the selected entry. A
        // filtered lookup must not copy every other image in a raw TPK.
        platform::ReadOnlyFileView view;
        file::ResourceBundle bundle;
        Bytes image;
        if (!keys.empty() && view.Open(path) && view.Bytes().size() >= 4 &&
            Read32(view.Bytes(), 0) == 0xb3300000u) {
            image = view.Bytes();
        } else {
            if (!bundle.Read(path, error)) return false;
            image = bundle.Bytes();
        }
        TextureArchive staged;
        Chunks(image, [&](unsigned tag, Bytes data) {
            if (tag == 0xb3300000u)
                ParsePack(data, staged.textures_, std::size_t(data.data() - image.data()), keys);
        });
        // Empty FrontA.BUN is a valid stock archive. Non-texture chunks in
        // mixed BUN files remain owned by their corresponding resource loaders.
        Append(std::move(staged.textures_));
        return true;
    } catch (const std::exception& failure) {
        error = path.string() + ": " + failure.what();
        return false;
    }
}

bool TextureArchive::RegisterPack(std::span<const std::uint8_t> payload, std::string& error,
                                 std::size_t payloadFileOffset) {
    error.clear();
    try {
        std::vector<TextureAsset> added;
        ParsePack(payload, added, payloadFileOffset);
        Append(std::move(added));
        return true;
    } catch (const std::exception& failure) {
        error = failure.what();
        return false;
    }
}

bool TextureArchive::AppendDecoded(const TextureArchive& source,std::string& error) {
    error.clear();
    try {
        std::vector<TextureAsset> added(source.textures_);
        Append(std::move(added));
        return true;
    } catch(const std::exception& failure) {
        error=std::string("cannot append decoded texture source: ")+failure.what();
        return false;
    }
}

void TextureArchive::Append(std::vector<TextureAsset>&& added) {
    textures_.reserve(textures_.size() + added.size());
    images_.resize(textures_.size() + added.size(), nullptr);
    for(auto& texture:added) {
        latest_[texture.key]=textures_.size();
        textures_.push_back(std::move(texture));
    }
}

const TextureAsset* TextureArchive::Find(std::uint32_t key) const {
    const auto found=latest_.find(key);
    return found==latest_.end()?nullptr:&textures_[found->second];
}

bool TextureArchive::Upload(void* device, std::string& error, unsigned dropTopLevels,
                            const std::function<bool()>& loadingFrame) {
    return UploadImages(device,error,std::nullopt,dropTopLevels,loadingFrame);
}

bool TextureArchive::EnsureImage(std::uint32_t key, std::string& error) {
    return EnsureImage(device_,key,error);
}

bool TextureArchive::EnsureImage(void* device,std::uint32_t key,std::string& error) {
    const auto found=latest_.find(key);
    if(found!=latest_.end())return UploadImages(device,error,found->second);
    error = "cannot upload an absent authored texture";
    return false;
}

bool TextureArchive::UploadImages(void* device, std::string& error,
                                std::optional<std::size_t> selected, unsigned dropTopLevels,
                                const std::function<bool()>& loadingFrame) {
    using namespace platform::render;
    error.clear();
    if (!device || (device_ && device_ != device)) {
        error = "texture archive requires its owning graphics device";
        return false;
    }
    std::vector<std::pair<std::size_t, void*>> created;
    const auto first=selected.value_or(0),end=selected ? first+1 : textures_.size();
    for (std::size_t index = first; index < end; ++index) {
        if (images_[index]) continue;
        if(loadingFrame&&!loadingFrame()) {
            for(const auto& entry:created)native::ReleaseObject(entry.second);
            return false;
        }
        const auto& texture = textures_[index];
        void* image = nullptr;
        // Init_6DDD90 drops levels when creating a new GPU texture. Already
        // resident images retain their original size across detail changes.
        const unsigned firstMip = texture.retainTopLevels ? 0 : std::min(dropTopLevels, texture.levels-1);
        bool success = native::CreateImage(device, {{std::max(1u,texture.width >> firstMip), std::max(1u,texture.height >> firstMip)},
            texture.format, texture.levels-firstMip}, &image) == 0 && image;
        std::size_t offset = 0;
        for (unsigned level = 0; success && level < texture.levels; ++level) {
            const unsigned width = std::max(1u, texture.width >> level);
            const unsigned height = std::max(1u, texture.height >> level);
            const unsigned block = BlockBytes(texture.format);
            const unsigned pitch = block ? ((width + 3) / 4) * block : width * 4;
            const auto bytes = LevelBytes(texture.format, width, height);
            if (level >= firstMip) success = native::UploadImage(image, level-firstMip, texture.pixels.data() + offset,
                                          pitch, static_cast<unsigned>(bytes)) == 0;
            offset += bytes;
        }
        if (!success) {
            if (image) native::ReleaseObject(image);
            for (const auto& entry : created) native::ReleaseObject(entry.second);
            error = "cannot upload authored texture: " + texture.name;
            return false;
        }
        created.emplace_back(index, image);
    }
    for (const auto& entry : created) images_[entry.first] = entry.second;
    device_ = device;
    return true;
}

void* TextureArchive::Image(std::uint32_t key) const {
    const auto found=latest_.find(key);
    return found==latest_.end()?nullptr:images_[found->second];
}

void TextureArchive::TakeRange(TextureArchive& source,std::size_t first,std::size_t count) {
    if(!count)return;
    // Adjacent regions usually retain most of the same packs. Reserve the
    // previous working set once before moving its first texture range.
    const auto capacity=textures_.empty()?source.textures_.size():textures_.size()+count;
    textures_.reserve(capacity);
    images_.reserve(capacity);
    for(std::size_t i=first;i<first+count;++i) {
        latest_[source.textures_.at(i).key]=textures_.size();
        textures_.push_back(std::move(source.textures_.at(i)));
        images_.push_back(std::exchange(source.images_.at(i),nullptr));
    }
    device_=source.device_;
}

void TextureArchive::UnloadAfter(std::size_t retained) {
    if(retained>=textures_.size()) return;
    for(std::size_t i=retained;i<images_.size();++i)
        if(images_[i]) platform::render::native::ReleaseObject(images_[i]);
    images_.resize(retained);
    textures_.resize(retained);
    latest_.clear();
    for(std::size_t i=0;i<retained;++i)latest_[textures_[i].key]=i;
}

void TextureArchive::ReleaseImages() {
    for (void*& image : images_) {
        if (image) platform::render::native::ReleaseObject(image);
        image = nullptr;
    }
    device_ = nullptr;
}

}  // namespace nfs::render
