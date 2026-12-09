#include <cstdint>
#include <sstream>
#include "game/render/lighting/xbox360_environment_format.h"
#include <array>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <system_error>
#include <vector>
#include "game/file/archives/block_decompression.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;

struct PatchInfo {
    std::uint64_t inputSize;
    std::uint64_t outputSize;
    std::uint32_t inputCrc;
    std::uint32_t outputCrc;
    std::size_t dataOffset;
    std::uint32_t patchCrc;
};

std::uint32_t Crc32(const std::uint8_t* bytes, std::size_t size) {
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t index = 0; index < size; ++index) {
        crc ^= bytes[index];
        for (unsigned bit = 0; bit < 8; ++bit) {
            const std::uint32_t mask = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return ~crc;
}

std::uint32_t ChangedBytes(std::uint32_t before,std::uint32_t after) {
    std::uint32_t count=0;
    for(unsigned shift=0;shift<32;shift+=8)
        if(((before>>shift)&0xffu)!=((after>>shift)&0xffu)) ++count;
    return count;
}

std::uint32_t ReadLe32(const Bytes& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

bool ReadFile(const fs::path& path, Bytes& bytes, std::string& error) {
    std::error_code ec;
    const std::uintmax_t size = fs::file_size(path, ec);
    if (ec) {
        error = "cannot read size of " + path.string() + ": " + ec.message();
        return false;
    }
    if (size > bytes.max_size() || size > std::numeric_limits<std::size_t>::max()) {
        error = "file is too large: " + path.string();
        return false;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "cannot open " + path.string();
        return false;
    }
    bytes.resize(static_cast<std::size_t>(size));
    if (!bytes.empty()) {
        input.read(reinterpret_cast<char*>(bytes.data()),
                   static_cast<std::streamsize>(bytes.size()));
        if (!input || static_cast<std::size_t>(input.gcount()) != bytes.size()) {
            error = "short read from " + path.string();
            return false;
        }
    }
    return true;
}

bool ReadVarint(const Bytes& patch, std::size_t limit, std::size_t& cursor,
                std::uint64_t& result, std::string& error) {
    result = 0;
    std::uint64_t shift = 1;
    while (cursor < limit) {
        const std::uint8_t byte = patch[cursor++];
        const std::uint64_t low = byte & 0x7fu;
        if (low != 0 && shift > (std::numeric_limits<std::uint64_t>::max() - result) / low) {
            error = "UPS variable integer overflow";
            return false;
        }
        result += low * shift;
        if ((byte & 0x80u) != 0) return true;
        if (shift > std::numeric_limits<std::uint64_t>::max() / 128u) {
            error = "UPS variable integer overflow";
            return false;
        }
        shift *= 128u;
        if (result > std::numeric_limits<std::uint64_t>::max() - shift) {
            error = "UPS variable integer overflow";
            return false;
        }
        result += shift;
    }
    error = "truncated UPS variable integer";
    return false;
}

bool ParsePatch(const Bytes& bytes, PatchInfo& info, std::string& error) {
    if (bytes.size() < 18 || bytes[0] != 'U' || bytes[1] != 'P' ||
        bytes[2] != 'S' || bytes[3] != '1') {
        error = "invalid or truncated UPS1 patch";
        return false;
    }
    const std::size_t patchCrcOffset = bytes.size() - 4;
    if (Crc32(bytes.data(), patchCrcOffset) != ReadLe32(bytes, patchCrcOffset)) {
        error = "UPS patch CRC mismatch";
        return false;
    }
    const std::size_t dataEnd = bytes.size() - 12;
    std::size_t cursor = 4;
    if (!ReadVarint(bytes, dataEnd, cursor, info.inputSize, error) ||
        !ReadVarint(bytes, dataEnd, cursor, info.outputSize, error)) return false;
    if (cursor > dataEnd) {
        error = "truncated UPS size header";
        return false;
    }
    info.inputCrc = ReadLe32(bytes, dataEnd);
    info.outputCrc = ReadLe32(bytes, dataEnd + 4);
    info.dataOffset = cursor;
    info.patchCrc = ReadLe32(bytes, patchCrcOffset);
    if (info.inputSize > std::numeric_limits<std::size_t>::max() ||
        info.outputSize > std::numeric_limits<std::size_t>::max()) {
        error = "UPS input or output size exceeds host address space";
        return false;
    }
    return true;
}

std::string Hex(std::uint32_t value) {
    std::string result = "0x";
    char digits[9]{};
    for (int index = 7; index >= 0; --index) {
        const unsigned digit = value & 0xfu;
        digits[index] = static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
        value >>= 4;
    }
    result += digits;
    return result;
}

bool SameExistingFile(const fs::path& left, const fs::path& right) {
    std::error_code ec;
    if (!fs::exists(left, ec) || ec || !fs::exists(right, ec) || ec) return false;
    return fs::equivalent(left, right, ec) && !ec;
}

bool WriteAtomically(const fs::path& output, const Bytes& bytes, std::string& error) {
    const fs::path temporary = output.string() + ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file) {
            error = "cannot create temporary output " + temporary.string();
            return false;
        }
        if (!bytes.empty()) {
            file.write(reinterpret_cast<const char*>(bytes.data()),
                       static_cast<std::streamsize>(bytes.size()));
        }
        file.flush();
        if (!file) {
            error = "failed writing temporary output " + temporary.string();
            file.close();
            std::error_code ignored;
            fs::remove(temporary, ignored);
            return false;
        }
    }
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), output.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = "cannot atomically replace output " + output.string();
        std::error_code ignored;
        fs::remove(temporary, ignored);
        return false;
    }
#else
    std::error_code ec;
    fs::rename(temporary, output, ec);
    if (ec) {
        error = "cannot atomically replace output " + output.string() + ": " + ec.message();
        std::error_code ignored;
        fs::remove(temporary, ignored);
        return false;
    }
#endif
    return true;
}

struct GeometryChange { std::uint32_t key, element, before, after; };
struct NameChange { std::uint32_t key, slot, before, after; };
struct PackageView {
    std::uint32_t key = 0;
    std::vector<GeometryChange> geometry;
    std::vector<NameChange> names;
    std::vector<std::vector<NameChange>> nameRecords;
};

bool Range(std::size_t offset, std::size_t length, std::size_t size) {
    return offset <= size && length <= size - offset;
}

std::size_t AlignPayload(std::size_t chunk, std::size_t mask) {
    return (chunk + 8u + mask) & ~mask;
}

