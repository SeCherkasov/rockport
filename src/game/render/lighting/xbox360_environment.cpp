#include "game/render/lighting/xbox360_environment.h"
#include "game/render/lighting/xbox360_environment_format.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <vector>
#include <utility>

#include "core/opaque.h"
#include "core/hash.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/collections/array.h"
#include "game/render/original_data/objects.h"
#include "platform/render/native.h"

namespace nfs::render::xbox360_environment {

GraphicsProfile ActiveGraphicsProfile() {
    void* const device = *::nfs::OpaqueAt<void*>(NFS_AT(bss_00982BDC));
    return ::nfs::platform::render::native::ActiveGraphicsProfile(device);
}

Xbox360PostprocessSettings ReadXbox360PostprocessSettings() {
    // X360Stuff.ini, [ENHANCEMENTS]: the retail Xbox 360 uses the black bloom
    // curve for both black and colour bloom; its exposure middle gray is 0.14
    // and forced luminance is disabled (0.0).
    return {false, 0.14f, 0.0f};
}

namespace {
constexpr unsigned kVisualLookClass = 0x339f7d3du;
constexpr unsigned kTimeOfDayClass = 0x399ed882u;
constexpr unsigned kVisualEffectClass = 0x6ab2d241u;
std::vector<PresetRecord<56>> kVisualLookValues;
std::vector<PresetRecord<31>> kTimeOfDayValues;
std::vector<PresetRecord<22>> kVisualEffectValues;
std::vector<AmbientScale> ambientScales;
std::vector<AmbientScale> ambientScaleLookup;
std::vector<unsigned> environmentBloomTextures, parallaxNormalMaps;
std::vector<unsigned> grassTextureKeys, glassModelKeys;
std::array<float,16> grassMaterialValues{};
std::array<unsigned,4> treeMaterialWords{};
std::array<unsigned,4> carShadowColourWords{};
std::array<unsigned,3> xenonParticleResourceKeys{};
bool resourcesReady = false;
std::vector<AttributeOperation> attributeOperations;
struct AttributeCopy {
    unsigned classKey, recordKey, source;
    std::vector<unsigned char> bytes;
};
std::vector<AttributeCopy> attributeCopies;
std::vector<unsigned> attributeCopyLookup;
attrib::Database* attributeDatabase = nullptr;

unsigned Read32(const unsigned char* p) {
    return unsigned(p[0]) | (unsigned(p[1])<<8) |
           (unsigned(p[2])<<16) | (unsigned(p[3])<<24);
}
unsigned Crc32(const unsigned char* bytes, unsigned size) {
    unsigned crc = ~0u;
    for (unsigned i=0;i<size;++i) {
        crc ^= bytes[i];
        for (unsigned bit=0;bit<8;++bit)
            crc = (crc>>1) ^ (0xedb88320u & (0u-(crc&1u)));
    }
    return ~crc;
}

bool IsPart1Class(unsigned key) {
    return key==HashString("light_flares_cg") || key==HashString("emittergroup") ||
           key==HashString("emitterdata");
}

bool WriteAttributeNumber(unsigned char* destination, const attrib::ClassFieldDesc& field,
                          const AttributeOperation& op, attrib::Database& database) {
    const auto* type=database.FindValueType(field.type_key);
    if(!type || type->key!=field.type_key || !type->name || type->size!=field.size) return false;
    const char* name=type->name;
    const bool scalar=std::strcmp(name,"EA::Reflection::Float")==0;
    const bool vector=std::strcmp(name,"Attrib::Types::FloatColour")==0 ||
        std::strcmp(name,"Attrib::Types::Vector2")==0 ||
        std::strcmp(name,"Attrib::Types::Vector3")==0 ||
        std::strcmp(name,"Attrib::Types::Vector4")==0;
    if(scalar || vector) {
        if((scalar && field.size!=4) || op.component>=field.size/4) return false;
        std::memcpy(destination+op.component*4,&op.floatWord,4); return true;
    }
    if(op.component || op.kind!=AttributeOperationKind::IntegerNumber) return false;
    float value; std::memcpy(&value,&op.floatWord,4);
    const unsigned word=op.integerWord;
    bool valid=false;
    if(std::strcmp(name,"EA::Reflection::UInt8")==0) valid=value>=0 && word<=255 && field.size==1;
    else if(std::strcmp(name,"EA::Reflection::UInt16")==0) valid=value>=0 && word<=65535 && field.size==2;
    else if(std::strcmp(name,"EA::Reflection::UInt32")==0 ||
            std::strcmp(name,"Attrib::Types::Colour")==0) valid=value>=0 && field.size==4;
    else if(std::strcmp(name,"EA::Reflection::Int32")==0)
        valid=(value<0 || word<=0x7fffffffu) && field.size==4;
    if(!valid) return false;
    std::memcpy(destination,&word,field.size); return true;
}

bool PrepareAttributeCopies() {
    auto* database=attrib::CurrentDatabase();
    if(!database) return false;
    if(attributeDatabase==database && !attributeCopies.empty()) {
        bool current=true;
        for(const auto& copy:attributeCopies) {
            auto* owner=attrib::Database::FindClass(database,copy.classKey);
            auto* record=owner?attrib::Class::FindCollection(owner,copy.recordKey):nullptr;
            if(!record || record->base!=copy.source) { current=false; break; }
        }
        if(current) return true;
    }
    std::vector<AttributeCopy> copies;
    for(const auto& op:attributeOperations) {
        auto* owner=attrib::Database::FindClass(database,op.classKey);
        auto* record=owner?attrib::Class::FindCollection(owner,op.recordKey):nullptr;
        const auto* field=owner?owner->FindFieldAtOrAfter(op.fieldKey):nullptr;
        // DefaultSuppressed only suppresses the class fallback entry in
        // Class::Initialize (0045c250). It does not remove this collection's
        // inline storage: the emitterdata fields carry flags0x0e in stock.
        if(!record || !record->base || record->owner_class!=owner || !field ||
           field->key!=op.fieldKey || !(field->flags&attrib::kFieldFlagDefaultWanted)) return false;
        AttributeCopy* copy=nullptr;
        for(auto& candidate:copies)
            if(candidate.classKey==op.classKey && candidate.recordKey==op.recordKey) { copy=&candidate; break; }
        if(!copy) {
            const auto* source=reinterpret_cast<const unsigned char*>(record->base);
            copies.push_back({op.classKey,op.recordKey,record->base,
                std::vector<unsigned char>(source,source+owner->instance_size)});
            copy=&copies.back();
        }
        const bool array=(field->flags&attrib::kFieldFlagArray)!=0;
        const unsigned extent=array?sizeof(attrib::Array)+field->capacity*field->size:field->size;
        if(field->offset>copy->bytes.size() || extent>copy->bytes.size()-field->offset) return false;
        unsigned char* destination=copy->bytes.data()+field->offset;
        if(op.kind==AttributeOperationKind::Resize || op.kind==AttributeOperationKind::ReferenceClass ||
           op.kind==AttributeOperationKind::ReferenceCollection) {
            // 0x0050C260 walks this embedded, unshifted RefSpec array directly.
            // Preserve the parallel range array and its native mismatch fallback.
            if(!array || field->type_key!=HashString("Attrib::RefSpec") || field->size!=12) return false;
            auto* header=reinterpret_cast<attrib::Array*>(destination);
            if(header->capacity!=field->capacity || header->count>header->capacity ||
               header->element_size!=12 || (header->flags&attrib::kArrayFlagShiftData)) return false;
            if(op.kind==AttributeOperationKind::Resize) {
                if(op.integerWord>header->capacity) return false;
                if(op.integerWord>header->count)
                    std::memset(destination+sizeof(*header)+header->count*12,0,
                        (op.integerWord-header->count)*12);
                header->count=static_cast<unsigned short>(op.integerWord);
            } else {
                if(op.element>=header->count) return false;
                auto* reference=reinterpret_cast<attrib::CollectionRef*>(
                    destination+sizeof(*header)+op.element*12);
                if(op.kind==AttributeOperationKind::ReferenceClass) reference->class_key=op.integerWord;
                else reference->collection_key=op.integerWord;
                reference->collection=nullptr;
            }
        } else if(array || op.element!=~0u || !WriteAttributeNumber(destination,*field,op,*database)) return false;
    }
    // The copy owns authored key pairs only. Consumers resolve a temporary
    // RefSpec so its mutable lookup cache never changes this immutable blob.
    for(auto& copy:copies) {
        if(copy.classKey!=HashString("emittergroup")) continue;
        auto* owner=attrib::Database::FindClass(database,copy.classKey);
        const auto* field=owner->FindFieldAtOrAfter(HashString("Emitters"));
        if(!field || field->key!=HashString("Emitters")) return false;
        auto* header=reinterpret_cast<attrib::Array*>(copy.bytes.data()+field->offset);
        auto* refs=reinterpret_cast<attrib::CollectionRef*>(header+1);
        for(unsigned i=0;i<header->count;++i) {
            refs[i].collection=nullptr;
            auto* referenced=attrib::Database::FindClass(database,refs[i].class_key);
            if(!referenced || !attrib::Class::FindCollection(referenced,refs[i].collection_key)) return false;
        }
    }
    // Keep authored copy order and byte ownership unchanged. Equal lookup
    // keys retain their original order so source identity still picks first.
    std::vector<unsigned> lookup;
    lookup.reserve(copies.size());
    for(unsigned i=0;i<copies.size();++i)lookup.push_back(i);
    std::sort(lookup.begin(),lookup.end(),[&](unsigned left,unsigned right) {
        const auto& a=copies[left];const auto& b=copies[right];
        if(a.classKey!=b.classKey)return a.classKey<b.classKey;
        if(a.recordKey!=b.recordKey)return a.recordKey<b.recordKey;
        return left<right;
    });
    // All allocations and validation precede publication of either bank.
    attributeCopies=std::move(copies);attributeCopyLookup=std::move(lookup);
    attributeDatabase=database;
    return true;
}
template<unsigned Count>
bool ReadRecords(const unsigned char*& source, unsigned count,
                 std::vector<PresetRecord<Count>>& records, unsigned fields) {
    for (unsigned i=0;i<count;++i) {
        PresetRecord<Count> record{Read32(source),{},Read32(source+4)};
        source += 8;
        for (const auto& prior : records) if (prior.key==record.key) return false;
        if (fields==7 ? ((record.fieldMask&31u)!=31u || (record.fieldMask&~127u))
                      : record.fieldMask!=~0u) return false;
        for (float& number : record.values) {
            const unsigned word = Read32(source); source += 4;
            std::memcpy(&number,&word,4);
            if (!std::isfinite(number)) return false;
        }
        records.push_back(record);
    }
    return true;
}

// ClassInitialize (0x0045c250) installs field offsets into defaults, and
// ClassAllocInstanceData allocates instance_size bytes for CollectionHandle.base.
// Never infer a field identity from its colour or from a neighbouring offset.
const attrib::ClassFieldDesc* ExactField(const attrib::Class& owner,
                                         const PresetField& preset) {
    const auto* field = owner.FindFieldAtOrAfter(preset.key);
    return field && field->key == preset.key &&
           !(field->flags & attrib::kFieldFlagArray) &&
           field->size == preset.count * sizeof(float) ? field : nullptr;
}

template<unsigned Count, unsigned Fields>
const float* Override(const attrib::CollectionHandle& record, unsigned classKey,
                      const std::vector<PresetRecord<Count>>& records,
                      const PresetField (&fields)[Fields], unsigned keyOrOffset,
                      bool byOffset) {
    if (!resourcesReady || ActiveGraphicsProfile() != GraphicsProfile::Xbox360 || !record.collection ||
        !record.collection->owner_class) return nullptr;
    const auto& owner = *static_cast<const attrib::Class*>(record.collection->owner_class);
    if (owner.key != classKey) return nullptr;
    const PresetRecord<Count>* values = nullptr;
    for (const auto& candidate : records)
        if (candidate.key == record.Key()) { values = &candidate; break; }
    if (!values) return nullptr;
    for (unsigned i = 0; i < Fields; ++i) {
        if (!(values->fieldMask & (1u << i))) continue;
        const auto& preset = fields[i];
        if (!byOffset && preset.key != keyOrOffset) continue;
        const auto* field = ExactField(owner, preset);
        if (!field) continue;
        if (!byOffset) return values->values.data() + preset.valueIndex;
        // Only schema-owned inline storage can alias a raw block read. External
        // attributes (e.g. FogSkyColour) are resolved by key instead.
        if (!(field->flags & attrib::kFieldFlagDefaultWanted) ||
            field->offset + field->size > owner.instance_size ||
            keyOrOffset < field->offset || keyOrOffset >= field->offset + field->size ||
            (keyOrOffset - field->offset) % sizeof(float)) continue;
        return values->values.data() + preset.valueIndex +
               (keyOrOffset - field->offset) / sizeof(float);
    }
    return nullptr;
}

template<unsigned Count, unsigned Fields>
unsigned CheckPreset(unsigned classKey,
                     const std::vector<PresetRecord<Count>>& records,
                     const PresetField (&fields)[Fields], unsigned missingClass,
                     unsigned missingField, unsigned missingRecord) {
    auto* database = attrib::CurrentDatabase();
    if (!database) return missingClass;
    auto* owner = attrib::Database::FindClass(database, classKey);
    if (!owner) return missingClass;
    unsigned issues = 0;
    for (const auto& preset : fields) {
        const auto* field = ExactField(*owner, preset);
        if (!field || ((field->flags & attrib::kFieldFlagDefaultWanted) &&
            field->offset + field->size > owner->instance_size)) issues |= missingField;
    }
    for (const auto& record : records) {
        const auto* collection = attrib::Class::FindCollection(owner, record.key);
        if (!collection || !collection->base || collection->owner_class != owner)
            issues |= missingRecord;
    }
    return issues;
}
}  // namespace

bool PrepareEnvironmentResources(const char* path) {
    if (resourcesReady) return true;
    if (!path) return false;
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if (!file || file.tellg()!=static_cast<std::streamoff>(kEnvironmentPackBytes)) return false;
    std::array<unsigned char,kEnvironmentPackBytes> bytes{};
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()) ||
        std::memcmp(bytes.data(),"XEP4",4)!=0 || Read32(bytes.data()+4)!=4 ||
        Read32(bytes.data()+8)!=5 || Read32(bytes.data()+12)!=8 ||
        Read32(bytes.data()+16)!=7 || Read32(bytes.data()+20)!=102 ||
        Read32(bytes.data()+24)!=16 || Read32(bytes.data()+28)!=78 ||
        Read32(bytes.data()+32)!=16 || Read32(bytes.data()+36)!=4 ||
        Read32(bytes.data()+40)!=52 || Read32(bytes.data()+44)!=40 ||
        Crc32(bytes.data(),bytes.size()-4)!=Read32(bytes.data()+bytes.size()-4)) return false;
    std::vector<PresetRecord<56>> looks;
    std::vector<PresetRecord<31>> days;
    std::vector<PresetRecord<22>> effects;
    std::vector<AmbientScale> scales;
    std::vector<unsigned> bloom, parallax, grass, glass;
    std::array<float,16> grassValues{};
    std::array<unsigned,4> treeWords{};
    const unsigned char* source = bytes.data()+48;
    if (!ReadRecords(source,5,looks,8) || !ReadRecords(source,8,days,13) ||
        !ReadRecords(source,7,effects,7)) return false;
    // ASI source order is significant: repeated solid keys keep first-match semantics.
    for (unsigned i=0;i<102;++i) {
        AmbientScale scale{Read32(source),Read32(source+4)}; source += 8;
        float number; std::memcpy(&number,&scale.word,4);
        if (!scale.solidKey || !std::isfinite(number) || number<=0) return false;
        scales.push_back(scale);
    }
    for (unsigned i=0;i<16;++i) {
        const unsigned key=Read32(source); source += 4;
        if (!key) return false;
        bloom.push_back(key);
    }
    for (unsigned i=0;i<78;++i) {
        const unsigned key=Read32(source); source += 4;
        if (!key) return false;
        parallax.push_back(key);
    }
    for (float& value : grassValues) {
        const unsigned word=Read32(source); source+=4;
        std::memcpy(&value,&word,4);
        if (!std::isfinite(value)) return false;
    }
    // Grass FX indexes six-entry shell tables with int(MAXSHELLS), and the
    // draw producer uses this same authored count. Only shell counts1..5 exist.
    if(grassValues[4]<1 || grassValues[4]>5 || std::trunc(grassValues[4])!=grassValues[4]) return false;
    for (unsigned& word : treeWords) {
        word=Read32(source); source+=4;
        float value; std::memcpy(&value,&word,4);
        if (!std::isfinite(value)) return false;
    }
    for (unsigned count : {52u,40u}) {
        auto& keys=count==52 ? grass : glass;
        for (unsigned i=0;i<count;++i) {
            const unsigned key=Read32(source); source+=4;
            if (!key) return false;
            for (unsigned prior : keys) if (prior==key) return false;
            keys.push_back(key);
        }
    }
    std::array<unsigned,4> carShadowWords{};
    for (unsigned& word : carShadowWords) {
        word=Read32(source); source+=4;
        float value; std::memcpy(&value,&word,4);
        if (!std::isfinite(value) || value<0 || value>1) return false;
    }
    if(Read32(source)!=kPart1OperationCount) return false;
    source+=4;
    std::vector<AttributeOperation> operations;
    for(unsigned i=0;i<kPart1OperationCount;++i) {
        AttributeOperation op{Read32(source),Read32(source+4),Read32(source+8),
            Read32(source+12),Read32(source+16),static_cast<AttributeOperationKind>(Read32(source+20)),
            Read32(source+24),Read32(source+28)};
        source+=32;
        if(!IsPart1Class(op.classKey) || !op.recordKey || !op.fieldKey || op.component>3 ||
           static_cast<unsigned>(op.kind)>4) return false;
        if(op.kind==AttributeOperationKind::Number || op.kind==AttributeOperationKind::IntegerNumber) {
            float value; std::memcpy(&value,&op.floatWord,4);
            if(!std::isfinite(value) || op.element!=~0u) return false;
            if(op.kind==AttributeOperationKind::IntegerNumber) {
                // Match the builder's stored binary32 word. GCC's x87 excess
                // precision otherwise compares the exact integer to its rounded
                // float and rejects valid packed colours above24 significant bits.
                const volatile float integerValue=value<0 ? static_cast<float>(static_cast<int>(op.integerWord)) :
                                                            static_cast<float>(op.integerWord);
                if(integerValue!=value) return false;
            } else if(op.integerWord) return false;
        } else {
            if(op.classKey!=HashString("emittergroup") || op.fieldKey!=HashString("Emitters") ||
               op.component || op.floatWord) return false;
            if(op.kind==AttributeOperationKind::Resize) {
                if(op.element!=~0u || op.integerWord>255) return false;
            } else if(op.element>255 || !op.integerWord) return false;
        }
        operations.push_back(op);
    }
    std::array<unsigned,3> xenonKeys{};
    for(unsigned& key:xenonKeys) {
        key=Read32(source); source+=4;
        if(!key) return false;
    }
    if (source!=bytes.data()+bytes.size()-4) return false;
    auto scaleLookup = scales;
    std::stable_sort(scaleLookup.begin(),scaleLookup.end(),
        [](const AmbientScale& left, const AmbientScale& right) {
            return left.solidKey < right.solidKey;
        });
    kVisualLookValues=std::move(looks); kTimeOfDayValues=std::move(days);
    kVisualEffectValues=std::move(effects); ambientScales=std::move(scales);
    ambientScaleLookup=std::move(scaleLookup);
    environmentBloomTextures=std::move(bloom); parallaxNormalMaps=std::move(parallax);
    grassMaterialValues=grassValues; treeMaterialWords=treeWords;
    grassTextureKeys=std::move(grass); glassModelKeys=std::move(glass);
    carShadowColourWords=carShadowWords;
    attributeOperations=std::move(operations);
    xenonParticleResourceKeys=xenonKeys;
    resourcesReady=true;
    return true;
}
bool EnvironmentResourcesReady() { return resourcesReady; }
const std::vector<AmbientScale>& AmbientScales() { return ambientScales; }
unsigned AmbientScaleWord(unsigned solidKey, unsigned diffuseKey) {
    const auto entry = std::lower_bound(ambientScaleLookup.begin(),ambientScaleLookup.end(),solidKey,
        [](const AmbientScale& scale, unsigned key) { return scale.solidKey < key; });
    if (entry == ambientScaleLookup.end() || entry->solidKey != solidKey)
        return 0x3f800000u;
    // Apply the diffuse exception only after finding the solid in the pack.
    if (solidKey == 0x0cfa7606u && diffuseKey != 0x764d5d0cu)
        return 0x3f400000u;
    return entry->word;
}
const std::vector<unsigned>& EnvironmentBloomTextures() { return environmentBloomTextures; }
const std::vector<unsigned>& ParallaxNormalMaps() { return parallaxNormalMaps; }
const std::vector<unsigned>& GrassTextureKeys() { return grassTextureKeys; }
const std::vector<unsigned>& GlassModelKeys() { return glassModelKeys; }
const std::array<float,16>* GrassMaterialValues() { return resourcesReady ? &grassMaterialValues : nullptr; }
const std::array<unsigned,4>* TreeMaterialWords() { return resourcesReady ? &treeMaterialWords : nullptr; }
const std::array<unsigned,4>* CarShadowColourWords() { return resourcesReady ? &carShadowColourWords : nullptr; }
const std::array<unsigned,3>* XenonParticleResourceKeys() { return resourcesReady ? &xenonParticleResourceKeys : nullptr; }

