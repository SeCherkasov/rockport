#include "game/car/parts/native_car_part_resolver.h"
#include "game/file/archives/resource_bundle.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/math/scalar/random.h"
#include "platform/game_directory.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <span>
#include <fstream>
#include <sstream>
#include <cstdio>

namespace nfs::frontend::native {
namespace {
using Bytes = std::span<const std::uint8_t>;
std::uint32_t Word(const std::uint8_t* p) {
    std::uint32_t result;
    std::memcpy(&result, p, sizeof result);
    return result;
}
std::uint32_t Hash(std::string_view text) {
    std::uint32_t hash = 0xffffffffu;
    for (unsigned char c : text) hash = hash * 33u + c;
    return hash;
}
std::string_view Text(Bytes bytes) {
    const auto* p = reinterpret_cast<const char*>(bytes.data());
    const auto* end = static_cast<const char*>(std::memchr(p, 0, bytes.size()));
    return {p, end ? static_cast<std::size_t>(end - p) : bytes.size()};
}
// Slot schema from ReadRidePartSlotKind (739680), independent of car assets.
unsigned SlotKind(unsigned slot) {
    if (slot <= 65) return slot;
    if (slot == 66) return 67;
    if (slot <= 76) return slot;
    if (slot == 77) return 79;
    if (slot == 78) return 78;
    if (slot <= 82) return 77;
    if (slot <= 130) return 80;
    if (slot == 131) return 81;
    if (slot == 132) return 82;
    if (slot <= 135) return 83;
    return slot - 52;
}
}

bool NativeCarPartResolver::Load(const std::filesystem::path& root, std::string& error) {
    NativeCarPartResolver next;
    file::ResourceBundle bundle;
    if (!bundle.Read(root / "GLOBAL" / "GLOBALB.BUN", error)) return false;
    const auto image = bundle.Bytes();
    auto invalid = [&] { error = "invalid vehicle part resource tables in GLOBALB.BUN"; return false; };
    auto walk = [&](auto&& recurse, Bytes bytes, unsigned depth) -> bool {
        if (depth > 16) return invalid();
        while (!bytes.empty()) {
            if (bytes.size() < 8) return invalid();
            const auto id = Word(bytes.data()), size = Word(bytes.data() + 4);
            if (size > bytes.size() - 8) return invalid();
            const auto payload = bytes.subspan(8, size);
            if (id == 0x34600u) {
                // LoaderCarParts rounds the chunk header+0x17 to sixteen.
                const auto offset = static_cast<std::size_t>(payload.data() - image.data());
                const auto skip = ((offset + 15u) & ~std::size_t(15)) - offset;
                if (skip > size || (size - skip) / 0xd0u < 0x54u) return invalid();
                next.models_.clear();
                for (unsigned n = 0; n < 0x54u; ++n) {
                    const auto model = payload.subspan(skip + n * 0xd0u, 0xd0u);
                    next.models_.push_back({Hash(Text(model.subspan(0x10, 0x80))),
                                            Hash(Text(model.first(0x10))), Word(model.data()+0x90),
                                            Word(model.data()+0xcc),Word(model.data()+0x94),model[0xc7]!=0,
                                            static_cast<std::int8_t>(model[0x5d]),static_cast<std::int8_t>(model[0x5e]),std::string(Text(model.first(0x10)))});
                }
            } else if (id == 0x34607u) {
                if (size < 0x458u || (size - 0x458u) % 16u) return invalid();
                next.defaults_.clear(); next.overrides_.clear();
                for (unsigned p = 0; p < 0x458u; p += 4)
                    next.defaults_.push_back(Word(payload.data() + p));
                for (unsigned p = 0x458u; p < size; p += 16)
                    next.overrides_.push_back({Word(payload.data()+p), Word(payload.data()+p+4),
                                               Word(payload.data()+p+8), Word(payload.data()+p+12)});
            } else if (id == 0x80034602u) {
                // Six blocks follow the serialized 34603 table prefix.
                if (size < 0x44u || Word(payload.data()) != 0x34603u) return invalid();
                std::size_t p = 8u + Word(payload.data()+4);
                Bytes blocks[6];
                for (auto& block : blocks) {
                    if (p > size || size - p < 8) return invalid();
                    const auto length = Word(payload.data()+p+4);
                    if (length > size-p-8) return invalid();
                    block = payload.subspan(p+8, length);
                    p += length+8;
                }
                const auto typeCount = Word(payload.data()+0x30);
                const auto partCount = Word(payload.data()+0x40);
                if (typeCount > blocks[4].size()/4 || partCount > blocks[5].size()/14 ||
                    partCount > static_cast<unsigned>(std::numeric_limits<int>::max())) return invalid();
                next.types_.clear();
                for (unsigned n=0; n<typeCount; ++n) next.types_.push_back(Word(blocks[4].data()+n*4));
                std::vector<Part> parts;
                parts.reserve(partCount);
                for (unsigned n=0; n<partCount; ++n) {
                    const auto* row = blocks[5].data()+n*14;
                    if (row[7] >= typeCount) return invalid();
                    parts.push_back({Word(row), row[4], row[7], row[6], std::uint8_t(row[5]>>5),std::uint8_t(row[5]&31u),
                                     std::uint16_t(row[10] | unsigned(row[11])<<8),
                                     std::uint16_t(row[12] | unsigned(row[13])<<8),
                                     std::uint16_t(row[8] | unsigned(row[9])<<8)});
                }
                next.tables_.push_back(std::move(parts));
                if(blocks[1].size()%2 || blocks[2].size()%8) return invalid();
                TagTable tags;
                tags.strings.assign(blocks[0].begin(),blocks[0].end());
                if(blocks[3].size()%24) return invalid();
                tags.descriptors.assign(blocks[3].begin(),blocks[3].end());
                tags.modelTypes=next.types_;
                for(std::size_t n=0;n<blocks[1].size();n+=2)
                    tags.lists.push_back(blocks[1][n] | unsigned(blocks[1][n+1])<<8);
                for(std::size_t n=0;n<blocks[2].size();n+=8)
                    tags.values.emplace_back(Word(blocks[2].data()+n),Word(blocks[2].data()+n+4));
                next.tags_.push_back(std::move(tags));
            } else if (id & 0x80000000u) {
                if (!recurse(recurse, payload, depth+1)) return false;
            }
            bytes = bytes.subspan(size+8);
        }
        return true;
    };
    if (!walk(walk, image, 0)) return false;
    if (next.models_.empty() || next.defaults_.size()!=278 || next.tables_.empty() || next.types_.empty())
        return invalid();
    std::ifstream randomParts(platform::BundledAssetPath("manifests/random-ride-parts.txt"));
    if(!randomParts){error="cannot open random-ride-parts.txt";return false;}
    std::string line;
    while(std::getline(randomParts,line)) {
        std::istringstream row(line);std::string kind,name;
        if(!(row>>kind)||kind[0]=='#')continue;
        unsigned slot,model,key;
        if(kind=="exclude" && (row>>model>>slot>>std::hex>>key) && model<next.models_.size() && slot<139)
            next.exclusions_.push_back({model,slot,key});
        else if((kind=="dependent" || kind=="default-colour") && (row>>slot>>name) && slot<139)
            (kind=="dependent"?next.dependentParts_:next.defaultColours_).emplace_back(slot,name);
        else if(kind=="vinyl-brand" && (row>>name))next.excludedVinylBrand_=Hash(name);
        else if(kind=="race-paint-brand" && (row>>std::hex>>key))next.excludedRacePaintBrand_=key;
        else {error="invalid random-ride-parts.txt record";return false;}
    }
    if(next.exclusions_.size()!=330 || next.dependentParts_.size()!=10 || next.defaultColours_.size()!=7 ||
       !next.excludedVinylBrand_ || !next.excludedRacePaintBrand_) {
        error="incomplete random-ride-parts.txt";return false;
    }
    for(unsigned slot:{46u,49u,47u,48u,50u,51u,72u,73u,74u,75u})
        if(std::count_if(next.dependentParts_.begin(),next.dependentParts_.end(),
                [&](const auto& entry){return entry.first==slot;})!=1) {
            error="invalid random-ride-parts.txt dependency slots";return false;
        }
    for(unsigned slot:{133u,134u,135u,79u,80u,81u,82u})
        if(std::count_if(next.defaultColours_.begin(),next.defaultColours_.end(),
                [&](const auto& entry){return entry.first==slot;})!=1) {
            error="invalid random-ride-parts.txt colour slots";return false;
        }
    *this = std::move(next);
    return true;
}

int NativeCarPartResolver::Next(std::string_view modelName,unsigned slot,int cursor,int level,std::uint32_t key) const {
    if(slot>=139 || defaults_.size()!=278)return -1;
    const auto modelIndex=ModelIndex(modelName);
    if(modelIndex>=models_.size())return -1;
    const auto& model=models_[modelIndex];
    std::uint32_t pair[]{defaults_[slot*2],defaults_[slot*2+1]};
    bool overridden=false;
    for(const auto& row:overrides_)if(row.model==model.type && row.slot==slot) {
        pair[0]=row.first;pair[1]=row.second;overridden=true;break;
    }
    if(!overridden)for(auto& type:pair)if(type==0xffffffffu)type=model.type;
    unsigned matched=0,cursorTable=~0u,cursorRow=0;
    if(cursor>=0) {
        unsigned index=cursor;
        for(unsigned table=0;table<tables_.size();++table) {
            if(index>=tables_[table].size()){index-=tables_[table].size();continue;}
            cursorTable=table;cursorRow=index;
            const auto type=tags_[table].modelTypes[tables_[table][index].type];
            while(matched<2 && pair[matched]!=type)++matched;
            break;
        }
        if(cursorTable==~0u || matched==2)return -1;
    }
    for(unsigned pass=matched;pass<2;++pass) {
        if(!pair[pass])continue;
        unsigned base=0;
        for(unsigned table=0;table<tables_.size();++table) {
            const bool resumed=cursor>=0 && pass==matched;
            // NewGetCarPart747C40 resumes only the cursor's actual table.
            if(!resumed || table==cursorTable) {
                for(unsigned row=resumed?cursorRow+1:0;row<tables_[table].size();++row) {
                    const auto& part=tables_[table][row];
                    if(part.kind==SlotKind(slot) && tags_[table].modelTypes[part.type]==pair[pass] &&
                       (!key || part.key==key) && (level==-1 || int(part.attachmentLevel)==level))return base+row;
                }
            }
            base+=tables_[table].size();
        }
    }
    return -1;
}

void NativeCarPartResolver::BuildBodyDependents(unsigned model,std::string_view modelName,int body,
        std::span<std::int16_t> parts) const {
    if(body<0){for(const auto& [dependent,suffix]:dependentParts_)parts[dependent]=-1;return;}
    const int kit=static_cast<int>(TaggedValue(body,0x796c0cb0u));
    char number[32];std::snprintf(number,sizeof number,"_KIT%02d_",kit);
    const auto prefix=models_[model].partPrefix+number;
    for(const auto& [dependent,suffix]:dependentParts_)
        parts[dependent]=Next(modelName,dependent,-1,-1,Hash(prefix+suffix));
}

bool NativeCarPartResolver::RebuildBodyDependentParts(std::string_view modelName,
        std::span<std::int16_t> parts,std::string& error) const {
    const auto model=ModelIndex(modelName);
    if(model>=models_.size()||parts.size()!=139||dependentParts_.size()!=10){
        error="body-dependent ride requires its loaded model and 139 parts";return false;
    }
    const int body=Contains(parts[23])?parts[23]:-1;
    BuildBodyDependents(model,modelName,body,parts);
    error.clear();return true;
}

bool NativeCarPartResolver::MakeRandomRaceRide(const NativePlayerCarRide& stockRide,bool collectorsEdition,
        NativePlayerCarRide& output,std::string& error) const {
    const auto model=ModelIndex(stockRide.modelName);
    if(model>=models_.size() || exclusions_.size()!=330) {
        error="random race ride requires its loaded model and exclusion catalogue";return false;
    }
    auto ride=stockRide;ride.parts.fill(-1);ride.hasUpgradePackage=false;ride.upgrades={};
    const auto set=[&](unsigned slot,int part) {
        // SetPart756E90's read-only dependent slots are rebuilt by the body.
        if((slot>=46 && slot<=51) || slot==67 || (slot>=72 && slot<=75))return;
        if(slot==23)BuildBodyDependents(model,stockRide.modelName,part,ride.parts);
        ride.parts[slot]=static_cast<std::int16_t>(part);
    };
    // ApplyDefaultParts7594A0: ordinary defaults require attachment level0.
    for(unsigned slot=0;slot<139;++slot) {
        if((model==4 && slot==58) || slot==77 || (slot>=83 && slot<=130))continue;
        int part=-1;
        if(slot==76)part=Next(stockRide.modelName,slot,-1,-1,models_[model].paint);
        else if(slot>=133 && slot<=135) {
            const auto found=std::find_if(defaultColours_.begin(),defaultColours_.end(),
                [&](const auto& entry){return entry.first==slot;});
            part=Next(stockRide.modelName,slot,-1,-1,Hash(found->second));
            if(part<0)part=Next(stockRide.modelName,slot,-1,0);
        } else part=Next(stockRide.modelName,slot,-1,0);
        if(part>=0)set(slot,part);
    }
    for(const auto& [slot,name]:defaultColours_)if(slot>=79 && slot<=82)
        set(slot,Next(stockRide.modelName,slot,-1,-1,Hash(name)));
    const auto randomPart=[&](unsigned slot) {
        unsigned count=0;
        for(int part=Next(stockRide.modelName,slot);part>=0;part=Next(stockRide.modelName,slot,part))++count;
        int part=-1;
        for(unsigned attempt=0;attempt<15;++attempt) {
            const unsigned steps=math::RandomBelow(count)+1;
            for(unsigned step=0;step<steps;++step)part=Next(stockRide.modelName,slot,part);
            if(part<0)continue;
            const auto brand=TaggedValue(part,0xebb03e66u);
            if(slot==77 && (Category(part)==8 || (!collectorsEdition && brand==excludedVinylBrand_)))continue;
            if(slot==76 && brand==excludedRacePaintBrand_)continue; // RideInfo mode2.
            unsigned index=part;std::uint32_t key=0;
            for(const auto& table:tables_) {
                if(index<table.size()){key=table[index].key;break;}index-=table.size();
            }
            if(std::any_of(exclusions_.begin(),exclusions_.end(),[&](const auto& entry) {
                return entry.model==model && entry.slot==slot && entry.key==key;
            }))continue;
            set(slot,part);return;
        }
    };
    // SetRandomParts75B220's arrangement2 falls through arrangement1.
    const auto arrangement=math::RandomBelow(3);
    if(arrangement==0)for(unsigned slot:{23u,44u,76u,66u,78u})randomPart(slot);
    else {
        if(arrangement==2)for(unsigned slot:{23u,44u,66u,78u,131u,62u,63u})randomPart(slot);
        for(unsigned slot:{76u,77u,79u,80u,81u,82u})randomPart(slot);
    }
    output=std::move(ride);error.clear();return true;
}

unsigned NativeCarPartResolver::ModelIndex(std::string_view modelName) const {
    const auto key = Hash(modelName);
    for (const auto& model : models_) if (model.name == key) return model.index;
    return ~0u;
}
unsigned NativeCarPartResolver::RenderKind(std::string_view modelName)const {
    const auto key=Hash(modelName);
    for(const auto& model:models_)if(model.name==key)return model.renderKind;
    return 0;
}
bool NativeCarPartResolver::UsesCompositeSkin(std::string_view modelName)const {
    // RideInfo::SetCompositeNameHash747F10 gates the dummy skin on CarType+C7.
    const auto key=Hash(modelName);
    for(const auto& model:models_)if(model.name==key)return model.compositeSkin;
    return false;
}

int NativeCarPartResolver::Resolve(std::string_view modelName, unsigned slot, std::uint32_t key) const {
    if (slot >= 139 || defaults_.size()!=278) return -1;
    const auto nameHash = Hash(modelName);
    const Model* model = nullptr;
    for (const auto& row : models_) if (row.name == nameHash) { model = &row; break; }
    if (!model || model->index >= models_.size()) return -1;
    model = &models_[model->index];
    // ApplyDefaultParts 7594A0 reads the model's default body paint key.
    if(slot==76 && key==0) key=model->paint;
    std::uint32_t pair[2] = {defaults_[slot*2], defaults_[slot*2+1]};
    bool overridden = false;
    for (const auto& row : overrides_) if (row.model==model->type && row.slot==slot) {
        pair[0]=row.first; pair[1]=row.second; overridden=true; break;
    }
    if (!overridden) for (auto& type : pair) if (type==0xffffffffu) type=model->type;
    for (const auto type : pair) {
        if (!type) continue;
        int passed = 0;
        for (const auto& table : tables_) {
            for (std::size_t n=0; n<table.size(); ++n) {
                const auto& row = table[n];
                if (row.kind==SlotKind(slot) && row.type<types_.size() && types_[row.type]==type &&
                    (key==0 || row.key==key)) return passed+static_cast<int>(n);
            }
            passed += static_cast<int>(table.size());
        }
    }
    return -1;
}

std::vector<int> NativeCarPartResolver::Available(std::string_view modelName, unsigned slot) const {
    if(slot>=139 || defaults_.size()!=278)return {};
    const auto name=Hash(modelName);
    const Model* model=nullptr;
    for(const auto& row:models_)if(row.name==name){model=&row;break;}
    if(!model || model->index>=models_.size())return {};
    model=&models_[model->index];
    std::uint32_t pair[]{defaults_[slot*2],defaults_[slot*2+1]};
    bool overridden=false;
    for(const auto& row:overrides_)if(row.model==model->type && row.slot==slot){pair[0]=row.first;pair[1]=row.second;overridden=true;break;}
    if(!overridden)for(auto& type:pair)if(type==0xffffffffu)type=model->type;
    std::vector<int> result;
    for(const auto type:pair)if(type){
        int base=0;
        for(const auto& table:tables_){
            for(std::size_t i=0;i<table.size();++i){const auto& part=table[i];
                if(part.kind==SlotKind(slot) && part.type<types_.size() && types_[part.type]==type &&
                   std::find(result.begin(),result.end(),base+int(i))==result.end())result.push_back(base+int(i));}
            base+=int(table.size());
        }
    }
    return result;
}

std::pair<int,int> NativeCarPartResolver::WheelDiameterRange(std::string_view modelName) const {
    const auto key=Hash(modelName);
    for(const auto& model:models_)if(model.name==key)
        return {model.minimumWheelDiameter,model.maximumWheelDiameter};
    return {0,0};
}

unsigned NativeCarPartResolver::AttachmentLevel(int partIndex) const {
    if(partIndex<0) return 0;
    auto index=std::size_t(partIndex);
    for(const auto& table:tables_) {
        if(index<table.size()) return table[index].attachmentLevel;
        index-=table.size();
    }
    return 0;
}
bool NativeCarPartResolver::Contains(int partIndex) const {
    if(partIndex<0)return false;
    auto index=std::size_t(partIndex);
    for(const auto& table:tables_){
        if(index<table.size())return true;
        index-=table.size();
    }
    return false;
}
unsigned NativeCarPartResolver::Category(int partIndex) const {
    if(partIndex<0)return 0;
    auto index=std::size_t(partIndex);
    for(const auto& table:tables_) {
        if(index<table.size())return table[index].category;
        index-=table.size();
    }
    return 0;
}
std::string_view NativeCarPartResolver::PartName(int partIndex) const {
    if(partIndex<0)return {};
    auto index=std::size_t(partIndex);
    for(std::size_t table=0;table<tables_.size();++table) {
        if(index>=tables_[table].size()){index-=tables_[table].size();continue;}
        // RowAt739850 indexes the shared string block by this unsigned word.
        const auto offset=std::size_t(tables_[table][index].name)*4;
        const auto& strings=tags_[table].strings;
        if(offset>=strings.size())return {};
        return Text(Bytes(strings).subspan(offset));
    }
    return {};
}

std::uint32_t NativeCarPartResolver::TaggedValue(int partIndex,std::uint32_t tag) const {
    if(partIndex<0) return 0;
    auto index=std::size_t(partIndex);
    for(std::size_t table=0;table<tables_.size();++table) {
        if(index>=tables_[table].size()) {index-=tables_[table].size();continue;}
        const auto start=tables_[table][index].tags;
        const auto& tags=tags_[table];
        if(start==0xffffu || start>=tags.lists.size()) return 0;
        const auto count=tags.lists[start];
        if(count>tags.lists.size()-start-1) return 0;
        for(unsigned n=0;n<count;++n) {
            const auto field=tags.lists[start+1+n];
            if(field<tags.values.size() && tags.values[field].first==tag)
                return tags.values[field].second;
        }
        return 0;
    }
    return 0;
}
bool NativeCarPartResolver::HasTaggedValue(int partIndex,std::uint32_t tag) const {
    if(partIndex<0)return false;
    auto index=std::size_t(partIndex);
    for(std::size_t table=0;table<tables_.size();++table) {
        if(index>=tables_[table].size()){index-=tables_[table].size();continue;}
        const auto start=tables_[table][index].tags;
        const auto& tags=tags_[table];
        if(start==0xffffu || start>=tags.lists.size())return false;
        const auto count=tags.lists[start];
        if(count>tags.lists.size()-start-1)return false;
        for(unsigned n=0;n<count;++n) {
            const auto field=tags.lists[start+1+n];
            if(field<tags.values.size() && tags.values[field].first==tag)return true;
        }
        return false;
    }
    return false;
}
std::string_view NativeCarPartResolver::TaggedText(int partIndex,std::uint32_t tag) const {
    if(partIndex<0) return {};
    const auto word=TaggedValue(partIndex,tag);
    auto index=std::size_t(partIndex);
    for(std::size_t table=0;table<tables_.size();++table) {
        if(index>=tables_[table].size()) {index-=tables_[table].size();continue;}
        const auto& strings=tags_[table].strings;
        if(word>strings.size()/4 || std::size_t(word)*4>=strings.size()) return {};
        return Text(Bytes(strings).subspan(std::size_t(word)*4));
    }
    return {};
}

std::uint32_t NativeCarPartResolver::ModelKey(int partIndex,unsigned row,unsigned column) const {
    if(partIndex<0) return 0;
    auto index=std::size_t(partIndex);
    for(std::size_t table=0;table<tables_.size();++table) {
        if(index>=tables_[table].size()) {index-=tables_[table].size();continue;}
        const auto& part=tables_[table][index];
        const auto& tags=tags_[table];
        if(part.descriptor==0xffffu || part.descriptor>=tags.descriptors.size()/24) return 0;
        const auto descriptor=std::size_t(part.descriptor)*24;
        // Original arithmetic addresses adjacent descriptor rows as well.
        const std::uint32_t cellOffset=4u+(column+row*5u)*4u;
        const auto cell=descriptor+cellOffset;
        if(cell>tags.descriptors.size() || tags.descriptors.size()-cell<4) return 0;
        const auto raw=Word(tags.descriptors.data()+cell);
        if(raw==0xffffffffu) return 0;
        if(tags.descriptors[descriptor]==0) return raw;
        auto stringAt=[&](unsigned slot)->std::string_view {
            if(slot>=tags.strings.size()/4) return {};
            return Text(Bytes(tags.strings).subspan(std::size_t(slot)*4));
        };
        auto feed=[](std::uint32_t seed,std::string_view text) {
            for(unsigned char c:text) seed=seed*33u+c;
            return seed;
        };
        std::uint32_t seed=0xffffffffu;
        if(part.seedKind==1) {
            if(part.type>=tags.modelTypes.size()) return 0;
            seed=tags.modelTypes[part.type];
        } else if(part.seedKind!=0) seed=TaggedValue(partIndex,0xebb03e66u);
        const auto prefix=unsigned(tags.descriptors[descriptor+2]) |
                          (unsigned(tags.descriptors[descriptor+3])<<8);
        if(prefix!=0xffffu) {
            if(prefix>=tags.strings.size()/4) return 0;
            seed=feed(seed,stringAt(prefix));
        }
        if(raw>=tags.strings.size()/4) return 0;
        seed=feed(seed,stringAt(raw));
        seed=seed*33u+'_';
        const auto suffix=std::uint8_t(column+0x41u);
        return suffix?seed*33u+suffix:seed;
    }
    return 0;
}
}