bool ParsePackage(const Bytes& bytes, std::size_t start, PackageView& result,
                  std::size_t& next) {
    if (!Range(start, 8, bytes.size()) || ReadLe32(bytes, start) != 0x80134010u)
        return false;
    const std::uint32_t payloadSize = ReadLe32(bytes, start + 4);
    if (!Range(start + 8, payloadSize, bytes.size())) return false;
    const std::size_t end = start + 8u + payloadSize;
    std::size_t cursor = start + 8u;
    std::size_t object = 0;
    std::vector<std::pair<std::size_t,std::size_t>> nameChunks;
    std::size_t geometry = 0, geometrySize = 0;
    unsigned objectCount = 0;
    while (cursor < end) {
        if (!Range(cursor, 8, end)) return false;
        const auto id = ReadLe32(bytes, cursor);
        const auto length = ReadLe32(bytes, cursor + 4);
        if (!Range(cursor + 8u, length, end)) return false;
        const std::size_t payload = cursor + 8u;
        if (id == 0x00134011u) {
            const auto aligned = AlignPayload(cursor, 0xfu);
            if (!Range(aligned, 0x14, payload + length)) return false;
            object = aligned;
            result.key = ReadLe32(bytes, object + 0x10u);
            ++objectCount;
        } else if (id == 0x00134012u) {
            nameChunks.emplace_back(payload,length);
        } else if (id == 0x80134100u) {
            geometry = payload;
            geometrySize = length;
        }
        cursor = payload + length;
    }
    if (cursor != end || objectCount != 1 || object == 0) return false;
    const int nameCount = static_cast<std::int8_t>(bytes[object + 0x19u]);
    if (nameCount < 0 || (nameCount != 0 && nameChunks.empty())) return false;
    for(const auto& [names,namesSize]:nameChunks) {
        const std::size_t nameEntries=namesSize/8u;
        if(nameEntries>127u) return false;
        std::vector<NameChange> record;
        record.reserve(nameEntries);
        for (std::size_t slot = 0; slot < nameEntries; ++slot) {
            const auto value = ReadLe32(bytes, names + slot * 8u);
            record.push_back({result.key, static_cast<std::uint32_t>(slot), value, value});
        }
        result.nameRecords.push_back(std::move(record));
    }
    if(!result.nameRecords.empty()) result.names=result.nameRecords.back();
    if(nameCount!=0 && result.names.size()<static_cast<std::size_t>(nameCount)) return false;
    if (geometry != 0) {
        const std::size_t geometryEnd = geometry + geometrySize;
        cursor = geometry;
        std::uint32_t elementCount = 0;
        bool haveHeader = false;
        while (cursor < geometryEnd) {
            if (!Range(cursor, 8, geometryEnd)) return false;
            const auto id = ReadLe32(bytes, cursor);
            const auto length = ReadLe32(bytes, cursor + 4);
            if (!Range(cursor + 8u, length, geometryEnd)) return false;
            const bool alignedChunk=id==0x00134900u || id==0x00134b02u ||
                id==0x00134b03u || id==0x00134b01u;
            const std::size_t aligned=alignedChunk
                ? AlignPayload(cursor,id==0x00134b01u?0x7fu:0xfu)
                : cursor+8u;
            if (aligned > cursor + 8u + length) return false;
            if (id == 0x00134900u) {
                if (!Range(aligned, 0x30u, cursor + 8u + length)) return false;
                elementCount = ReadLe32(bytes, aligned + 0x10u);
                haveHeader = true;
            } else if (id == 0x00134b02u) {
                if (!haveHeader || elementCount > (cursor + 8u + length - aligned) / 0x68u)
                    return false;
                for (std::uint32_t index = 0; index < elementCount; ++index) {
                    const auto format = ReadLe32(bytes, aligned + index * 0x68u + 0x30u);
                    result.geometry.push_back({result.key, index, format, format});
                }
            }
            cursor += static_cast<std::size_t>(length) + 8u;
        }
        if (cursor != geometryEnd) return false;
    }
    next = end;
    return true;
}

void AppendLe32(Bytes& output, std::uint32_t value) {
    output.push_back(static_cast<std::uint8_t>(value));
    output.push_back(static_cast<std::uint8_t>(value >> 8));
    output.push_back(static_cast<std::uint8_t>(value >> 16));
    output.push_back(static_cast<std::uint8_t>(value >> 24));
}