const unsigned char* ReadProfileAttributeBase(const attrib::CollectionHandle& record) {
    return ReadProfileAttributeBase(record,ActiveGraphicsProfile());
}
const unsigned char* ReadProfileAttributeBase(const attrib::CollectionHandle& record,
                                             GraphicsProfile profile) {
    const auto* baseline=reinterpret_cast<const unsigned char*>(record.base);
    if(!resourcesReady || profile!=GraphicsProfile::Xbox360 || !record.collection ||
       !record.collection->owner_class || attributeDatabase!=attrib::CurrentDatabase()) return baseline;
    const auto* owner=static_cast<const attrib::Class*>(record.collection->owner_class);
    const auto key=std::pair{owner->key,record.Key()};
    auto entry=std::lower_bound(attributeCopyLookup.begin(),attributeCopyLookup.end(),key,
        [](unsigned index,const auto& key) {
            const auto& copy=attributeCopies[index];
            return std::pair{copy.classKey,copy.recordKey}<key;
        });
    for(;entry!=attributeCopyLookup.end();++entry) {
        const auto& copy=attributeCopies[*entry];
        if(copy.classKey!=key.first || copy.recordKey!=key.second)break;
        if(copy.source==record.base)return copy.bytes.data();
    }
    return baseline;
}

const float* TryGetTimeOfDayOverride(const attrib::CollectionHandle& record,
                                    unsigned fieldKey) {
    return Override(record, kTimeOfDayClass, kTimeOfDayValues, kTimeOfDayFields,
                    fieldKey, false);
}
const float* TryGetTimeOfDayOverrideAtOffset(const attrib::CollectionHandle& record,
                                            unsigned offset) {
    return Override(record, kTimeOfDayClass, kTimeOfDayValues, kTimeOfDayFields,
                    offset, true);
}
const float* TryGetVisualLookOverrideAtOffset(const attrib::CollectionHandle& record,
                                             unsigned offset) {
    return Override(record, kVisualLookClass, kVisualLookValues, kVisualLookFields,
                    offset, true);
}
const float* TryGetVisualEffectOverride(const attrib::CollectionHandle& record,
                                       unsigned fieldKey) {
    return Override(record, kVisualEffectClass, kVisualEffectValues, kVisualEffectFields,
                    fieldKey, false);
}
const float* ReadVisualEffectFieldAtOffset(const attrib::CollectionHandle& record,
                                          unsigned offset) {
    if (const float* value = Override(record, kVisualEffectClass, kVisualEffectValues,
                                     kVisualEffectFields, offset, true)) return value;
    return reinterpret_cast<const float*>(record.base + offset);
}
unsigned Xbox360EnvironmentReadiness() {
    // The supplied transition (49) and RGB (48) float words match the supported baseline
    // bit for bit. Those 97 authored updates require no runtime override.
    // GLOBAL/attributes.bin SHA256:
    // 3d0362f2c052b2f93576852f504cb7806b14eefbf83b8531d45dc1d430ec6337
    // reset_tod_filter.nfsms SHA256:
    // 40f6656b78fb5cd3ca75382880e69fe2982504582223669439b33a013d5e44d5
    if (!resourcesReady || !PrepareAttributeCopies()) return MissingEnvironmentResource;
    return CheckPreset(kTimeOfDayClass, kTimeOfDayValues, kTimeOfDayFields,
                       MissingTimeOfDayClass, MissingTimeOfDayField, MissingTimeOfDayRecord) |
           CheckPreset(kVisualLookClass, kVisualLookValues, kVisualLookFields,
                       MissingVisualLookClass, MissingVisualLookField, MissingVisualLookRecord) |
           CheckPreset(kVisualEffectClass, kVisualEffectValues, kVisualEffectFields,
                       MissingVisualEffectClass, MissingVisualEffectField, MissingVisualEffectRecord);
}
}  // namespace nfs::render::xbox360_environment
