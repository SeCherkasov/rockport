#include "game/frontend/screens/native_pursuit_rewards.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/career/milestone_icons.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/memory/formatting/game_format.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"

#include <algorithm>
#include <bit>
#include <cstdio>

namespace nfs::frontend::native {
namespace {
constexpr unsigned kShow = 0x5079c8f8u;
constexpr unsigned kHide = 0x0016a259u;
constexpr unsigned kLeave = 0x033113acu;
constexpr unsigned kAccept = 0x0c407210u;
constexpr unsigned kContinue = 0x406415e3u;
constexpr unsigned kChangePage = 0xc519bfc3u;
constexpr unsigned kTickerIcon = 0x14564fb9u;
constexpr unsigned kRewardsContinue = 0x545570c6u;
constexpr unsigned kSummaryContinue = 0x47ff4e7cu;
constexpr unsigned kSummaryChangePage = 0x73dcb662u;

unsigned Hash(std::string_view name) {
    return NativePackageRegistry::NameHash(name);
}

void SelectScript(NativePackage& package, unsigned hash, unsigned script) {
    if (auto* object = package.FindHash(hash)) {
        object->SelectScript(script);
    }
}

void SetLanguage(NativePackage& package, unsigned hash, unsigned key) {
    auto* root = package.FindHash(hash);
    if (!root) return;
    // RefreshContent (0x5A7910) addresses the title group. Its label
    // descendants draw the localized heading and button prompt.
    const auto visit = [&](auto&& self, NativeObject& object) -> void {
        if (object.kind == 2) {
            object.text.clear();
            object.textHash = key;
            object.flags = (object.flags & ~2u) | 0x00400000u;
        }
        for (auto child : object.children) self(self, package.Objects()[child]);
    };
    visit(visit, *root);
}

unsigned PositionScript(unsigned name, bool milestone) {
    // SetPositionName56A670 selects the authored position for each icon.
    switch (name) {
    case 0xa61cac24u: return Hash("POS2");
    case 0x850a64bcu: return Hash("POS6");
    case 0xcdf36fc2u: return Hash("POS5");
    case 0xeb45f99du: return Hash("POS4");
    case 0xfd989a3au: return Hash("POS3");
    case 0x2377e50du: return Hash("POS1");
    case 0x033fa23au: return Hash(milestone ? "POS7" : "POS0");
    case 0x4fc942cau: return Hash("POS00");
    case 0x5392e4fdu: return Hash("POS8");
    default: return 0;
    }
}

std::string Format(const char* format, const memory::GameFormatArgument* words) {
    char result[512];
    memory::GameFormatArguments arguments(words);
    memory::GameFormatSink sink{result, sizeof result - 1, 0, {}, 0};
    memory::FormatGameText(sink, format, arguments,
        memory::GameFormattingEnvironment([](const void* pointer) {
            return pointer != nullptr;
        }));
    return result;
}

std::string NamedAmount(const NativeTextResources& text, unsigned label, float value) {
    const memory::GameFormatArgument words[]{
        memory::GameFormatArgument::Pointer(text.Lookup(label)),
        memory::GameFormatArgument::Number(value)
    };
    // PublishScoreDelta57D750 uses the game's grouped floating formatter.
    return Format("%s: %$0.0f", words);
}

std::string Counter(unsigned bits) {
    // MakeCounterRow5A2610 converts the signed DWORD to binary32, then
    // Construct58E210 clamps at zero. ShowRecord5A1C90 truncates to %$d.
    const float value = std::max(float(std::bit_cast<int>(bits)), 0.f);
    const int whole = math::IntegerConversion::ToInt32(math::Calculation(value));
    const memory::GameFormatArgument words[]{
        memory::GameFormatArgument::Word(std::bit_cast<unsigned>(whole))
    };
    return Format("%$d", words);
}

std::string Elapsed(float seconds, unsigned flags) {
    int ticks = math::WithPrecision([&]<class Real>() {
        const auto scaled = math::RoundCalculation<Real>(Real(seconds) * Real(4000));
        return math::IntegerConversion::ToInt32(
            math::RoundCalculation<Real>(scaled + Real(.5f)));
    });
    char result[32];
    FormatElapsedTimeText(ticks, result, flags);
    return result;
}
} // namespace

void SetArrestTicker(NativePackage& package, const NativeTextResources& text,
                    const ai::NativePursuitSnapshot& pursuit) {
    // PursuitSummaryScreen::Construct58D340 installs the localized crawl
    // before the overlay's authored 9600-tick animation begins.
    auto* label = package.FindHash(0xf1ed545au);
    if (!label) return;
    const auto time = Elapsed(pursuit.duration, 0);
    const auto count = memory::GameFormatArgument::Word(std::popcount(pursuit.infractions));
    const auto duration = memory::GameFormatArgument::Pointer(time.c_str());
    const auto cost = pursuit.CostToState();
    const memory::GameFormatArgument basic[]{duration, count};
    const memory::GameFormatArgument damage[]{duration, memory::GameFormatArgument::Word(cost), count};
    const auto caption = cost > 10000 ? Format(text.Lookup(0x626ac046u), damage)
                                      : Format(text.Lookup(0x626ac043u), basic);
    std::vector<unsigned short> wide(caption.size() + 1);
    text.Widen(caption.c_str(), wide);
    label->text.assign(wide.begin(), std::find(wide.begin(), wide.end(), 0));
    label->textHash = 0xffffffffu;
    label->flags = (label->flags & ~2u) | 0x00400000u;
}

void NativePursuitRewards::Label(NativePackage& package, unsigned hash,
                                std::string_view text) {
    std::vector<unsigned short> buffer(text.size() + 1);
    text_->Widen(std::string(text).c_str(), buffer);
    auto* root = package.FindHash(hash);
    if (!root) {
        return;
    }
    const auto visit = [&](auto&& self, NativeObject& object) -> void {
        if (object.kind == 2) {
            object.text.assign(buffer.begin(), std::find(buffer.begin(), buffer.end(), 0));
            object.textHash = 0xffffffffu;
            object.flags = (object.flags & ~2u) | 0x00400000u;
        }
        for (auto child : object.children) {
            self(self, package.Objects()[child]);
        }
    };
    visit(visit, *root);
}

std::string NativePursuitRewards::Title(const race::native::NativeCareerMilestone& row) const {
    char name[80];
    std::snprintf(name, sizeof name, "BLACKLIST_PURSUIT_MILESTONES_%02d_SHORT",
                  row.localization);
    const char* title = text_->LookupExact(Hash(name));
    return title ? title : text_->Lookup(0x9bb9ccc3u);
}

std::string NativePursuitRewards::Value(unsigned name, float value) const {
    if (name == 0x033fa23au || name == 0x5392e4fdu) {
        // Closed milestone descriptions use elapsed-time flags 4 (599740).
        return Elapsed(value, 4);
    }
    const memory::GameFormatArgument words[]{memory::GameFormatArgument::Number(value)};
    return Format("%$0.0f", words);
}

bool NativePursuitRewards::Open(NativePackageRegistry& registry, NativeTextResources& text,
        const ai::NativePursuitSnapshot& pursuit,
        std::span<const race::native::NativeCareerMilestone> awarded,
        std::span<const race::native::NativeCareerMilestone> milestones,
        std::string& error,const NativePursuitChallengeReward* challenge,bool epic) {
    // basicrace's final NISComplete calls ShowPursuit(true) after EBail,
    // independently of the ordinary evasion outcome and its career awards.
    if (!epic&&(!pursuit.resultReady || pursuit.phase != ai::NativePursuitPhase::Evaded)) {
        error = "pursuit rewards require a saved evasion";
        return false;
    }
    const auto* rewards = registry.Materialize("PostRace_MilestoneRewards.fng", error);
    if (!rewards) {
        return false;
    }
    const auto* summary = registry.Materialize("PostRace_Pursuit.fng", error);
    if (!summary) {
        return false;
    }
    rewards_ = *rewards;
    summaryPackage_ = *summary;
    text_ = &text;
    pursuit_ = pursuit;
    challenge_=challenge?std::optional(*challenge):std::nullopt;
    awarded_.assign(awarded.begin(), awarded.end());
    milestones_.assign(milestones.begin(), milestones.end());
    ticker_ = -1;
    total_ = 0;
    positionScript_ = 0;
    page_ = 0;
    first_ = 0;
    summary_ = false;
    initialized_ = false;
    finished_ = false;
    accepting_ = false;
    active_ = true;
    // 58E490 constructs a fresh ticker; the FNG's entry posts 35F8620B.
    events_.Clear();
    events_.Dispatch(rewards_, {Hash("INITIALIZE_SCREEN")});
    Notify();
    return true;
}
std::string NativePursuitRewards::ChallengeTitle() const {
    char name[80];std::snprintf(name,sizeof name,"CHALLENGE_SERIES_DESC_%02u_HEADER",challenge_->ordinal);
    return text_->Lookup(Hash(name));
}
std::string NativePursuitRewards::ChallengeValue() const {
    // SetupMilestones5A23xx / AdvancePursuitTicker5A29B0 use the actual
    // GMilestone best and the authored RecordScalar, including this >= test.
    const auto& goal=*challenge_;
    if(goal.value>=goal.target)return Value(goal.name,goal.target);
    return Value(goal.name,std::min(goal.value,goal.target))+"/"+Value(goal.name,goal.target);
}

void NativePursuitRewards::Publish(unsigned name, unsigned amount,
                                   std::string_view caption, bool milestone) {
    // PublishScoreDelta57D750 stores the binary32 running sum before formatting.
    total_ = float(math::Calculation(total_) + float(amount));
    positionScript_ = PositionScript(name, milestone);
    Label(rewards_, 0xe526d0d2u, caption);
    Label(rewards_, 0xe1045a4fu, NamedAmount(*text_, 0x29b1b96au, float(amount)));
    rewards_.SetTreeVisible(0xe1045a4fu, amount != 0);
    Label(rewards_, 0x324f7792u, NamedAmount(*text_, 0x5ccf949au, total_));
    if (auto* icon = rewards_.FindHash(kTickerIcon)) {
        icon->resourceHash = MilestoneIconHash(name, milestone);
    }
    SelectScript(rewards_, kTickerIcon, kShow);
}

void NativePursuitRewards::NextTicker() {
    if (finished_) {
        return;
    }
    if(challenge_) {
        if(++ticker_>=1)FinishTicker();
        else Publish(challenge_->name,challenge_->bounty,ChallengeTitle()+": "+ChallengeValue(),true);
        return;
    }
    if (++ticker_ >= int(awarded_.size())) {
        FinishTicker();
        return;
    }
    const auto& row = awarded_[unsigned(ticker_)];
    // AdvanceMilestoneTicker5A28E0: title plus closed threshold description.
    Publish(row.nameHash, row.bounty,
            Title(row) + ": " + Value(row.nameHash, row.threshold), true);
}

void NativePursuitRewards::FinishTicker() {
    finished_ = true;
    SelectScript(rewards_, kTickerIcon, kHide);
    SelectScript(rewards_, 0xe526d0d2u, kLeave);
    SelectScript(rewards_, 0xe1045a4fu, kLeave);
    SelectScript(rewards_, 0x962b9c62u, Hash("POS2"));
    SelectScript(rewards_, 0xec85c7e4u, Hash("POS2"));
    if (auto* button = rewards_.FindHash(kRewardsContinue)) {
        events_.SelectAttached(rewards_, button->guid);
    }
}

void NativePursuitRewards::ShowSummary() {
    // HandleMessage5A7D20(406415E3) opens EShowResults642140(which=1).
    summary_ = true;
    accepting_ = false;
    page_ = 0;
    first_ = 0;
    events_.Clear();
    events_.Dispatch(summaryPackage_, {Hash("INITIALIZE_SCREEN")});
    SummaryPage();
    if (auto* button = summaryPackage_.FindHash(kSummaryContinue)) {
        events_.SelectAttached(summaryPackage_, button->guid);
    }
}

void NativePursuitRewards::SummaryPage() {
    struct Row {
        std::string title;
        std::string value;
        unsigned mark = 0;
    };
    std::vector<Row> rows;
    auto& package = summaryPackage_;
    const unsigned headings[]{0xfea872d4u, 0xfb415e78u, 0x578b767bu};
    const unsigned tips[]{0xaeaeb62fu, 0x74413352u, 0x7448870bu};
    SetLanguage(package, 0x2d691760u, headings[page_]);
    SetLanguage(package, 0xc6be1c1fu, tips[page_]);
    if(challenge_ && page_==1)SetLanguage(package,0xc6be1c1fu,0x9145a5f2u);
    if(challenge_ && page_==2)SetLanguage(package,0x2d691760u,0x334fa7fbu);
    if (page_ == 0) {
        const unsigned keys[]{
            0x4d64888du, 0xa999f6e2u, 0x23f6e732u, 0x0291c816u,
            0x29daba15u, 0xd9bb7d2du, 0xb7dfff96u
        };
        const unsigned values[]{
            0, pursuit_.copsDamaged, pursuit_.copsDestroyed, 0, 0,
            pursuit_.CostToState(), unsigned(std::popcount(pursuit_.infractions))
        };
        for (unsigned i = 0; i < 7; ++i) {
            // ShowRecord5A1C90 uses flags 0 for the duration datum.
            const auto value = i ? Counter(values[i]) : Elapsed(pursuit_.duration, 0);
            rows.push_back({text_->Lookup(keys[i]), value});
        }
    } else if (page_ == 1) {
        const unsigned masks[]{2, 1, 4, 8, 16, 32, 64, 128};
        const unsigned keys[]{
            0x4b0ff103u, 0x8ec1a6ecu, 0x370f331du, 0x8462a784u,
            0xdff254bau, 0x7dbd5b34u, 0x2b1de2a9u, 0xb0ef5c12u
        };
        for (unsigned i = 0; i < 8; ++i) {
            rows.push_back({text_->Lookup(keys[i]), "",
                            (pursuit_.infractions & masks[i]) ? 1u : 3u});
        }
    } else if(challenge_) {
        rows.push_back({ChallengeTitle(),ChallengeValue(),challenge_->value>=challenge_->target?1u:3u});
    } else {
        for (const auto& row : milestones_) {
            if (row.speedTrap) {
                continue;
            }
            // SetupMilestones5A23xx maps phases 3/4 to mark states 1/2.
            // Both completed states show only the authored threshold.
            const bool closed = row.phase == 3 || row.phase == 4;
            const float value = (row.flags & 2u) ? row.reached : row.value;
            auto description = Value(row.nameHash, row.threshold);
            if (!closed) {
                description = Value(row.nameHash, std::min(value, row.threshold)) + "/" + description;
            }
            const unsigned mark = row.phase == 3 ? 1u : row.phase == 4 ? 2u : 3u;
            rows.push_back({Title(row), std::move(description), mark});
        }
    }
    first_ = std::min(first_, rows.size() > 9 ? unsigned(rows.size() - 9) : 0u);
    for (unsigned i = 0; i < 9; ++i) {
        const unsigned index = first_ + i;
        const auto number = std::to_string(i + 1);
        package.SetTreeVisible(Hash("LINE" + number + "_GROUP"), index < rows.size());
        if (index >= rows.size()) {
            continue;
        }
        const auto& row = rows[index];
        Label(package, Hash("COLUMN1_DATA" + number), row.title);
        Label(package, Hash("COLUMN2_DATA" + number), row.value);
        const unsigned check = Hash("CHECK" + number);
        const unsigned empty = Hash("EMPTY" + number);
        package.SetTreeVisible(check, row.mark == 1 || row.mark == 2);
        package.SetTreeVisible(empty, row.mark == 3);
        SelectScript(package, check,
                     row.mark == 1 ? 0x001ca7c0u : row.mark == 2 ? 0x00163c76u : kHide);
        SelectScript(package, empty, row.mark == 3 ? 0x001ca7c0u : kHide);
    }
}

unsigned NativePursuitRewards::ButtonGuid(unsigned hit) const {
    if (!active_) {
        return 0;
    }
    if (summary_) {
        constexpr unsigned buttons[]{kSummaryContinue, kSummaryChangePage};
        return NativeButtonGuid(summaryPackage_, hit, buttons);
    }
    constexpr unsigned buttons[]{kRewardsContinue};
    return NativeButtonGuid(rewards_, hit, buttons);
}

void NativePursuitRewards::Input(MainMenuEvent event) {
    if (!active_ || accepting_) {
        return;
    }
    if (!summary_) {
        // 5A7D20 lets Select skip a completed SHOW into the stored POS script.
        if (!finished_ && (event.message == 0xc98356bau || event.message == kAccept)) {
            auto* icon = rewards_.FindHash(kTickerIcon);
            if (icon && icon->currentScriptHash == kShow) {
                const auto show = std::find_if(icon->scripts.begin(), icon->scripts.end(),
                    [](const auto& script) { return script.hash == kShow; });
                if (show != icon->scripts.end() && icon->scriptTime > int(show->length) && positionScript_) {
                    icon->SelectScript(positionScript_);
                }
            }
            return;
        }
    } else if (event.message == kChangePage) {
        page_ = (page_ + 1) % 3;
        first_ = 0;
        SummaryPage();
        return;
    }
    if (summary_ && (event.message == 0x911c0a4bu || event.message == 0x72619778u)) {
        if (event.message == 0x911c0a4bu && first_) {
            --first_;
        } else if (event.message == 0x72619778u) {
            ++first_;
        }
        SummaryPage();
        return;
    }
    if (event.message == kAccept || event.message == 0x7eabca56u) {
        if (summary_ && event.first) {
            const auto guid = ButtonGuid(unsigned(event.first));
            const auto* object = summaryPackage_.FindGuid(guid);
            if (object && object->hash == kSummaryChangePage) {
                page_ = (page_ + 1) % 3;
                first_ = 0;
                SummaryPage();
                return;
            }
        }
        accepting_ = true;
        SelectScript(*Package(), summary_ ? kSummaryContinue : kRewardsContinue, 0xde6eff34u);
        return;
    }
    events_.DispatchInput(*Package(), event);
    Notify();
}

void NativePursuitRewards::Handle(MainMenuEvent event) {
    if (summary_) {
        if (event.message == kContinue) {
            active_ = false;
            accepting_ = false;
        } else if (event.message == kChangePage) {
            page_ = (page_ + 1) % 3;
            first_ = 0;
            SummaryPage();
        }
        return;
    }
    if (event.message == 0x35f8620bu && !initialized_) {
        initialized_ = true;
        Publish(0x033fa23au, pursuit_.bounty, text_->Lookup(0x4d64888du), false);
    } else if (event.message == 0x0d3c3de7u) {
        NextTicker();
    } else if (event.message == kContinue && finished_) {
        ShowSummary();
    }
}

void NativePursuitRewards::Notify() {
    for (const auto event : events_.TakeNotifications()) {
        Handle(event);
    }
}

void NativePursuitRewards::Advance(std::int32_t milliseconds) {
    if (!active_) {
        return;
    }
    events_.Advance(*Package(), milliseconds);
    Notify();
}
} // namespace nfs::frontend::native