int GeometryDiff(const fs::path& baselinePath, const fs::path& targetPath,
                 const fs::path& outputPath) {
    Bytes baseline, target;
    std::string error;
    if (!ReadFile(baselinePath, baseline, error) || !ReadFile(targetPath, target, error)) {
        std::cerr << "profile resource patch: " << error << '\n'; return 1;
    }
    if (baseline.size() != target.size()) {
        std::cerr << "profile geometry: source bundle sizes differ\n"; return 1;
    }
    const auto baselineCrc=Crc32(baseline.data(),baseline.size());
    const auto targetCrc=Crc32(target.data(),target.size());
    if (baseline.size()!=532663556u || baselineCrc!=0xbd947661u || targetCrc!=0xae90f386u) {
        std::cerr << "profile geometry: source size/CRC does not match the validated PC and Xbox bundles\n";
        return 1;
    }
    std::size_t totalDiffBytes=0;
    for(std::size_t i=0;i<baseline.size();++i)
        if(baseline[i]!=target[i]) ++totalDiffBytes;
    std::vector<GeometryChange> geometryChanges;
    std::vector<NameChange> nameChanges;
    std::size_t cursor=0;
    unsigned packages=0;
    std::size_t rawGeometryChanges=0,rawNameChanges=0;
    std::size_t geometryDiffBytes=0,nameDiffBytes=0;
    while(cursor+8u<=baseline.size()) {
        if(ReadLe32(baseline,cursor)!=0x80134010u) { ++cursor; continue; }
        PackageView a,b;
        std::size_t nextA=cursor,nextB=cursor;
        if(!ParsePackage(baseline,cursor,a,nextA) ||
           ReadLe32(target,cursor)!=0x80134010u ||
           !ParsePackage(target,cursor,b,nextB)) { ++cursor; continue; }
        if(nextA!=nextB) {
            std::cerr << "profile geometry: package extents differ at " << cursor << '\n'; return 1;
        }
        ++packages;
        if (a.key != b.key || a.geometry.size() != b.geometry.size() ||
            a.names.size() != b.names.size() || a.nameRecords.size()!=b.nameRecords.size()) {
            std::cerr << "profile geometry: package structure differs at " << cursor << '\n'; return 1;
        }
        for (std::size_t index = 0; index < a.geometry.size(); ++index) {
            const auto& x = a.geometry[index]; const auto& y = b.geometry[index];
            if (x.element != y.element || x.key != y.key) {
                std::cerr << "profile geometry: element layout differs\n"; return 1;
            }
            if (x.before != y.before) {
                if(x.before!=0u || y.before!=6u) {
                    std::cerr << "profile geometry: unexpected shader-index delta for key "
                              << x.key << " element " << x.element << '\n'; return 1;
                }
                ++rawGeometryChanges;
                geometryDiffBytes+=ChangedBytes(x.before,y.before);
                geometryChanges.push_back({x.key, x.element, x.before, y.before});
            }
        }
        for (std::size_t index = 0; index < a.names.size(); ++index) {
            const auto& x = a.names[index]; const auto& y = b.names[index];
            if (x.slot != y.slot || x.key != y.key) {
                std::cerr << "profile geometry: name layout differs\n"; return 1;
            }
            if (x.before != y.before) {
                if(y.before!=0x0bddf918u) {
                    std::cerr << "profile geometry: unexpected Names target hash for key "
                              << x.key << " slot " << x.slot << '\n'; return 1;
                }
                ++rawNameChanges;
                nameDiffBytes+=ChangedBytes(x.before,y.before);
                nameChanges.push_back({x.key, x.slot, x.before, y.before});
            }
        }
        for(std::size_t recordIndex=0;recordIndex<a.nameRecords.size();++recordIndex) {
            const auto& ar=a.nameRecords[recordIndex]; const auto& br=b.nameRecords[recordIndex];
            if(ar.size()!=br.size()) { std::cerr << "profile geometry: Names record extents differ\n"; return 1; }
            if(recordIndex+1==a.nameRecords.size()) continue;
            for(std::size_t slot=0;slot<ar.size();++slot)
                if(ar[slot].before!=br[slot].before) ++rawNameChanges;
        }
        cursor=nextA;
    }
    auto deduplicate=[](auto& entries,auto less,auto same) {
        std::sort(entries.begin(),entries.end(),less);
        auto output=entries.begin();
        for(auto it=entries.begin();it!=entries.end();++it) {
            if(output!=entries.begin() && same(*(output-1),*it)) {
                if((output-1)->before!=it->before || (output-1)->after!=it->after)
                    return false;
                continue;
            }
            *output++=*it;
        }
        entries.erase(output,entries.end());
        return true;
    };
    if(!deduplicate(geometryChanges,[](const GeometryChange&a,const GeometryChange&b){
            return a.key<b.key || (a.key==b.key && a.element<b.element);
        },[](const GeometryChange&a,const GeometryChange&b){return a.key==b.key&&a.element==b.element;}) ||
       !deduplicate(nameChanges,[](const NameChange&a,const NameChange&b){
            return a.key<b.key || (a.key==b.key && a.slot<b.slot);
        },[](const NameChange&a,const NameChange&b){return a.key==b.key&&a.slot==b.slot;})) {
        std::cerr << "profile geometry: repeated package identity has conflicting deltas\n";
        return 1;
    }
    if (packages == 0 || totalDiffBytes!=1873u || rawGeometryChanges!=570u || rawNameChanges!=318u ||
        geometryChanges.size()!=563u || nameChanges.size()!=291u) {
        std::cerr << "profile geometry: expected byte delta 1873, live 570/318 and unique 563/291; got bytes "
                  << totalDiffBytes << " active " << rawGeometryChanges << '/' << rawNameChanges << " unique "
                  << geometryChanges.size() << '/' << nameChanges.size()
                  << " in " << packages << " packages\n";
        return 1;
    }
    if(totalDiffBytes<geometryDiffBytes+nameDiffBytes ||
       totalDiffBytes-geometryDiffBytes-nameDiffBytes!=31u) {
        std::cerr << "profile geometry: unclassified bundle bytes do not match the 11 separately witnessed metadata ranges\n";
        return 1;
    }
    std::vector<unsigned> geometryOccurrences(geometryChanges.size(),0u),
                          nameOccurrences(nameChanges.size(),0u);
    cursor=0;
    while(cursor+8u<=baseline.size()) {
        if(ReadLe32(baseline,cursor)!=0x80134010u) { ++cursor; continue; }
        PackageView a,b;
        std::size_t nextA=cursor,nextB=cursor;
        if(!ParsePackage(baseline,cursor,a,nextA) ||
           ReadLe32(target,cursor)!=0x80134010u ||
           !ParsePackage(target,cursor,b,nextB)) { ++cursor; continue; }
        if(nextA!=nextB || a.key!=b.key || a.geometry.size()!=b.geometry.size() ||
           a.names.size()!=b.names.size()) {
            std::cerr << "profile geometry: package pairing changed during validation\n"; return 1;
        }
        for(std::size_t i=0;i<a.geometry.size();++i) {
            const auto& x=a.geometry[i]; const auto& y=b.geometry[i];
            auto it=std::lower_bound(geometryChanges.begin(),geometryChanges.end(),x,
                [](const GeometryChange&left,const GeometryChange&right) {
                    return left.key<right.key || (left.key==right.key && left.element<right.element);
                });
            if(it!=geometryChanges.end() && it->key==x.key && it->element==x.element) {
                const auto index=static_cast<std::size_t>(it-geometryChanges.begin());
                if(x.before!=it->before || y.before!=it->after) {
                    std::cerr << "profile geometry: key/element has an unchanged or conflicting duplicate "
                              << x.key << '/' << x.element << '\n'; return 1;
                }
                ++geometryOccurrences[index];
            }
        }
        for(std::size_t i=0;i<a.names.size();++i) {
            const auto& x=a.names[i]; const auto& y=b.names[i];
            auto it=std::lower_bound(nameChanges.begin(),nameChanges.end(),x,
                [](const NameChange&left,const NameChange&right) {
                    return left.key<right.key || (left.key==right.key && left.slot<right.slot);
                });
            if(it!=nameChanges.end() && it->key==x.key && it->slot==x.slot) {
                const auto index=static_cast<std::size_t>(it-nameChanges.begin());
                if(x.before!=it->before || y.before!=it->after) {
                    std::cerr << "profile geometry: key/slot has an unchanged or conflicting duplicate "
                              << x.key << '/' << x.slot << '\n'; return 1;
                }
                ++nameOccurrences[index];
            }
        }
        cursor=nextA;
    }
    if(std::find(geometryOccurrences.begin(),geometryOccurrences.end(),0u)!=geometryOccurrences.end() ||
       std::find(nameOccurrences.begin(),nameOccurrences.end(),0u)!=nameOccurrences.end()) {
        std::cerr << "profile geometry: delta entry has no paired source occurrence\n"; return 1;
    }
    Bytes output;
    output.reserve(40u + (geometryChanges.size() + nameChanges.size()) * 16u);
    output.insert(output.end(), {'X','G','D','1'});
    AppendLe32(output, 1u);
    AppendLe32(output, static_cast<std::uint32_t>(baseline.size()));
    AppendLe32(output, baselineCrc);
    AppendLe32(output, targetCrc);
    AppendLe32(output, static_cast<std::uint32_t>(geometryChanges.size()));
    AppendLe32(output, static_cast<std::uint32_t>(nameChanges.size()));
    for (const auto& entry : geometryChanges) {
        AppendLe32(output, entry.key); AppendLe32(output, entry.element);
        AppendLe32(output, entry.before); AppendLe32(output, entry.after);
    }
    for (const auto& entry : nameChanges) {
        AppendLe32(output, entry.key); AppendLe32(output, entry.slot);
        AppendLe32(output, entry.before); AppendLe32(output, entry.after);
    }
    AppendLe32(output, Crc32(output.data(), output.size()));
    if (!WriteAtomically(outputPath, output, error)) {
        std::cerr << "profile geometry: " << error << '\n'; return 1;
    }
    std::cout << outputPath.string() << " geometry=" << geometryChanges.size()
              << " names=" << nameChanges.size() << " shader_occurrences=" << rawGeometryChanges
              << " active_name_occurrences=" << rawNameChanges << " changed_bytes=" << totalDiffBytes
              << " shader_bytes=" << geometryDiffBytes << " name_bytes=" << nameDiffBytes
              << " external_metadata_bytes=" << (totalDiffBytes-geometryDiffBytes-nameDiffBytes)
              << " bytes=" << output.size()
              << " packages=" << packages << " baseline_crc=" << Hex(baselineCrc)
              << " target_crc=" << Hex(targetCrc) << '\n';
    return 0;
}

