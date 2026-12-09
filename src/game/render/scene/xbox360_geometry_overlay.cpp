#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/textures/xbox360_texture_metadata.h"
#if !defined(__x86_64__)
#include "game/render/passes/effect_draw_queue.h"
#endif

#include <array>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <limits>
#include <vector>

namespace nfs::render::xbox360 {
namespace {
struct Entry { std::uint32_t key, index, before, after; };
// Immutable, at most half-full index. Zero marks an empty bucket; entry+1
// leaves every authored key/index value available, including zero and UINT_MAX.
using EntryIndex = std::vector<unsigned>;
constexpr std::size_t kMaxShaderChanges = 2048;
constexpr std::size_t kMaxNameChanges = 1024;
struct Overlay {
    std::vector<Entry> shaders;
    std::vector<Entry> names;
    EntryIndex shaderIndex;
    EntryIndex nameIndex;
    std::uint64_t generation = 0;
    bool ready = false;
};
Overlay overlay;
#if !defined(__x86_64__)
std::deque<std::array<unsigned char,0x68>> elementCopies;
std::deque<XboxTextureRecordCopy> textureCopies;
unsigned preparationDepth=0;
bool releaseDeferred=false;
struct TextureCopyCacheEntry {
    const void* source=nullptr;
    unsigned key=0;
    unsigned effectKey=0;
    unsigned flags=0;
    const void* result=nullptr;
};
std::vector<TextureCopyCacheEntry> textureCopyCache;
#endif

std::uint32_t Read32(const unsigned char* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1])<<8) |
           (std::uint32_t(p[2])<<16) | (std::uint32_t(p[3])<<24);
}
std::uint32_t Crc32(const unsigned char* data,std::size_t size) {
    std::uint32_t crc=0xffffffffu;
    for(std::size_t i=0;i<size;++i) {
        crc^=data[i];
        for(unsigned bit=0;bit<8;++bit) crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));
    }
    return ~crc;
}
bool ReadFile(const char* path,std::vector<unsigned char>& bytes) {
    if(!path) return false;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file) return false;
    const auto end=file.tellg();
    constexpr std::size_t minimum=32;
    constexpr std::size_t maximum=32+(kMaxShaderChanges+kMaxNameChanges)*16;
    if(end<static_cast<std::streamoff>(minimum) || end>static_cast<std::streamoff>(maximum)) return false;
    bytes.resize(static_cast<std::size_t>(end));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    return file.good() || (file.eof() &&
        static_cast<std::size_t>(file.gcount())==bytes.size());
}
bool Less(const Entry& a,const Entry& b) {
    return a.key<b.key || (a.key==b.key && a.index<b.index);
}
unsigned EntryHash(unsigned key,unsigned index) {
    return key^(index*0x9e3779b9u);
}
EntryIndex IndexEntries(const std::vector<Entry>& entries) {
    if(entries.empty())return {};
    // The loader bounds entry counts before indexing, so doubling and the
    // one-based entry indices fit unsigned. A free bucket always remains.
    unsigned capacity=1;
    while(capacity<entries.size()*2)capacity*=2;
    EntryIndex result(capacity,0);
    for(unsigned i=0;i<entries.size();++i) {
        const auto& entry=entries[i];
        unsigned bucket=EntryHash(entry.key,entry.index)&(capacity-1);
        while(result[bucket]) {
            const auto& previous=entries[result[bucket]-1];
            if(previous.key==entry.key && previous.index==entry.index)break;
            bucket=(bucket+1)&(capacity-1);
        }
        if(!result[bucket])result[bucket]=i+1;
    }
    return result;
}
const Entry* Find(const std::vector<Entry>& entries,const EntryIndex& lookup,
                  unsigned key,unsigned index) {
    if(lookup.empty())return nullptr;
    const unsigned mask=static_cast<unsigned>(lookup.size()-1);
    unsigned bucket=EntryHash(key,index)&mask;
    while(const unsigned stored=lookup[bucket]) {
        const auto& entry=entries[stored-1];
        if(entry.key==key && entry.index==index)return &entry;
        bucket=(bucket+1)&mask;
    }
    return nullptr;
}
} // namespace

