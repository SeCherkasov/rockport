#include "game/frontend/messages/native_sms_mailbox.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/render/resources/texture_archive.h"
#include "game/hash/md5.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <cstring>
#include <cstdio>
namespace nfs::frontend::native {
namespace {
constexpr unsigned Sms=0x401f,Sequence=Sms+600,Notice=120;
unsigned Hash(std::string_view s){return NativePackageRegistry::NameHash(s);}
unsigned Word(std::span<const std::uint8_t> p,std::size_t at){unsigned n;std::memcpy(&n,p.data()+at,4);return n;}
void Put(std::span<std::uint8_t> p,std::size_t at,unsigned n){std::memcpy(p.data()+at,&n,4);}
std::size_t Align(std::size_t n){return(n+15)&~std::size_t(15);}
bool Career(unsigned kind){const unsigned index=kind-110;return index>=28||(index>=2&&index<=9)||index==21;}
unsigned Formatted(const char* format,unsigned n){char s[64];std::snprintf(s,sizeof s,format,n);return Hash(s);}
void Visible(NativePackage&p,unsigned key,bool show){if(auto*o=p.FindHash(key)){const auto visit=[&](auto&&self,NativeObject&n)->void{n.flags=(n.flags&~1u)|(show?0u:1u)|0x02400000u;for(auto i:n.children)self(self,p.Objects()[i]);};visit(visit,*o);}}
bool Queue(std::span<const std::uint8_t> p,std::size_t& at,unsigned& count,std::string&error){
    if(p.size()!=NativeProfileImage::SerializedBytes){error="SMS delivery requires a complete career profile";return false;}
    attrib::GameplaySavedHeader h;std::memcpy(&h,p.data()+0x10,sizeof h);
    if(h.magic!=0x656d6147u||h.version!=8){error="unsupported SMS gameplay block";return false;}
    at=0x10+sizeof h;const auto advance=[&](std::uint64_t n){n=(n+15)&~std::uint64_t(15);if(at>0x4010||n>0x4010-at)return false;at+=std::size_t(n);return true;};
    for(unsigned i=0;i<h.states;++i){if(at>0x4008||!advance(std::uint64_t(Word(p,at+4))+8)){error="invalid SMS gameplay state";return false;}}
    for(auto n:{h.timers*32ull,h.milestoneInfo*16ull,h.milestones*20ull,h.speedTraps*20ull,(h.counterBits+7ull)/8,h.binBytes*1ull})if(!advance(n)){error="invalid SMS gameplay sections";return false;}
    count=h.words;if(count>(0x4010-at)/4||Align(at+std::size_t(count)*4)>0x4010-20){error="invalid saved SMS queue";return false;}return true;
}
bool SignGameplay(std::vector<std::uint8_t>&p){hash::Md5 h{};h.state[0]=0x67452301u;h.state[1]=0xefcdab89u;h.state[2]=0x98badcfeu;h.state[3]=0x10325476u;hash::Md5Update(&h,reinterpret_cast<const char*>(p.data()+0x20),0x3ff0);const auto*d=hash::Md5Digest(&h);if(!d)return false;std::copy_n(d,16,p.begin()+0x10);return true;}
}
void NativeSmsMailbox::Label(NativePackage&p,unsigned key,unsigned language,std::u16string_view value){if(auto*o=p.FindHash(key)){o->textHash=language;o->text=value;o->flags=(o->flags&~2u)|0x00400000u;}}
void NativeSmsMailbox::Start(NativePackage&p,FrontendEvents&e){e.Clear();e.Dispatch(p,{Hash("INITIALIZE_SCREEN")});}
bool NativeSmsMailbox::Open(NativePackageRegistry&packages,NativeTextResources&text,const render::TextureArchive&textures,std::string&error){
    const auto*box=packages.Materialize("SMS_Mailboxes.fng",error);if(!box)return false;
    const auto*reader=packages.Materialize("SMS_Message.fng",error);if(!reader)return false;
    for(const auto*p:{box,reader})for(const auto&o:p->Objects())if(o.kind==2){const auto*f=text.FindFont(o.resourceHash);if(!f||!textures.Find(f->textureKey)){error="SMS font or texture is not resident";return false;}}
    for(auto format:{"SMS_MESSAGE_%d","SMS_MESSAGE_%d_FROM","SMS_MESSAGE_%d_SUBJECT"})if(!text.LookupExact(Formatted(format,records_[selected_][0]))){error="impound SMS localization is missing";return false;}
    mailboxSource_=box;messageSource_=reader;text_=&text;mailbox_=*box;message_=*reader;
    career_=Career(records_[selected_][0]);first_=line_=0;reader_=false;active_=true;readPending_.clear();
    Start(mailbox_,mailboxEvents_);PublishMailbox();Drain();return true;
}
bool NativeSmsMailbox::Pump(std::span<const std::uint8_t>profile,bool canDeliver,NativePackageRegistry&packages,
        NativeTextResources&text,const render::TextureArchive&textures,std::vector<std::uint8_t>&updated,std::string&error){
    updated.clear();
    if(!readPending_.empty()){auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());for(unsigned i:readPending_)next[Sms+i*4+1]=records_[i][1];if(!NativeProfileImage::Sign(next)){error="cannot sign read SMS";return false;}updated=std::move(next);readPending_.clear();}
    if(active_||!canDeliver)return true;
    if(profile.size()==NativeProfileImage::SerializedBytes&&!Word(profile,0x10+offsetof(attrib::GameplaySavedHeader,words)))return true;
    std::size_t at;unsigned count;if(!Queue(profile,at,count,error))return false;
    // This ingress owns expiry78. Preserve any other pending batch for its
    // dispatcher, rather than silently consume unsupported phone/audio events.
    if(count!=1||Word(profile,at)!=Notice)return true;
    for(unsigned i=0;i<150;++i)std::copy_n(profile.data()+Sms+i*4,4,records_[i].begin());
    selected_=Notice;
    if(!Open(packages,text,textures,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const auto tail=Align(at+4);const auto primary=Word(profile,tail),secondary=Word(profile,tail+16);
    const unsigned sequence=(unsigned(profile[Sequence])|unsigned(profile[Sequence+1])<<8)+1;
    next[Sms+Notice*4+1]=2;next[Sms+Notice*4+2]=sequence;next[Sms+Notice*4+3]=sequence>>8;
    next[Sequence]=sequence;next[Sequence+1]=sequence>>8;
    Put(next,0x10+offsetof(attrib::GameplaySavedHeader,words),0);Put(next,at,primary);Put(next,at+16,secondary);
    records_[Notice][1]=2;records_[Notice][2]=sequence;records_[Notice][3]=sequence>>8;
    if(!SignGameplay(next)||!NativeProfileImage::Sign(next)){active_=false;error="cannot sign delivered impound SMS";return false;}
    updated=std::move(next);PublishMailbox();return true;
}
bool NativeSmsMailbox::OpenExistingMessage(std::span<const std::uint8_t> profile,unsigned id,
        NativePackageRegistry& packages,NativeTextResources& text,const render::TextureArchive& textures,
        std::vector<std::uint8_t>& updated,std::string& error){
    updated.clear();
    if(profile.size()!=NativeProfileImage::SerializedBytes||id>=records_.size()||profile[Sms+id*4]==255){
        error="CellCall references an absent saved SMS";return false;
    }
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    // ECellCall62B180 sets status2; it never appends the pending queue or
    // increments the mailbox sequence. Preserve pending reader writes too.
    for(unsigned i:readPending_)next[Sms+i*4+1]=records_[i][1];
    next[Sms+id*4+1]=2;
    if(!NativeProfileImage::Sign(next)){error="cannot sign CellCall SMS";return false;}
    if(!active_){
        const auto saved=records_;const auto selected=selected_;
        for(unsigned i=0;i<records_.size();++i)std::copy_n(next.data()+Sms+i*4,4,records_[i].begin());
        selected_=id;
        if(!Open(packages,text,textures,error)){records_=saved;selected_=selected;return false;}
    }else records_[id][1]=2;
    readPending_.clear();updated=std::move(next);return true;
}

std::vector<unsigned> NativeSmsMailbox::Rows()const{std::vector<unsigned> rows;for(unsigned i=150;i-->0;)if(records_[i][0]!=255&&(records_[i][1]&6)&&Career(records_[i][0])==career_)rows.push_back(i);std::stable_sort(rows.begin(),rows.end(),[&](unsigned a,unsigned b){return(unsigned(records_[a][2])|unsigned(records_[a][3])<<8)>(unsigned(records_[b][2])|unsigned(records_[b][3])<<8);});return rows;}
void NativeSmsMailbox::PublishMailbox(){
    const auto rows=Rows();const auto current=std::find(rows.begin(),rows.end(),selected_);const auto index=std::size_t(current-rows.begin());if(index<first_)first_=index;if(index>=first_+6)first_=index-5;
    for(unsigned i=0;i<6;++i){const auto n=first_+i;const bool show=n<rows.size();Visible(mailbox_,Formatted("MESSAGE_GROUP_%d",i+1),show);if(!show)continue;const auto id=rows[n];Label(mailbox_,Formatted("MESSAGE_TEXT_%d",i+1),Formatted("SMS_MESSAGE_%d_SUBJECT",records_[id][0]));Visible(mailbox_,Formatted("NEW_MESSAGE_ICON_%d",i+1),(records_[id][1]&2)!=0);if(auto*o=mailbox_.FindHash(Formatted("MESSAGE_GROUP_%d",i+1)))o->SelectScript(id==selected_?0x249db7b7u:0x7ab5521au);}
    bool careerUnread=false,otherUnread=false;
    for(const auto& record:records_)if(record[0]!=255&&(record[1]&2))(Career(record[0])?careerUnread:otherUnread)=true;
    for(auto[key,script]:{std::pair{0x19161cccu,career_?(careerUnread?0x249db7b7u:0x0016a259u):(careerUnread?0x001ca7c0u:0x0016a259u)},
                         std::pair{0x0d6fd6f9u,career_?(otherUnread?0x001ca7c0u:0x0016a259u):(otherUnread?0x249db7b7u:0x0016a259u)},
                         std::pair{0x4a2eebc8u,career_?0x001b20c2u:0x001b20c3u},
                         std::pair{0x8a6ad1c1u,career_?0x249db7b7u:0x7ab5521au},
                         std::pair{0x8f2fad70u,career_?0x7ab5521au:0x249db7b7u}})
        if(auto*o=mailbox_.FindHash(key))o->SelectScript(script);
}
void NativeSmsMailbox::OpenReader(){
    message_=*messageSource_;reader_=true;line_=0;lines_.clear();
    const auto id=records_[selected_][0];Label(message_,0xfeced617u,Formatted("SMS_MESSAGE_%d_FROM",id));Label(message_,0x2c167533u,Formatted("SMS_MESSAGE_%d_SUBJECT",id));
    const auto*source=text_->LookupExact(Formatted("SMS_MESSAGE_%d",id));std::vector<unsigned short> wide(std::strlen(source)+1);text_->Widen(source,wide);const std::u16string text(wide.begin(),std::find(wide.begin(),wide.end(),0));
    const auto*object=message_.FindHash(Formatted("MESSAGE_TEXT_%d",1));const auto*font=text_->FindFont(object->resourceHash);
    for(std::size_t begin=0;begin<text.size();){std::size_t end=begin,space=begin;float width=0;unsigned previous=0;
        while(end<text.size()&&text[end]!=u'\n'&&text[end]!=u'^'){const auto ch=text[end];width=math::WithPrecision([&]<class Real>{return float(Real(width)+font->font.CharacterWidth(ch,previous,0));});++end;if(ch==u' ')space=end;previous=end<text.size()?text[end]:0;if(!(width<float(object->width-16)))break;}
        if(end<text.size()&&text[end]!=u'\n'&&text[end]!=u'^'&&space>begin)end=space;
        if(end==begin){lines_.emplace_back();++begin;continue;}lines_.push_back(text.substr(begin,end-begin));begin=end;if(begin<text.size()&&(text[begin]==u'\n'||text[begin]==u'^'))++begin;
    }
    if(!Career(id)){Visible(message_,0x2a631207u,false);Visible(message_,0x914614e5u,false);}
    Start(message_,messageEvents_);PublishReader();
}
void NativeSmsMailbox::PublishReader(){for(unsigned i=0;i<10;++i)Label(message_,Formatted("MESSAGE_TEXT_%d",i+1),0xffffffffu,line_+i<lines_.size()?lines_[line_+i]:u"");}
void NativeSmsMailbox::Drain(){
    for(const auto&e:mailboxEvents_.TakeNotifications()){
        if(e.message==0x35f8620bu&&!reader_)OpenReader();
        if(e.message==0xe1fde1d1u&&!reader_)active_=false;
    }
    for(const auto&e:messageEvents_.TakeNotifications()){
        if(e.message==0x35f8620bu&&records_[selected_][1]!=4){records_[selected_][1]=4;readPending_.push_back(selected_);}
        if(e.message==0xe1fde1d1u){reader_=false;PublishMailbox();}
    }
    mailboxEvents_.TakePackageRequests();messageEvents_.TakePackageRequests();
}
void NativeSmsMailbox::Advance(std::int32_t ticks){if(!active_)return;mailboxEvents_.Advance(mailbox_,ticks);if(reader_)messageEvents_.Advance(message_,ticks);Drain();if(reader_)PublishReader();else PublishMailbox();}
void NativeSmsMailbox::Input(MainMenuEvent e){if(!active_)return;
    if(reader_){if(e.message==0x911c0a4bu||e.message==0x72619778u){if(e.message==0x911c0a4bu){if(line_)--line_;}else if(line_+10<lines_.size())++line_;PublishReader();return;}
        if(e.message==0x5073ef13u||e.message==0xd9feec59u){if(e.message==0x5073ef13u){if(line_)--line_;}else if(line_+10<lines_.size())++line_;PublishReader();return;}
        messageEvents_.DispatchInput(message_,e);
    }else if(e.message==0x0c407210u){if(!Rows().empty())OpenReader();}
    else if(e.message==0x9120409eu||e.message==0xb5971bf1u){career_=!career_;const auto rows=Rows();if(!rows.empty())selected_=rows.front();first_=0;PublishMailbox();}
    else if(e.message==0x5073ef13u||e.message==0xd9feec59u||e.message==0x911c0a4bu||e.message==0x72619778u){auto rows=Rows();auto i=std::find(rows.begin(),rows.end(),selected_);if(!rows.empty()){const auto n=i==rows.end()?0:unsigned(i-rows.begin());selected_=rows[(n+((e.message==0xd9feec59u||e.message==0x72619778u)?1:unsigned(rows.size()-1)))%rows.size()];PublishMailbox();}}
    else mailboxEvents_.DispatchInput(mailbox_,e);Drain();
}
std::uint32_t NativeSmsMailbox::ButtonGuid(std::uint32_t hit)const{constexpr unsigned controls[]{0x47ff4e7cu};return NativeButtonGuid(reader_?message_:mailbox_,hit,controls);}
}