bool Apply(const Bytes& patch, const PatchInfo& info, const Bytes& input,
           Bytes& output, std::string& error) {
    if (input.size() != info.inputSize) {
        error = "input size mismatch: expected " + std::to_string(info.inputSize) +
                ", got " + std::to_string(input.size());
        return false;
    }
    if (Crc32(input.data(), input.size()) != info.inputCrc) {
        error = "input CRC mismatch: expected " + Hex(info.inputCrc) +
                ", got " + Hex(Crc32(input.data(), input.size()));
        return false;
    }
    output.assign(static_cast<std::size_t>(info.outputSize), 0);
    const std::size_t copySize = input.size() < output.size() ? input.size() : output.size();
    for (std::size_t index = 0; index < copySize; ++index) output[index] = input[index];

    const std::size_t dataEnd = patch.size() - 12;
    std::size_t cursor = info.dataOffset;
    std::uint64_t position = 0;
    while (cursor < dataEnd) {
        std::uint64_t delta = 0;
        if (!ReadVarint(patch, dataEnd, cursor, delta, error)) return false;
        if (delta > std::numeric_limits<std::uint64_t>::max() - position) {
            error = "UPS patch offset overflow";
            return false;
        }
        position += delta;
        bool terminated = false;
        while (cursor < dataEnd) {
            const std::uint8_t difference = patch[cursor++];
            if (difference == 0) {
                terminated = true;
                break;
            }
            if (position >= output.size()) {
                error = "UPS patch writes beyond declared output size";
                return false;
            }
            output[static_cast<std::size_t>(position)] ^= difference;
            ++position;
        }
        if (!terminated) {
            error = "unterminated UPS XOR run";
            return false;
        }
        if (position == std::numeric_limits<std::uint64_t>::max()) {
            error = "UPS patch offset overflow";
            return false;
        }
        ++position;
    }
    if (Crc32(output.data(), output.size()) != info.outputCrc) {
        error = "output CRC mismatch: expected " + Hex(info.outputCrc) +
                ", got " + Hex(Crc32(output.data(), output.size()));
        return false;
    }
    return true;
}

int FileCrc(const fs::path& path) {
    Bytes bytes;
    std::string error;
    if (!ReadFile(path, bytes, error)) {
        std::cerr << "profile resource patch: " << error << '\n';
        return 1;
    }
    std::cout << path.string() << " size=" << bytes.size()
              << " crc=" << Hex(Crc32(bytes.data(), bytes.size())) << '\n';
    return 0;
}

void Usage() {
    std::cerr << "Usage:\n"
              << "  build_profile_resources inspect <patch.ups>\n"
              << "  build_profile_resources crc32 <file>\n"
              << "  build_profile_resources find <patch.ups> <root>...\n"
              << "  build_profile_resources apply <patch.ups> <input> <output>\n"
              << "  build_profile_resources light-materials <external-directory> <output.bin>\n"
              << "  build_profile_resources environment <reset.nfsms> <Part1.nfsms> <X360Stuff.asi> <lightmaterials.yml> <XenonEffects.asi> <output.bin>\n"
              << "  build_profile_resources gamma-lut <external-PostFX.fx> <output.bin>\n"
              << "  build_profile_resources geometry-diff <PC.bundle> <Xbox.bundle> <output.delta>\n";
}

int Inspect(const fs::path& patchPath) {
    Bytes patch;
    std::string error;
    PatchInfo info{};
    if (!ReadFile(patchPath, patch, error) || !ParsePatch(patch, info, error)) {
        std::cerr << "profile resource patch: " << error << '\n';
        return 1;
    }
    std::cout << patchPath.string() << '\n'
              << "input_size=" << info.inputSize << " input_crc=" << Hex(info.inputCrc) << '\n'
              << "output_size=" << info.outputSize << " output_crc=" << Hex(info.outputCrc) << '\n'
              << "patch_crc=" << Hex(info.patchCrc) << '\n';
    return 0;
}

int Find(const fs::path& patchPath, int rootCount, char** roots) {
    Bytes patch;
    std::string error;
    PatchInfo info{};
    if (!ReadFile(patchPath, patch, error) || !ParsePatch(patch, info, error)) {
        std::cerr << "profile resource patch: " << error << '\n';
        return 1;
    }
    bool found = false;
    for (int index = 0; index < rootCount; ++index) {
        const fs::path root = roots[index];
        std::error_code ec;
        if (!fs::exists(root, ec)) {
            std::cerr << "skip missing root: " << root.string() << '\n';
            continue;
        }
        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
        const fs::recursive_directory_iterator end;
        while (it != end) {
            if (!ec && it->is_regular_file(ec) && !ec) {
                const std::uintmax_t size = it->file_size(ec);
                if (!ec && size == info.inputSize) {
                    Bytes candidate;
                    std::string candidateError;
                    if (ReadFile(it->path(), candidate, candidateError)) {
                        const std::uint32_t crc = Crc32(candidate.data(), candidate.size());
                        std::cout << it->path().string() << " size=" << candidate.size()
                                  << " crc=" << Hex(crc);
                        if (crc == info.inputCrc) {
                            std::cout << " MATCH";
                            found = true;
                        }
                        std::cout << '\n';
                    }
                }
            }
            ec.clear();
            it.increment(ec);
        }
    }
    if (!found) std::cout << "no input matched size and CRC " << info.inputSize
                          << ' ' << Hex(info.inputCrc) << '\n';
    return found ? 0 : 2;
}