bool PrepareGeometryOverlay(const char* path) {
    if(overlay.ready) return true;
    std::vector<unsigned char> bytes;
    if(!ReadFile(path,bytes) || std::memcmp(bytes.data(),"XGD1",4)!=0 ||
       Read32(bytes.data()+4)!=1u || Read32(bytes.data()+8)!=532663556u ||
       Read32(bytes.data()+12)!=0xbd947661u || Read32(bytes.data()+16)!=0xae90f386u)
        return false;
    const auto shaderCount=Read32(bytes.data()+20);
    const auto nameCount=Read32(bytes.data()+24);
    if(shaderCount!=563u || nameCount!=291u || shaderCount>kMaxShaderChanges || nameCount==0 ||
       nameCount>kMaxNameChanges ||
       bytes.size()!=32u+(static_cast<std::size_t>(shaderCount)+nameCount)*16u ||
       Crc32(bytes.data(),bytes.size()-4)!=Read32(bytes.data()+bytes.size()-4)) return false;
    std::vector<Entry> shaders,names;
    shaders.reserve(shaderCount); names.reserve(nameCount);
    const unsigned char* cursor=bytes.data()+28;
    for(unsigned i=0;i<shaderCount;++i,cursor+=16) {
        Entry entry{Read32(cursor),Read32(cursor+4),Read32(cursor+8),Read32(cursor+12)};
        if(entry.before!=0u || entry.after!=6u) return false;
        shaders.push_back(entry);
    }
    for(unsigned i=0;i<nameCount;++i,cursor+=16) {
        Entry entry{Read32(cursor),Read32(cursor+4),Read32(cursor+8),Read32(cursor+12)};
        if(entry.index>=127 || entry.after!=0x0bddf918u || entry.before==entry.after) return false;
        names.push_back(entry);
    }
    std::sort(shaders.begin(),shaders.end(),Less);
    std::sort(names.begin(),names.end(),Less);
    if(std::adjacent_find(shaders.begin(),shaders.end(),[](const Entry&a,const Entry&b){return a.key==b.key&&a.index==b.index;})!=shaders.end() ||
       std::adjacent_find(names.begin(),names.end(),[](const Entry&a,const Entry&b){return a.key==b.key&&a.index==b.index;})!=names.end()) return false;
    auto shaderIndex=IndexEntries(shaders);
    auto nameIndex=IndexEntries(names);
    overlay.shaders.swap(shaders); overlay.names.swap(names);
    overlay.shaderIndex.swap(shaderIndex); overlay.nameIndex.swap(nameIndex);
    ++overlay.generation; if(overlay.generation==0) ++overlay.generation;
    overlay.ready=true;
    return true;
}
unsigned GeometryOverlayReadiness() { return overlay.ready ? 0u : MissingProfileGeometry; }
std::uint64_t GeometryOverlayGeneration() { return overlay.ready ? overlay.generation : 0u; }
bool GeometryShaderOverride(unsigned key,unsigned index,unsigned expected,unsigned& replacement,
                            bool& hasOverride) {
    const Entry* entry=overlay.ready?Find(overlay.shaders,overlay.shaderIndex,key,index):nullptr;
    hasOverride=entry!=nullptr;
    if(!entry) { replacement=expected; return true; }
    if(entry->before!=expected) return false;
    replacement=entry->after; return true;
}
bool GeometryNameOverride(unsigned key,unsigned slot,unsigned expected,unsigned& replacement,
                          bool& hasOverride) {
    const Entry* entry=overlay.ready?Find(overlay.names,overlay.nameIndex,key,slot):nullptr;
    hasOverride=entry!=nullptr;
    if(!entry) { replacement=expected; return true; }
    if(entry->before!=expected) return false;
    replacement=entry->after; return true;
}
bool GeometryTextureKey(unsigned key,unsigned slot,unsigned baseline,unsigned& resolved,
                        bool& hasOverride) {
    return GeometryNameOverride(key,slot,baseline,resolved,hasOverride);
}
#if !defined(__x86_64__)
void* RetainGeometryElementCopy(const void* source,std::size_t bytes) {
    if(!source || bytes!=0x68) return nullptr;
    elementCopies.emplace_back();
    auto& copy=elementCopies.back();
    std::memcpy(copy.data(),source,copy.size());
    return copy.data();
}
void* ResolveTextureMetadataCopy(unsigned requestedKey,unsigned authoredEffectKey,
                                 const void* source,
                                 bool diffuse,bool fixedTreeRenderOrder,bool glass) {
    if(!source) return nullptr;
    const unsigned flags=(diffuse?1u:0u)|(fixedTreeRenderOrder?2u:0u)|(glass?4u:0u);
    for(const auto& item:textureCopyCache) {
        if(item.source==source && item.key==requestedKey &&
           item.effectKey==authoredEffectKey && item.flags==flags && item.result)
            return const_cast<void*>(item.result);
    }
    XboxTextureRecordCopy candidate{};
    if(!BuildXboxTextureMetadata({requestedKey,authoredEffectKey,diffuse,
                                  fixedTreeRenderOrder,glass},source,candidate))
        return nullptr;
    if(std::memcmp(candidate.bytes.data(),source,candidate.bytes.size())==0)
        return const_cast<void*>(source);
    textureCopies.emplace_back();
    auto& copy=textureCopies.back();
    copy=candidate;
    textureCopyCache.push_back({source,requestedKey,authoredEffectKey,flags,copy.bytes.data()});
    return copy.bytes.data();
}
void BeginGeometryPreparation() { ++preparationDepth; }
void EndGeometryPreparation() {
    if(preparationDepth!=0) --preparationDepth;
    if(preparationDepth==0 && releaseDeferred) {
        if(EffectDrawQueue::PendingRecordCount()==0) {
            elementCopies.clear(); textureCopies.clear(); textureCopyCache.clear(); releaseDeferred=false;
        }
    }
}
void ReleaseQueuedGeometryCopies() {
    if(preparationDepth!=0 || EffectDrawQueue::PendingRecordCount()!=0) {
        releaseDeferred=true; return;
    }
    elementCopies.clear(); textureCopies.clear(); textureCopyCache.clear(); releaseDeferred=false;
}
#endif
} // namespace nfs::render::xbox360