int ApplyCommand(const fs::path& patchPath, const fs::path& inputPath,
                 const fs::path& outputPath) {
    if (SameExistingFile(patchPath, outputPath) || SameExistingFile(inputPath, outputPath)) {
        std::cerr << "profile resource patch: output must not replace patch or input\n";
        return 1;
    }
    Bytes patch, input, output;
    std::string error;
    PatchInfo info{};
    if (!ReadFile(patchPath, patch, error) || !ParsePatch(patch, info, error) ||
        !ReadFile(inputPath, input, error) || !Apply(patch, info, input, output, error) ||
        !WriteAtomically(outputPath, output, error)) {
        std::cerr << "profile resource patch: " << error << '\n';
        return 1;
    }
    std::cout << "applied " << patchPath.string() << " to " << inputPath.string()
              << " -> " << outputPath.string() << " (" << output.size()
              << " bytes, " << Hex(info.outputCrc) << ")\n";
    return 0;
}
int LightMaterials(const fs::path& directory,const fs::path& outputPath) {
    struct Material { std::uint32_t key; Bytes values; std::string name; };
    std::vector<Material> materials;
    std::string error;
    std::error_code ec;
    fs::directory_iterator iterator(directory,ec);
    if(ec) { std::cerr << "light materials: " << ec.message() << '\n'; return 1; }
    for(const auto& file:iterator) {
        if(file.path().extension()!=".bin") continue;
        Bytes bytes;
        if(SameExistingFile(file.path(),outputPath) || !ReadFile(file.path(),bytes,error)) {
            std::cerr << "light materials: input/output conflict or " << error << '\n'; return 1;
        }
        // gMpB version 2 wraps one complete bounded compressed block. The unpacked
        // payload is a terminated material name immediately followed by floats.
        if(bytes.size()<38 || bytes.size()>4096 || ReadLe32(bytes,0)!=0x42704d67u ||
           ReadLe32(bytes,4)!=bytes.size()-8 || ReadLe32(bytes,8)!=2 ||
           ReadLe32(bytes,12)!=0x5f9bcca1u || ReadLe32(bytes,16)!=bytes.size()-20 || bytes[25]!=16) {
            std::cerr << "light materials: invalid gMpB " << file.path() << '\n'; return 1;
        }
        const auto plainBytes=ReadLe32(bytes,28);
        if(plainBytes<=0x78 || plainBytes>0x78+128) {
            std::cerr << "light materials: invalid unpacked extent " << file.path() << '\n'; return 1;
        }
        Bytes plain(plainBytes);
        const auto tag=ReadLe32(bytes,20);
        int decoded=0;
        if(tag==0x5a4c444au && bytes[24]==2 && ReadLe32(bytes,32)==bytes.size()-20)
            decoded=nfs::file::JdlzDecoder::Decode(bytes.data()+20,plain.data());
        else if(tag==0x46465548u && bytes[24]==1 && ReadLe32(bytes,32)==bytes.size()-36)
            decoded=nfs::file::HuffmanDecoder::DecodeBoundedWithSkip(bytes.data()+36,
                static_cast<unsigned>(bytes.size()-36),plain.data(),plainBytes,0);
        if(decoded!=static_cast<int>(plain.size())) {
            std::cerr << "light materials: compressed block decode failed " << file.path() << '\n'; return 1;
        }
        const auto nameEnd=std::find(plain.begin(),plain.end(),0);
        const auto nameBytes=static_cast<std::size_t>(nameEnd-plain.begin());
        const std::string name(plain.begin(),nameEnd);
        if(name.empty() || name!=file.path().stem().string() || plain.size()!=nameBytes+1+0x78) {
            std::cerr << "light materials: name/30-float extent mismatch " << file.path() << '\n'; return 1;
        }
        std::uint32_t key=0xffffffffu;
        for(unsigned char c:name) key=key*33u+c;
        Bytes values(plain.begin()+nameBytes+1,plain.end());
        for(unsigned i=0;i<30;++i) {
            const auto word=ReadLe32(values,i*4);
            float number;
            std::memcpy(&number,&word,4);
            if(!std::isfinite(number)) {
                std::cerr << "light materials: nonfinite parameter " << file.path() << '\n'; return 1;
            }
        }
        materials.push_back({key,std::move(values),name});
    }
    if(materials.size()!=48) { std::cerr << "light materials: expected 48 records, got " << materials.size() << '\n'; return 1; }
    std::sort(materials.begin(),materials.end(),[](const auto& a,const auto& b){return a.key<b.key;});
    Bytes output{'X','L','M','1'};
    AppendLe32(output,1);AppendLe32(output,48);AppendLe32(output,124);
    for(std::size_t i=0;i<materials.size();++i) {
        const auto& material=materials[i];
        if(i && materials[i-1].key==material.key) {
            std::cerr << "light materials: duplicate key " << Hex(material.key) << '\n'; return 1;
        }
        AppendLe32(output,material.key);
        output.insert(output.end(),material.values.begin(),material.values.end());
    }
    const auto crc=Crc32(output.data(),output.size());
    AppendLe32(output,crc);
    if(!WriteAtomically(outputPath,output,error)) { std::cerr << "light materials: " << error << '\n'; return 1; }
    std::cout << "light materials: records=" << materials.size() << " parameters=30 bytes=" << output.size()
              << " crc=" << Hex(crc) << " -> " << outputPath << '\n';
    return 0;
}
int GammaLut(const fs::path& sourcePath,const fs::path& outputPath) {
    Bytes source;
    std::string error;
    if(SameExistingFile(sourcePath,outputPath) || !ReadFile(sourcePath,source,error)) {
        std::cerr << "gamma LUT: " << (error.empty()?"output aliases source":error) << '\n'; return 1;
    }
    const std::string text(source.begin(),source.end());
    const std::string marker="kMWGammaLUT[256]";
    const auto declaration=text.find(marker);
    const auto first=text.find('{',declaration);
    const auto last=text.find('}',first);
    if(declaration==std::string::npos || text.find(marker,declaration+marker.size())!=std::string::npos ||
       first==std::string::npos || last==std::string::npos) {
        std::cerr << "gamma LUT: expected one 256-entry kMWGammaLUT declaration\n"; return 1;
    }
    const char* cursor=text.c_str()+first+1;
    const char* end=text.c_str()+last;
    const auto whitespace=[&] { while(cursor<end && std::isspace(static_cast<unsigned char>(*cursor))) ++cursor; };
    std::array<float,256> values{};
    for(unsigned i=0;i<values.size();++i) {
        whitespace();
        char* after=nullptr;
        values[i]=std::strtof(cursor,&after);
        if(after==cursor || after>end || !std::isfinite(values[i]) || values[i]<0 || values[i]>1 ||
           (i && values[i]<values[i-1])) {
            std::cerr << "gamma LUT: invalid value " << i << '\n'; return 1;
        }
        cursor=after;
        if(cursor<end && (*cursor=='f' || *cursor=='F')) ++cursor;
        whitespace();
        if(i+1<values.size()) {
            if(cursor==end || *cursor++!=',') { std::cerr << "gamma LUT: too few entries\n"; return 1; }
        }
    }
    if(cursor<end && *cursor==',') { ++cursor; whitespace(); }
    if(cursor!=end || values.front()!=0 || values.back()!=1) {
        std::cerr << "gamma LUT: invalid extent or endpoints\n"; return 1;
    }
    Bytes output{'X','G','M','1'};
    AppendLe32(output,1);AppendLe32(output,256);AppendLe32(output,4);
    for(float value:values) {
        std::uint32_t bits;
        std::memcpy(&bits,&value,4);
        AppendLe32(output,bits);
    }
    const auto crc=Crc32(output.data(),output.size());
    AppendLe32(output,crc);
    if(!WriteAtomically(outputPath,output,error)) { std::cerr << "gamma LUT: " << error << '\n'; return 1; }
    std::cout << "gamma LUT: entries=256 bytes=" << output.size() << " crc=" << Hex(crc)
              << " -> " << outputPath << '\n';
    return 0;
}
// Jenkins lookup2, the field/collection hash at original 0x004517c0.
std::uint32_t AttributeHash(const std::string& text) {
    if(text.rfind("0x",0)==0) {
        char* end=nullptr; const auto value=std::strtoul(text.c_str(),&end,16);
        return end==text.c_str()+text.size() && value<=0xffffffffu
            ? static_cast<std::uint32_t>(value) : 0;
    }
    if(text.empty()) return 0;
    std::uint32_t a=0x9e3779b9u,b=a,c=0xabcdef00u;
    auto mix=[&] {
        a-=b; a-=c; a^=c>>13; b-=c; b-=a; b^=a<<8;
        c-=a; c-=b; c^=b>>13; a-=b; a-=c; a^=c>>12;
        b-=c; b-=a; b^=a<<16; c-=a; c-=b; c^=b>>5;
        a-=b; a-=c; a^=c>>3; b-=c; b-=a; b^=a<<10;
        c-=a; c-=b; c^=b>>15;
    };
    const Bytes bytes(text.begin(),text.end()); std::size_t cursor=0;
    for(;cursor+12<=bytes.size();cursor+=12) {
        a+=ReadLe32(bytes,cursor); b+=ReadLe32(bytes,cursor+4);
        c+=ReadLe32(bytes,cursor+8); mix();
    }
    c+=static_cast<std::uint32_t>(bytes.size());
    for(unsigned i=0;i<bytes.size()-cursor;++i) {
        if(i<4) a+=std::uint32_t(bytes[cursor+i])<<(i*8);
        else if(i<8) b+=std::uint32_t(bytes[cursor+i])<<((i-4)*8);
        else c+=std::uint32_t(bytes[cursor+i])<<((i-7)*8);
    }
    mix(); return c;
}
struct ScriptPreset {
    std::uint32_t key;
    std::vector<std::uint32_t> values;
    std::vector<bool> written;
};
using ScriptPresets=std::vector<ScriptPreset>;
using EnvironmentField=nfs::render::xbox360_environment::PresetField;

bool ReadPart1Attributes(const fs::path& path,
    std::vector<nfs::render::xbox360_environment::AttributeOperation>& operations,
    std::string& error) {
    using namespace nfs::render::xbox360_environment;
    Bytes bytes;
    if(!ReadFile(path,bytes,error)) return false;
    std::istringstream lines(std::string(bytes.begin(),bytes.end()));
    std::string line;
    while(std::getline(lines,line)) {
        std::istringstream words(line); std::string command,owner,name,field,token;
        if(!(words>>command) || (command!="update_field" && command!="resize_field")) continue;
        if(!(words>>owner>>name>>field)) { error="truncated attribute command"; return false; }
        if(owner!="light_flares_cg" && owner!="emittergroup" && owner!="emitterdata") continue;
        std::transform(name.begin(),name.end(),name.begin(),
            [](unsigned char c){return static_cast<char>(std::tolower(c));});
        AttributeOperation op{AttributeHash(owner),AttributeHash(name),0,~0u,0,
                              AttributeOperationKind::Number,0,0};
        const auto bracket=field.find('[');
        if(bracket!=std::string::npos) {
            if(field.back()!=']') { error="invalid array selector"; return false; }
            const auto index=field.substr(bracket+1,field.size()-bracket-2);
            char* end=nullptr; const auto value=std::strtoul(index.c_str(),&end,10);
            if(index.empty() || end!=index.c_str()+index.size() || value>255) {
                error="invalid array element"; return false;
            }
            op.element=static_cast<unsigned>(value); field.resize(bracket);
        }
        op.fieldKey=AttributeHash(field);
        if(!op.classKey || !op.recordKey || !op.fieldKey || !(words>>token)) {
            error="invalid attribute identity/value"; return false;
        }
        if(command=="resize_field") {
            char* end=nullptr; const auto count=std::strtoul(token.c_str(),&end,10);
            if(owner!="emittergroup" || field!="Emitters" || op.element!=~0u ||
               token.empty() || end!=token.c_str()+token.size() || count>255) {
                error="invalid Emitters resize"; return false;
            }
            op.kind=AttributeOperationKind::Resize; op.integerWord=static_cast<unsigned>(count);
        } else if(token=="Class" || token=="Collection") {
            if(owner!="emittergroup" || field!="Emitters" || op.element==~0u) {
                error="invalid reference selector"; return false;
            }
            op.kind=token=="Class"?AttributeOperationKind::ReferenceClass:
                                   AttributeOperationKind::ReferenceCollection;
            if(!(words>>token) || !(op.integerWord=AttributeHash(token))) {
                error="invalid reference identity"; return false;
            }
        } else {
            const auto component=std::string("XYZW").find(token);
            if(token.size()==1 && component!=std::string::npos) {
                op.component=static_cast<unsigned>(component);
                if(!(words>>token)) { error="missing component value"; return false; }
            }
            char* end=nullptr; const float value=std::strtof(token.c_str(),&end);
            if(token.empty() || end!=token.c_str()+token.size() || !std::isfinite(value)) {
                error="invalid numeric attribute"; return false;
            }
            std::memcpy(&op.floatWord,&value,4);
            // Preserve packed colours and integer widths without float rounding.
            end=nullptr; const auto integer=std::strtoll(token.c_str(),&end,10);
            if(end==token.c_str()+token.size() && integer>=-2147483648ll && integer<=4294967295ll) {
                op.kind=AttributeOperationKind::IntegerNumber;
                op.integerWord=static_cast<unsigned>(integer);
            }
        }
        std::string extra;
        if(words>>extra) { error="unexpected attribute command suffix"; return false; }
        operations.push_back(op);
    }
    if(operations.size()!=kPart1OperationCount) { error="Part1 attribute command count mismatch"; return false; }
    return true;
}

bool ReadEnvironmentScript(const fs::path& path,
    const EnvironmentField* const* schemas, const unsigned* fieldCounts,
    const unsigned* valueCounts, ScriptPresets* groups, std::string& error) {
    Bytes bytes;
    if(!ReadFile(path,bytes,error)) return false;
    std::istringstream lines(std::string(bytes.begin(),bytes.end()));
    std::string line;
    while(std::getline(lines,line)) {
        std::istringstream words(line); std::string command,owner,recordName,fieldName;
        if(!(words>>command) || command!="update_field") continue;
        if(!(words>>owner>>recordName>>fieldName)) { error="truncated update_field"; return false; }
        int group=owner=="visuallook"?0:owner=="timeofdaylighting"?1:
                  owner=="visuallookeffect"?2:-1;
        if(group<0) continue;
        const unsigned fieldKey=AttributeHash(fieldName);
        const EnvironmentField* field=nullptr;
        for(unsigned i=0;i<fieldCounts[group];++i)
            if(schemas[group][i].key==fieldKey) field=&schemas[group][i];
        // Transition/RGB fields already equal the supported baseline and are
        // outside this external override schema, as in the runtime producer.
        if(!field) continue;
        std::transform(recordName.begin(),recordName.end(),recordName.begin(),
            [](unsigned char c){return static_cast<char>(std::tolower(c));});
        const unsigned recordKey=AttributeHash(recordName);
        if(!recordKey) { error="invalid collection key"; return false; }
        auto& records=groups[group];
        auto record=std::find_if(records.begin(),records.end(),[&](const auto& r){return r.key==recordKey;});
        if(record==records.end()) {
            records.push_back({recordKey,std::vector<std::uint32_t>(valueCounts[group]),
                               std::vector<bool>(valueCounts[group])});
            record=records.end()-1;
        }
        std::string token;
        if(!(words>>token)) { error="missing field value"; return false; }
        unsigned component=0;
        if(field->count==16) {
            if(token.size()!=6 || token[0]!='M' || token[1]!='[' || token[3]!=',' ||
                token[5]!=']' || token[2]<'1' || token[2]>'4' || token[4]<'1' || token[4]>'4') {
                error="invalid matrix selector"; return false;
            }
            component=(token[2]-'1')*4+token[4]-'1';
            if(!(words>>token)) { error="missing matrix value"; return false; }
        } else if(field->count==4) {
            const auto where=std::string("XYZW").find(token);
            if(token.size()!=1 || where==std::string::npos) { error="invalid vector selector"; return false; }
            component=static_cast<unsigned>(where);
            if(!(words>>token)) { error="missing vector value"; return false; }
        }
        char* end=nullptr; const float value=std::strtof(token.c_str(),&end);
        if(end!=token.c_str()+token.size() || !std::isfinite(value)) {
            error="invalid finite float"; return false;
        }
        std::string extra;
        if(words>>extra && extra.rfind("#",0)!=0) { error="unexpected update_field tail"; return false; }
        std::uint32_t word; std::memcpy(&word,&value,4);
        record->values[field->valueIndex+component]=word;
        record->written[field->valueIndex+component]=true;
    }
    return true;
}

bool SourceAsiWord(const Bytes& pe, unsigned rva, unsigned& word) {
    if(pe.size()<0x40 || pe[0]!='M' || pe[1]!='Z') return false;
    const auto nt=ReadLe32(pe,0x3c);
    if(!Range(nt,24,pe.size()) || ReadLe32(pe,nt)!=0x4550u ||
       (ReadLe32(pe,nt+4)&0xffffu)!=0x14cu) return false;
    const unsigned count=(ReadLe32(pe,nt+4)>>16);
    const unsigned optional=(ReadLe32(pe,nt+20)&0xffffu);
    const std::size_t table=std::size_t(nt)+24+optional;
    if(count>32 || !Range(table,count*40,pe.size())) return false;
    for(unsigned i=0;i<count;++i) {
        const auto section=table+i*40; const auto address=ReadLe32(pe,section+12);
        const auto size=ReadLe32(pe,section+16),raw=ReadLe32(pe,section+20);
        if(rva>=address && rva-address<=size && 4<=size-(rva-address) &&
           Range(raw,std::size_t(rva-address)+4,pe.size())) {
            word=ReadLe32(pe,std::size_t(raw)+rva-address); return true;
        }
    }
    return false;
}

std::string Trim(const std::string& text) {
    const auto first=text.find_first_not_of(" \t\r");
    if(first==std::string::npos) return {};
    return text.substr(first,text.find_last_not_of(" \t\r")-first+1);
}

bool AuthoredFloatWord(const std::string& text, unsigned& word) {
    const std::string token=Trim(text);
    char* end=nullptr; const float value=std::strtof(token.c_str(),&end);
    if(token.empty() || end!=token.c_str()+token.size() || !std::isfinite(value)) return false;
    std::memcpy(&word,&value,4); return true;
}

// Narrow importer for the two explicitly owned records in the supplied
// AlternativeVLT lightmaterials.yml. No inherited/default values are invented.
bool ReadProfileMaterials(const fs::path& path, std::array<unsigned,16>& grass,
                          std::array<unsigned,4>& tree, std::string& error) {
    Bytes bytes;
    if(!ReadFile(path,bytes,error)) return false;
    const char* grassFields[]={"MaxShells","GrassHeight","DiffuseSpace","DiffuseMipMapBias",
        "NoiseSpace","NoiseMipMapBias","LowNoiseSpace","LowNoiseIntensity","Scruff",
        "LODStart","LODRamp","GrassGamma"};
    const char* treeFields[]={"Ambient","Brightness","DiffuseMipMapBias","LightingCone"};
    std::array<bool,16> grassWritten{}; std::array<bool,4> treeWritten{};
    bool seen[2]{},data=false,colour=false;
    int record=-1;
    std::istringstream lines(std::string(bytes.begin(),bytes.end())); std::string line;
    while(std::getline(lines,line)) {
        if(line.rfind("- ParentName:",0)==0) { record=-1; data=false; colour=false; }
        if(line.rfind("  Name:",0)==0) {
            auto name=Trim(line.substr(7));
            if(name.size()>=2 && name.front()=='"' && name.back()=='"') name=name.substr(1,name.size()-2);
            record=name=="grassmap"?0:name=="treeleaves"?1:-1;
            if(record>=0 && seen[record]) { error="duplicate profile material record"; return false; }
            if(record>=0) seen[record]=true;
            data=false; colour=false; continue;
        }
        if(record<0) continue;
        if(Trim(line)=="Data:") { data=true; continue; }
        if(!data) continue;
        const auto colon=line.find(':');
        if(colon==std::string::npos) continue;
        const auto indent=line.find_first_not_of(' ');
        const auto field=Trim(line.substr(0,colon));
        const auto token=Trim(line.substr(colon+1));
        if(indent==4) colour=record==0 && field=="GrassColour";
        unsigned index=~0u;
        if(record==0) {
            if(indent==6 && colour) {
                const auto component=std::string("XYZW").find(field);
                if(field.size()!=1 || component==std::string::npos) {
                    error="invalid GrassColour component"; return false;
                }
                index=static_cast<unsigned>(component);
            } else if(indent==4) {
                for(unsigned i=0;i<12;++i) if(field==grassFields[i]) index=i+4;
            }
            if(index!=~0u) {
                if(grassWritten[index] || !AuthoredFloatWord(token,grass[index])) {
                    error="duplicate or invalid grassmap field"; return false;
                }
                grassWritten[index]=true;
            }
        } else if(indent==4) {
            for(unsigned i=0;i<4;++i) if(field==treeFields[i]) index=i;
            if(index!=~0u) {
                if(treeWritten[index] || !AuthoredFloatWord(token,tree[index])) {
                    error="duplicate or invalid treeleaves field"; return false;
                }
                treeWritten[index]=true;
            }
        }
    }
    if(!seen[0] || !seen[1] || std::find(grassWritten.begin(),grassWritten.end(),false)!=grassWritten.end() ||
       std::find(treeWritten.begin(),treeWritten.end(),false)!=treeWritten.end()) {
        error="missing required grassmap/treeleaves field"; return false;
    }
    return true;
}

// The glass selector is an exact CMP EAX,imm32 / conditional-branch chain,
// not a contiguous data table. Validate every opcode and branch destination
// before extracting its external immediate; no model hashes live in this tool.
bool AppendGlassModelKeys(const Bytes& pe, Bytes& output) {
    unsigned cursor=0x2f9f3;
    for(unsigned i=0;i<40;++i) {
        unsigned opcode,key,branch,displacement;
        if(!SourceAsiWord(pe,cursor,opcode) || (opcode&255u)!=0x3du ||
           !SourceAsiWord(pe,cursor+1,key) || !key ||
           !SourceAsiWord(pe,cursor+5,branch)) return false;
        unsigned next,target;
        if((branch&0xffffu)==(i==39?0x850fu:0x840fu)) {
            if(!SourceAsiWord(pe,cursor+7,displacement)) return false;
            next=cursor+11; target=next+displacement;
        } else if(i!=39 && (branch&255u)==0x74u) {
            next=cursor+7;
            const unsigned relative=(branch>>8)&255u;
            target=next+(relative<128 ? relative : relative-256u);
        } else return false;
        if(target!=(i==39?0x2fbfeu:0x2fb67u)) return false;
        AppendLe32(output,key); cursor=next;
    }
    return cursor==0x2fb67;
}

int EnvironmentResources(const fs::path& resetPath, const fs::path& overridesPath,
                         const fs::path& asiPath, const fs::path& materialPath,
                         const fs::path& xenonPath,
                         const fs::path& outputPath) {
    namespace schema=nfs::render::xbox360_environment;
    if(SameExistingFile(resetPath,outputPath) || SameExistingFile(overridesPath,outputPath) ||
       SameExistingFile(asiPath,outputPath) || SameExistingFile(materialPath,outputPath) ||
       SameExistingFile(xenonPath,outputPath)) {
        std::cerr<<"environment: output aliases source\n"; return 1;
    }
    const EnvironmentField* schemas[]={schema::kVisualLookFields,schema::kTimeOfDayFields,schema::kVisualEffectFields};
    const unsigned fieldCounts[]={8,13,7},valueCounts[]={56,31,22},recordCounts[]={5,8,7};
    ScriptPresets groups[3]; std::string error;
    // Apply the installer order: reset, then every supported look/tod/effect
    // update from the external Part1 script. Later component writes win.
    if(!ReadEnvironmentScript(resetPath,schemas,fieldCounts,valueCounts,groups,error) ||
       !ReadEnvironmentScript(overridesPath,schemas,fieldCounts,valueCounts,groups,error)) {
        std::cerr<<"environment: "<<error<<'\n'; return 1;
    }
    std::array<unsigned,16> grassValues{}; std::array<unsigned,4> treeValues{};
    if(!ReadProfileMaterials(materialPath,grassValues,treeValues,error)) {
        std::cerr<<"environment: "<<error<<'\n'; return 1;
    }
    float maxShells; std::memcpy(&maxShells,&grassValues[4],4);
    if(maxShells<1 || maxShells>5 || std::trunc(maxShells)!=maxShells) {
        std::cerr<<"environment: MaxShells must be an integer1..5\n"; return 1;
    }
    std::vector<schema::AttributeOperation> attributeOperations;
    if(!ReadPart1Attributes(overridesPath,attributeOperations,error)) {
        std::cerr<<"environment: "<<error<<'\n'; return 1;
    }
    Bytes output{'X','E','P','4'};
    for(unsigned value:{4u,5u,8u,7u,102u,16u,78u,16u,4u,52u,40u}) AppendLe32(output,value);
    for(unsigned group=0;group<3;++group) {
        if(groups[group].size()!=recordCounts[group]) { std::cerr<<"environment: record count mismatch\n"; return 1; }
        for(const auto& record:groups[group]) {
            unsigned mask=0;
            for(unsigned i=0;i<fieldCounts[group];++i) {
                const auto& field=schemas[group][i]; unsigned written=0;
                for(unsigned j=0;j<field.count;++j) written+=record.written[field.valueIndex+j];
                if(written && written!=field.count) { std::cerr<<"environment: partial field\n"; return 1; }
                if(written) mask|=1u<<i;
                else if(group!=2 || i<5) { std::cerr<<"environment: missing required field\n"; return 1; }
            }
            AppendLe32(output,record.key); AppendLe32(output,group==2?mask:~0u);
            for(auto word:record.values) AppendLe32(output,word);
        }
    }
    Bytes pe;
    if(!ReadFile(asiPath,pe,error)) { std::cerr<<"environment: "<<error<<'\n'; return 1; }
    // Exact ASI source order, including the repeated ambient solid key.
    for(unsigned i=0;i<102*2+16+78;++i) {
        const unsigned rva=i<204 ? 0x53b30+i*4 : i<220 ? 0x4aa20+(i-204)*4 : 0x4aa80+(i-220)*4;
        unsigned word;
        if(!SourceAsiWord(pe,rva,word)) { std::cerr<<"environment: ASI table RVA missing\n"; return 1; }
        if(i<204 && i%2) {
            float number; std::memcpy(&number,&word,4);
            if(!std::isfinite(number) || number<=0) { std::cerr<<"environment: invalid ambient scalar\n"; return 1; }
        } else if(!word) { std::cerr<<"environment: zero resource key\n"; return 1; }
        AppendLe32(output,word);
    }
    for(unsigned word:grassValues) AppendLe32(output,word);
    for(unsigned word:treeValues) AppendLe32(output,word);
    // ASI1004a8d0..1004a99f, tested by1002fc34, in source order.
    for(unsigned i=0;i<52;++i) {
        unsigned word;
        if(!SourceAsiWord(pe,0x4a8d0+i*4,word) || !word) {
            std::cerr<<"environment: invalid ASI grass key table\n"; return 1;
        }
        AppendLe32(output,word);
    }
    if(!AppendGlassModelKeys(pe,output)) {
        std::cerr<<"environment: unsupported ASI glass selector instructions\n"; return 1;
    }
    // Constructor hook 0x100350e9..0x10035104: mov [esi+offset],imm32.
    // Extract only the authored vector, never executable bytes into the pack.
    for(unsigned i=0;i<4;++i) {
        const unsigned rva=0x350e9+i*7;
        unsigned instruction, word;
        if(!SourceAsiWord(pe,rva,instruction) ||
           (instruction&0xffffffu)!=(0xc7u | (0x46u<<8) | ((0x50u+i*4)<<16)) ||
           !SourceAsiWord(pe,rva+3,word)) {
            std::cerr<<"environment: unsupported ASI car shadow initialization\n"; return 1;
        }
        float value; std::memcpy(&value,&word,4);
        if(!std::isfinite(value) || value<0 || value>1) {
            std::cerr<<"environment: invalid ASI car shadow colour\n"; return 1;
        }
        AppendLe32(output,word);
    }
    AppendLe32(output,static_cast<unsigned>(attributeOperations.size()));
    for(const auto& op:attributeOperations) {
        for(unsigned value:{op.classKey,op.recordKey,op.fieldKey,op.element,op.component,
            static_cast<unsigned>(op.kind),op.floatWord,op.integerWord}) AppendLe32(output,value);
    }
    // Supplied NFSMW_XenonEffects.asi: OnRender10002fd6/10002fdb pushes
    // collection/class. Init10008c69..10008c7f hashes the external atlas name
    // through bStringHash00460bf0, then passes it to GameSetTexture00503400.
    Bytes xenon;
    if(!ReadFile(xenonPath,xenon,error)) { std::cerr<<error<<'\n'; return 1; }
    unsigned collection=0,owner=0,nameAddress=0,word=0;
    auto opcode=[&](unsigned rva,unsigned mask,unsigned expected) {
        return SourceAsiWord(xenon,rva,word) && (word&mask)==expected;
    };
    if(!opcode(0x2fd6,255,0x68) || !SourceAsiWord(xenon,0x2fd7,collection) || !collection ||
       !opcode(0x2fdb,255,0x68) || !SourceAsiWord(xenon,0x2fdc,owner) || !owner ||
       !opcode(0x8c69,255,0x68) || !SourceAsiWord(xenon,0x8c6a,nameAddress) ||
       !opcode(0x8c6e,255,0xb8) || !opcode(0x8c6f,~0u,0x460bf0) ||
       !opcode(0x8c73,65535,0xd0ff) || !opcode(0x8c75,~0u,0x006a006a) ||
       !opcode(0x8c79,255,0x50) || !opcode(0x8c7a,255,0xb8) ||
       !opcode(0x8c7b,~0u,0x503400) || !opcode(0x8c7f,65535,0xd0ff)) {
        std::cerr<<"environment: unsupported Xenon resource instructions\n"; return 1;
    }
    const unsigned nt=ReadLe32(xenon,0x3c);
    if(!Range(nt,56,xenon.size()) || nameAddress<ReadLe32(xenon,nt+52)) {
        std::cerr<<"environment: invalid Xenon image/string address\n"; return 1;
    }
    const unsigned nameRva=nameAddress-ReadLe32(xenon,nt+52);
    unsigned textureKey=~0u; bool terminated=false;
    for(unsigned i=0;i<64;++i) {
        if(!SourceAsiWord(xenon,nameRva+i,word)) break;
        const unsigned character=word&255u;
        if(!character) { terminated=true; break; }
        if(character<32 || character>126) break;
        textureKey=textureKey*33+character;
    }
    if(!terminated || !textureKey) {
        std::cerr<<"environment: invalid Xenon texture name\n"; return 1;
    }
    for(unsigned key:{owner,collection,textureKey}) AppendLe32(output,key);
    AppendLe32(output,Crc32(output.data(),output.size()));
    if(output.size()!=schema::kEnvironmentPackBytes || !WriteAtomically(outputPath,output,error)) {
        std::cerr<<"environment: invalid output extent or "<<error<<'\n'; return 1;
    }
    std::cout<<"environment: looks=5 days=8 effects=7 ambient=102 bloom=16 parallax=78 grass=16 tree=4 grassKeys=52 glassKeys=40 carShadow=4 bytes="
             <<output.size()<<" attributes="<<attributeOperations.size()<<" -> "<<outputPath<<'\n';
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if(argc==8 && std::string(argv[1])=="environment")
        return EnvironmentResources(argv[2],argv[3],argv[4],argv[5],argv[6],argv[7]);
    if(argc==4 && std::string(argv[1])=="gamma-lut") return GammaLut(argv[2],argv[3]);
    if(argc==4 && std::string(argv[1])=="light-materials") return LightMaterials(argv[2],argv[3]);
    if (argc == 3 && std::string(argv[1]) == "inspect") return Inspect(argv[2]);
    if (argc == 3 && std::string(argv[1]) == "crc32") return FileCrc(argv[2]);
    if (argc >= 4 && std::string(argv[1]) == "find")
        return Find(argv[2], argc - 3, argv + 3);
    if (argc == 5 && std::string(argv[1]) == "apply")
        return ApplyCommand(argv[2], argv[3], argv[4]);
    if (argc == 5 && std::string(argv[1]) == "geometry-diff")
        return GeometryDiff(argv[2], argv[3], argv[4]);
    Usage();
    return 2;
}
