// Cheats and Debug pages (not in the game), two pause top entries. dev_menu.cpp draws them as the game's text lists;
// this file says what each row shows and what A does, in terms of the game's own state:
//   Cheats > General  Infinite HP / Infinite SP (any lowering of the leader's HP / SP, current or max, refused where
//                     the game writes it: PlayStatus::ApplyValue 804e6a0c and the HP SetMax store), Always Breakrush
//                     (the leader's CharaBreakRush window held open, CharaBreakRush::Update 8002fa54), Freeze Enemies
//                     (EnemyManager +0xE, what the script EnemyStop(true) writes), No Knockdown (an attack that would
//                     knock the leader down staggers them instead: PlayObjParam::ApplyHitWork 8012fe28 and
//                     PlayObjDamage::EnterFromHitWork 8012911c), Instant Level Up (every skill level needs 1 XP:
//                     CharaBattleParam::GetCachedExpNeed 800748a8 and GetExpNeedBySkillId 800748d8 answer 1).
//   Cheats > Fishing  Max Line, Infinite Line Strength (fishing_pc.cpp, the CharaFishing::Update wrapper).
//   Cheats > Items    the Items page (dev_menu.cpp).
//   Debug > AI        the Enemy AI view (ai_view.cpp).
#include "dev_pages.h"

#include "ai_view.h"
#include "fishing_pc.h"
#include "guest_call.h"
#include "hle_stubs.h"
#include "guest_function_imports.h"
#include "memory.h"
#include "opuc_lang.h"
#include "runtime_log.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

// PC additions that patch the game's own menus, texts or fishing: registered only for releases they were written
// for (recomp.yml runtime.disabled_features: pc_game_features). Restored at the end of the file (unity builds).
#undef OPUC_NATIVE_GATE
#define OPUC_NATIVE_GATE OPUC_RELEASE_FEATURE(pc_game_features)

namespace OpucDev {

namespace {

using OpucGuest::Call;

constexpr uint32_t kOn = 0xFFE25A, kOff = 0x9FB4C4;  // ON / OFF colours

bool GuestPtr(uint32_t p) { return (p >= 0x80000000u && p < 0x81800000u) || (p >= 0x90000000u && p < 0x94000000u); }

Row OnOff(std::u16string label, std::u16string desc, bool on, std::function<void(const CpuContext&)> toggle) {
    Row r;
    r.label = std::move(label);
    r.desc = std::move(desc);
    r.value = OpucLang::OnOff(on);
    r.rgb = on ? kOn : kOff;
    r.toggle = std::move(toggle);
    return r;
}

Row Open(std::u16string label, std::u16string desc, std::u16string help,
         std::function<std::vector<Row>(const CpuContext&)> rows) {
    Row r;
    r.label = label;
    r.desc = std::move(desc);
    r.open = [label, help, rows] {
        auto p = std::make_shared<Page>();
        p->title = label;
        p->help = help;
        p->rows = rows;
        return p;
    };
    return r;
}

bool g_freeze = false, g_infiniteHp = false, g_infiniteSp = false, g_alwaysBreakRush = false, g_noKnockdown = false,
     g_instantLevelUp = false;

// --- per frame: Freeze enemies ---------------------------------------------------------------------------------------
// Leader: *(CharaManager (0x8069766C) + 0x88). PlayObj PO = **(chara + 0x20); status slot PS = **(*(PO + 0x3C) + 0x34);
// PS +0x40 / +0x44 point at the HP / SP PlayStatus (+0 int* current, +4 int* max, +8 int* base max).
const uint32_t kCharaManagerPtr = MKW_GADDR(8069766C);
const uint32_t kEnemyManagerPtr = MKW_GADDR(806976C8);  // +0xE: EnemyStop (CmdEnemyStop 800bcc2c writes only that byte)

uint32_t Leader() {
    const uint32_t cm = Memory::Read32(kCharaManagerPtr);
    return GuestPtr(cm) ? Memory::Read32(cm + 0x88) : 0;
}

uint32_t Deref(uint32_t p) { return GuestPtr(p) ? Memory::Read32(p) : 0; }

// The leader's HP (0) or SP (1) PlayStatus, or 0.
uint32_t LeaderStatus(int which) {
    const uint32_t chara = Leader();
    if (!GuestPtr(chara)) return 0;
    const uint32_t po = Deref(Deref(chara + 0x20));
    if (!GuestPtr(po)) return 0;
    const uint32_t ps = Deref(Deref(Deref(po + 0x3C) + 0x34));
    if (!GuestPtr(ps)) return 0;
    const uint32_t st = Deref(ps + 0x40 + 4 * which);
    return GuestPtr(st) && GuestPtr(Deref(st)) && GuestPtr(Deref(st + 4)) ? st : 0;
}

int32_t StatusValue(uint32_t st, int field) { return static_cast<int32_t>(Memory::Read32(Deref(st + 4 * field))); }

bool g_wasFreeze = false;

std::vector<Row> GeneralRows(const CpuContext&) {
    std::vector<Row> rows;
    rows.push_back(OnOff(OpucLang::Pick({u"Infinite HP", u"PV infinis", u"Unendliche TP", u"PV infiniti", u"PS infinitos", u"ＨＰ無限"}),
                         OpucLang::Pick({u"Your HP never goes down.", u"Tes PV ne baissent jamais.", u"Deine TP sinken nie.", u"I tuoi PV non calano mai.", u"Tus PS nunca bajan.", u"ＨＰが減らなくなります。"}), g_infiniteHp,
                         [](const CpuContext&) { g_infiniteHp = !g_infiniteHp; }));
    rows.push_back(OnOff(OpucLang::Pick({u"Infinite SP", u"PS infinis", u"Unendliche SP", u"PS infiniti", u"PE infinitos", u"ＳＰ無限"}),
                         OpucLang::Pick({u"Your SP never goes down.", u"Tes PS ne baissent jamais.", u"Deine SP sinken nie.", u"I tuoi PS non calano mai.", u"Tus PE nunca bajan.", u"ＳＰが減らなくなります。"}), g_infiniteSp,
                         [](const CpuContext&) { g_infiniteSp = !g_infiniteSp; }));
    rows.push_back(OnOff(OpucLang::Pick({u"Always Breakrush", u"Furie permanente", u"Dauer-Kampfesrausch", u"Break Rush continuo", u"Furia permanente", u"常時ＢｒｅａｋＲｕｓｈ"}),
                         OpucLang::Pick({u"Break Rush is always active.", u"La Furie est toujours active.", u"Der Kampfesrausch ist immer aktiv.", u"Il Break Rush è sempre attivo.", u"La Furia está siempre activa.", u"【ＢｒｅａｋＲｕｓｈ】が常に発動します。"}), g_alwaysBreakRush,
                         [](const CpuContext&) { g_alwaysBreakRush = !g_alwaysBreakRush; }));
    rows.push_back(OnOff(OpucLang::Pick({u"No Knockdown", u"Pas de chute", u"Kein Niederschlag", u"Niente atterramenti", u"Sin derribos", u"ダウンしない"}),
                         OpucLang::Pick({u"Attacks never knock you down.", u"Les attaques ne te font jamais tomber.", u"Angriffe werfen dich nie zu Boden.", u"Gli attacchi non ti atterrano mai.", u"Los ataques nunca te derriban.", u"攻撃を受けてもダウンしなくなります。"}), g_noKnockdown,
                         [](const CpuContext&) { g_noKnockdown = !g_noKnockdown; }));
    rows.push_back(OnOff(OpucLang::Pick({u"Instant Level Up", u"Niveau instantané", u"Sofort-Level-Up", u"Livello istantaneo", u"Nivel instantáneo", u"即レベルアップ"}),
                         OpucLang::Pick({u"Skills need only 1 XP per level.", u"1 point d\u2019expérience suffit par niveau de maîtrise.", u"Skills brauchen nur 1 EP pro Level.", u"Ogni livello di abilità richiede solo 1 punto esperienza.", u"Cada nivel de habilidad solo necesita 1 punto de experiencia.", u"スキルが経験値１でレベルアップします。"}), g_instantLevelUp,
                         [](const CpuContext&) { g_instantLevelUp = !g_instantLevelUp; }));
    rows.push_back(OnOff(OpucLang::Pick({u"Freeze Enemies", u"Geler les ennemis", u"Gegner einfrieren", u"Blocca nemici", u"Congelar enemigos", u"敵を停止"}),
                         OpucLang::Pick({u"Enemies stop where they are.", u"Les ennemis restent immobiles.", u"Gegner bleiben stehen, wo sie sind.", u"I nemici si fermano dove sono.", u"Los enemigos se quedan quietos.", u"敵がその場で止まります。"}), g_freeze,
                         [](const CpuContext&) { g_freeze = !g_freeze; if (!g_freeze) Tick(); }));
    return rows;
}

std::vector<Row> FishingRows(const CpuContext&) {
    OpucFishing::DevSwitches& d = OpucFishing::Dev();
    std::vector<Row> rows;
    rows.push_back(OnOff(OpucLang::Pick({u"Max Line", u"Ligne maximale", u"Maximale Leine", u"Lenza massima", u"Sedal máximo", u"釣り糸最大"}),
                         OpucLang::Pick({u"Every fishing line has the longest length.", u"Chaque ligne a la longueur maximale.", u"Jede Angelleine hat die größte Länge.", u"Ogni lenza ha la lunghezza massima.", u"Todo sedal tiene la longitud máxima.", u"釣り糸の長さが常に最大になります。"}), d.maxLine,
                         [](const CpuContext&) { auto& v = OpucFishing::Dev().maxLine; v = !v; }));
    rows.push_back(OnOff(OpucLang::Pick({u"Infinite Line Strength", u"Ligne incassable", u"Unzerreißbare Leine", u"Lenza indistruttibile", u"Sedal irrompible", u"切れない釣り糸"}),
                         OpucLang::Pick({u"The line never breaks or weakens while you reel in a fish.", u"La ligne ne casse ni ne faiblit quand tu ramènes un poisson.", u"Die Leine reißt nie und wird beim Einholen nicht schwächer.", u"La lenza non si spezza né si indebolisce mentre recuperi.", u"El sedal nunca se rompe ni se debilita al recoger un pez.", u"魚を巻き上げても釣り糸が切れず、弱りません。"}),
                         d.infiniteLineStrength,
                         [](const CpuContext&) { auto& v = OpucFishing::Dev().infiniteLineStrength; v = !v; }));
    return rows;
}

std::vector<Row> CheatsRows(const CpuContext&) {
    std::vector<Row> rows;
    rows.push_back(Open(OpucLang::Pick({u"General", u"Général", u"Allgemein", u"Generale", u"General", u"全般"}),
                      OpucLang::Pick({u"HP, SP, Break Rush, knockdowns, skill levels and enemies.", u"PV, PS, Furie, chutes, niveaux de maîtrise et ennemis.", u"TP, SP, Kampfesrausch, Niederschläge, Skill-Level und Gegner.", u"PV, PS, Break Rush, atterramenti, livelli di abilità e nemici.", u"PS, PE, Furia, derribos, niveles de habilidad y enemigos.", u"ＨＰ、ＳＰ、【ＢｒｅａｋＲｕｓｈ】、ダウン、スキルレベル、敵。"}),
                      OpucLang::HelpSwitch(), GeneralRows));
    rows.push_back(Open(OpucLang::Pick({u"Fishing", u"Pêche", u"Angeln", u"Pesca", u"Pesca", u"釣り"}),
                      OpucLang::Pick({u"Fishing line length and strength.", u"Longueur et solidité de la ligne.", u"Länge und Stärke der Angelleine.", u"Lunghezza e resistenza della lenza.", u"Longitud y resistencia del sedal.", u"釣り糸の長さと強さ。"}),
                      OpucLang::HelpSwitch(), FishingRows));
    Row items;
    items.label = OpucLang::Pick({u"Items", u"Objets", u"Items", u"Oggetti", u"Objetos", u"アイテム"});  // SrcCodeText row 34
    items.desc = OpucLang::Pick({u"Add any item to your bag.", u"Ajoute n\u2019importe quel objet à ton sac.", u"Füge deiner Item-Tasche beliebige Items hinzu.", u"Aggiungi qualsiasi oggetto alla borsa degli oggetti.", u"Añade cualquier objeto a tu bolsa de objetos.", u"好きなアイテムをアイテムバッグに追加します。"});
    items.items = true;
    rows.push_back(items);
    return rows;
}

std::vector<Row> DebugRows(const CpuContext&) {
    std::vector<Row> rows;
    Row r;
    r.label = OpucLang::Pick({u"AI", u"IA", u"KI", u"IA", u"IA", u"ＡＩ"});
    r.desc = OpucLang::Pick({u"Show what each enemy\u2019s AI sees and decides.", u"Montre ce que l\u2019IA de chaque ennemi voit et décide.", u"Zeigt, was die KI jedes Gegners sieht und entscheidet.", u"Mostra cosa vede e decide l\u2019IA di ogni nemico.", u"Muestra lo que ve y decide la IA de cada enemigo.", u"敵ごとのＡＩが見ているものと判断を表示します。"});
    r.value = OpucLang::OnOff(OpucAiView::Get().view);
    r.rgb = OpucAiView::Get().view ? kOn : kOff;
    r.open = OpucAiView::AiPage;
    rows.push_back(r);
    return rows;
}

}  // namespace

std::shared_ptr<Page> CheatsPage() {
    auto p = std::make_shared<Page>();
    p->title = OpucLang::Pick({u"Cheats", u"Astuces", u"Cheats", u"Trucchi", u"Trucos", u"チート"});
    p->help = OpucLang::HelpOpen();
    p->rows = CheatsRows;
    return p;
}

std::shared_ptr<Page> DebugPage() {
    auto p = std::make_shared<Page>();
    p->title = OpucLang::Pick({u"Debug", u"Débogage", u"Debug", u"Debug", u"Depuración", u"デバッグ"});
    p->help = OpucLang::HelpOpen();
    p->rows = DebugRows;
    return p;
}

bool InfiniteHp() { return g_infiniteHp; }
bool InfiniteSp() { return g_infiniteSp; }
bool InstantLevelUp() { return g_instantLevelUp; }

// Test helpers. OPUC_TEST_INFINITE="hp,sp,breakrush,noknockdown,levelup,maxline,linestrength" switches those cheats on at start.
// OPUC_TEST_STATUS_HIT=<frames>: that many field camera frames in, the leader's gauges get the game's own calls once,
// AddCurrent(HP, -30), SetMax(HP, max / 2), AddCurrent(SP, -40), AddMax(SP, -50), with the values logged before and
// after.
void TestInit() {
    static bool done = false;
    if (done) return;
    done = true;
    if (const char* e = std::getenv("OPUC_TEST_INFINITE")) {
        g_infiniteHp = std::strstr(e, "hp") != nullptr;
        g_infiniteSp = std::strstr(e, "sp") != nullptr;
        g_alwaysBreakRush = std::strstr(e, "breakrush") != nullptr;
        g_noKnockdown = std::strstr(e, "noknockdown") != nullptr;
        g_instantLevelUp = std::strstr(e, "levelup") != nullptr;
        OpucFishing::Dev().maxLine = std::strstr(e, "maxline") != nullptr;
        OpucFishing::Dev().infiniteLineStrength = std::strstr(e, "linestrength") != nullptr;
        RT_LOG(RT_TAG_HLE) << "[opuc] test: Infinite HP " << g_infiniteHp << ", Infinite SP " << g_infiniteSp
                           << ", Always Breakrush " << g_alwaysBreakRush << ", No Knockdown " << g_noKnockdown
                           << ", Instant Level Up " << g_instantLevelUp << ", Max Line " << OpucFishing::Dev().maxLine
                           << ", Infinite Line Strength " << OpucFishing::Dev().infiniteLineStrength << std::endl;
    }
}

void TestKnockdown(const CpuContext& c);

void TestFieldFrame(const CpuContext& c) {
    TestKnockdown(c);
    static int frames = -1;
    static const char* e = std::getenv("OPUC_TEST_STATUS_HIT");
    if (!e) return;
    if (frames < 0) frames = std::atoi(e);
    if (frames == 0 || --frames != 0) return;
    const uint32_t hp = LeaderStatus(0), sp = LeaderStatus(1);
    if (!hp || !sp) { frames = 1; return; }
    auto line = [&](const char* when) {
        RT_LOG(RT_TAG_HLE) << "[opuc] test: status hit " << when << ": HP " << StatusValue(hp, 0) << "/" << StatusValue(hp, 1)
                           << " SP " << StatusValue(sp, 0) << "/" << StatusValue(sp, 1) << std::endl;
    };
    line("before");
    Call(c, MKW_GADDR(804E6C40), {hp, static_cast<uint32_t>(-30), 0});               // PlayStatus::AddCurrent
    Call(c, MKW_GADDR(804E68D8), {hp, static_cast<uint32_t>(StatusValue(hp, 1) / 2)}); // PlayStatus::SetMax
    Call(c, MKW_GADDR(804E6C40), {sp, static_cast<uint32_t>(-40), 0});
    Call(c, MKW_GADDR(804E6960), {sp, static_cast<uint32_t>(-50), 0});               // PlayStatus::AddMax
    line("after");
}

void TraceKnockdownState();

void Tick() {
    TestInit();
    TraceKnockdownState();
    // Freeze enemies: EnemyManager +0xE as EnemyStop(true / false) writes it; held each frame while on, so a script's
    // EnemyStop(false) does not undo it.
    const uint32_t em = Memory::Read32(kEnemyManagerPtr);
    if (GuestPtr(em)) {
        if (g_freeze) Memory::Write8(em + 0xE, 1);
        else if (g_wasFreeze) Memory::Write8(em + 0xE, 0);
    }
    if (g_freeze != g_wasFreeze)
        RT_LOG(RT_TAG_HLE) << "[opuc] dev menu: EnemyStop byte " << (GuestPtr(em) ? int(Memory::Read8(em + 0xE)) : -1) << std::endl;
    g_wasFreeze = g_freeze;
}

}  // namespace OpucDev

// Infinite HP / Infinite SP. PlayStatus::ApplyValue(self r3, int* slot r4, int* limit r5, flags* r6, notify r7,
// new absolute value r8, options r9) 804e6a0c writes every status value: SetCurrent 804e6bf4 (and through it
// AddCurrent / AddCurrentB / SetCurrentThunk / IncCurrent: hits, status ticks, ring-out falls, evade and skill costs,
// script natives), AddMax 804e6960 (the SP max a C+A / C+shake spends, then current), RestoreFull and SetMax call it
// (vault entities/player-locomotion). slot == *(self + 4) is the max, *(self + 0) the current value. For the leader's
// HP / SP a lower request becomes the old value (no decrease flag, no OnDecrease callback), and a value the clamp to
// the limit still lowered is put back after the call. The HP gauge's SetMax 804e68d8 stores *max directly (flag 0x20
// clear) and is refused there. Before 2026-11-28 Infinite SP refilled SP current once a frame, so AddMax still took
// the SP max down and each special move left less, and Invincible refused only SetCurrent.
namespace {
int LeaderGauge(uint32_t self) {
    if (self == OpucDev::LeaderStatus(0)) return 0;
    if (self == OpucDev::LeaderStatus(1)) return 1;
    return -1;
}
bool KeepGauge(int which) { return which == 0 ? OpucDev::InfiniteHp() : which == 1 && OpucDev::InfiniteSp(); }
}  // namespace

extern "C" void OpucDev_PlayStatusApplyValue(CpuContext* ctx) {
    static const bool trace = std::getenv("OPUC_TRACE_HP") != nullptr;
    const uint32_t self = ctx->gpr[3], slot = ctx->gpr[4];
    const int which = (OpucDev::InfiniteHp() || OpucDev::InfiniteSp() || trace) ? LeaderGauge(self) : -1;
    if (which < 0 || !OpucDev::GuestPtr(slot)) {
        GuestFunctions::NextTranslation(MKW_GADDR(804E6A0C))(ctx);
        return;
    }
    const bool keep = KeepGauge(which);
    const bool isMax = slot == Memory::Read32(self + 4);
    const int32_t old = static_cast<int32_t>(Memory::Read32(slot));
    const int32_t want = static_cast<int32_t>(ctx->gpr[8]);
    if (keep && want < old) ctx->gpr[8] = static_cast<uint32_t>(old);
    GuestFunctions::NextTranslation(MKW_GADDR(804E6A0C))(ctx);
    int32_t now = static_cast<int32_t>(Memory::Read32(slot));
    if (keep && now < old) {
        Memory::Write32(slot, static_cast<uint32_t>(old));
        now = old;
    }
    if (trace && want < old)
        RT_LOG(RT_TAG_HLE) << "[opuc] dev menu: leader " << (which ? "SP" : "HP") << (isMax ? " max " : " ") << old
                           << " -> " << want
                           << (keep && want < old ? (which ? " refused (Infinite SP)" : " refused (Infinite HP)") : "")
                           << ", now " << now << std::endl;
}
REGISTER_NATIVE_WRAPPER_AS(0x804E6A0C, OpucDev_PlayStatusApplyValue, "OpucDev_PlayStatusApplyValue");

// PlayStatus::SetMax(self r3, value r4) 804e68d8: with flag 0x20 clear (the HP gauge) it stores *max = value without
// ApplyValue (CharaSetHp / CharaSetSp script modes, the form teardown halving).
extern "C" void OpucDev_PlayStatusSetMax(CpuContext* ctx) {
    const uint32_t self = ctx->gpr[3];
    const int which = (OpucDev::InfiniteHp() || OpucDev::InfiniteSp()) ? LeaderGauge(self) : -1;
    if (which >= 0 && KeepGauge(which)) {
        const uint32_t maxPtr = Memory::Read32(self + 4);
        if (OpucDev::GuestPtr(maxPtr)) {
            const int32_t old = static_cast<int32_t>(Memory::Read32(maxPtr));
            if (static_cast<int32_t>(ctx->gpr[4]) < old) {
                if (std::getenv("OPUC_TRACE_HP"))
                    RT_LOG(RT_TAG_HLE) << "[opuc] dev menu: leader " << (which ? "SP" : "HP") << " SetMax " << old
                                       << " -> " << static_cast<int32_t>(ctx->gpr[4]) << " refused" << std::endl;
                ctx->gpr[4] = static_cast<uint32_t>(old);
            }
        }
    }
    GuestFunctions::NextTranslation(MKW_GADDR(804E68D8))(ctx);
}
REGISTER_NATIVE_WRAPPER_AS(0x804E68D8, OpucDev_PlayStatusSetMax, "OpucDev_PlayStatusSetMax");

// Always Breakrush. CharaBreakRush::Update(self r3) 8002fa54 runs every tick for each CharaObj's CharaBreakRush
// (CharaObj +0x1630; the leader is *(CharaManager + 0x88), as script BossStart 800b76ac reads it). For the leader's,
// with the switch on and the object enabled (+6), the window is opened the way OnSkillHit 8002f568 opens it when the
// last command lands (nRemaining +0x14 = 0, msLimit +0x64 = max(msLimit, 0), msResetCooldown +0x18 =
// CharaBaseData +0xA8, msActive +0x68 = msActiveDuration +0x6C, nBlinkStepsLeft +0x78 = 4, msBlinkStep +0x70 =
// duration / 5, then AquaDesignerBreakRush::StartBreak 801a68ec(pHud +0x8C)), without the hit effect; while it is open
// msActive, the blink steps and the reset cooldown are put back each tick, so it never closes, blinks or re-rolls.
// CheckBreakHit 8002f8ac answers 1 for every hit while msActive > 0 (no target cap on that path). A re-roll from
// elsewhere (a knock-down, ring-out exit) closes it and the next tick opens it again. Switched off, the window and the
// cooldown run out as after a normal Break Rush.
extern "C" void OpucDev_BreakRushUpdate(CpuContext* ctx) {
    const uint32_t self = ctx->gpr[3];
    const uint32_t leader = OpucDev::Leader();
    if (OpucDev::g_alwaysBreakRush && OpucDev::GuestPtr(leader) && self == leader + 0x1630 && Memory::Read8(self + 6)) {
        const int32_t dur = static_cast<int32_t>(Memory::Read32(self + 0x6C));
        const uint32_t base = Memory::Read32(MKW_GADDR(80697670));  // CharaBaseData holder (r13 - 0x5CF0)
        const uint32_t data = OpucDev::GuestPtr(base) ? Memory::Read32(base + 0xC) : 0;
        const int32_t cooldown = OpucDev::GuestPtr(data) ? static_cast<int32_t>(Memory::Read32(data + 0xA8)) : 10000;
        if (dur > 0) {
            if (static_cast<int32_t>(Memory::Read32(self + 0x68)) <= 0) {
                Memory::Write32(self + 0x14, 0);
                if (static_cast<int32_t>(Memory::Read32(self + 0x64)) < 0) Memory::Write32(self + 0x64, 0);
                Memory::Write32(self + 0x18, static_cast<uint32_t>(cooldown));
                Memory::Write32(self + 0x68, static_cast<uint32_t>(dur));
                Memory::Write32(self + 0x78, 4);
                Memory::Write32(self + 0x70, static_cast<uint32_t>(dur / 5));
                const uint32_t hud = Memory::Read32(self + 0x8C);
                if (OpucDev::GuestPtr(hud)) OpucGuest::Call(*ctx, MKW_GADDR(801A68EC), {hud});
                RT_LOG(RT_TAG_HLE) << "[opuc] dev menu: always breakrush: window opened (" << dur << " ms, hud "
                                   << (OpucDev::GuestPtr(hud) ? "yes" : "no") << ")" << std::endl;
            } else {
                Memory::Write32(self + 0x68, static_cast<uint32_t>(dur));
                Memory::Write32(self + 0x78, 4);
                Memory::Write32(self + 0x18, static_cast<uint32_t>(cooldown));
            }
        }
    }
    GuestFunctions::NextTranslation(MKW_GADDR(8002FA54))(ctx);
    // OPUC_TRACE_BREAKRUSH=1: the leader's window every 300 ticks (msActive, msResetCooldown, nRemaining).
    static const bool trace = std::getenv("OPUC_TRACE_BREAKRUSH") != nullptr;
    static int ticks = 0;
    if (trace && OpucDev::GuestPtr(leader) && self == leader + 0x1630 && (++ticks % 300) == 1)
        RT_LOG(RT_TAG_HLE) << "[opuc] breakrush: enabled " << int(Memory::Read8(self + 6)) << " msActive "
                           << static_cast<int32_t>(Memory::Read32(self + 0x68)) << " cooldown "
                           << static_cast<int32_t>(Memory::Read32(self + 0x18)) << " remaining "
                           << static_cast<int32_t>(Memory::Read32(self + 0x14)) << " count "
                           << static_cast<int32_t>(Memory::Read32(self + 0x8)) << std::endl;
}
REGISTER_NATIVE_WRAPPER_AS(0x8002FA54, OpucDev_BreakRushUpdate, "OpucDev_BreakRushUpdate");

// OPUC_TRACE_BREAKRUSH=1: CharaBreakRush::CheckBreakHit(self, slot, target) 8002f8ac for the leader's object, with its
// answer (1 = the hit takes the break attribute) and msActive.
extern "C" void OpucDev_BreakRushCheckBreakHit(CpuContext* ctx) {
    static const bool trace = std::getenv("OPUC_TRACE_BREAKRUSH") != nullptr;
    const uint32_t self = ctx->gpr[3], slot = ctx->gpr[4], target = ctx->gpr[5];
    GuestFunctions::NextTranslation(MKW_GADDR(8002F8AC))(ctx);
    const uint32_t leader = OpucDev::Leader();
    if (trace && OpucDev::GuestPtr(leader) && self == leader + 0x1630)
        RT_LOG(RT_TAG_HLE) << "[opuc] breakrush: CheckBreakHit slot " << slot << " target 0x" << std::hex << target
                           << std::dec << " -> " << ctx->gpr[3] << " (msActive "
                           << static_cast<int32_t>(Memory::Read32(self + 0x68)) << ")" << std::endl;
}
REGISTER_NATIVE_WRAPPER_AS(0x8002F8AC, OpucDev_BreakRushCheckBreakHit, "OpucDev_BreakRushCheckBreakHit");

// No Knockdown. An attack reaches the leader as their PlayObjHitWork (*(*(chara + 0x34)) + 0x4C: +0 pending, +1 has
// velocity, +4 flags, +8 HP damage, +0xE reaction kind, +0x14..+0x1C knockback v, +0x30 damage scale), filled by
// BuildHitWorkFromAtkAttr 8012ec6c and applied once a tick by PlayObj::TickHitWork 8014a03c ->
// PlayObjParam::ApplyHitWork(hw r3, chara r4) 8012fe28: HP first, then the knockback velocity, then
// PlayObjDamage::EnterFromHitWork(damage = chara +0x30 r3, hw r4) 8012911c, which picks the damage state from the kind.
// Kinds 3..10, 13, 15, 20, 21 (and 1, 2, 22 while airborne: PhysBody +0xF9 == 0, body = *(*(chara + 0x14))) lead to
// a launch / blow / land-down and the get-up state 0xB (UpdateGetUp 8012db98), whose first tick re-rolls the
// Break Rush list (event 5 -> CharaBreakRush::RollSequence 8002f0cc). With the switch on, for the leader and a hit
// that leaves HP above 0:
//   - ApplyHitWork: a knockdown kind gets the knockback the game gives a heavy defender (PlayObj +0x40 & 0x800 in
//     BuildHitWorkFromAtkAttr): v = (0, 0, -4), and flag 0x8000000 (lift into the air before the reaction) cleared.
//   - EnterFromHitWork, only inside that ApplyHitWork or the pre-reaction re-entry (hw = damage +0x84): the kind becomes
//     1 (stagger dm00) on the ground, or 0x0B (no reaction, the default case) in the air. ApplyHitWork's status loop
//     can still turn the kind into 20 / 21 after the first wrap, so the kind is checked here.
// A lethal hit, script CharaForceDown 800a9494 (kind 8, direct call), the grab release and the KO fallback in
// PlayObjDamage::Update are left as they are. OPUC_TRACE_KNOCKDOWN=1 logs the leader's hits, rewrites, damage-state
// changes and Break Rush re-rolls; OPUC_TEST_KNOCKDOWN=<frames>[,<period>] queues a launch hit (kind 4, v (0, 15, -5),
// no damage) on the leader that many field frames in, then every <period> frames (default 600).
namespace {
bool g_leaderApply = false;
bool TraceKnockdown() {
    static const bool on = std::getenv("OPUC_TRACE_KNOCKDOWN") != nullptr;
    return on;
}
bool KnockdownKind(uint32_t kind, bool air) {
    switch (kind) {
        case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 13: case 15: case 20: case 21: return true;
        case 1: case 2: case 22: return air;
        default: return false;
    }
}
bool Airborne(uint32_t chara) {
    const uint32_t body = OpucDev::Deref(OpucDev::Deref(chara + 0x14));
    return OpucDev::GuestPtr(body) && Memory::Read8(body + 0xF9) == 0;
}
uint32_t LeaderHitWork(uint32_t chara) {
    const uint32_t param = OpucDev::Deref(OpucDev::Deref(chara + 0x34));
    return OpucDev::GuestPtr(param) ? param + 0x4C : 0;
}
int32_t LeaderHp() {
    const uint32_t hp = OpucDev::LeaderStatus(0);
    return hp ? OpucDev::StatusValue(hp, 0) : 0;
}
}  // namespace

namespace OpucDev {
void TraceKnockdownState() {
    if (!TraceKnockdown()) return;
    static uint32_t last = 0xFFFFFFFF;
    const uint32_t leader = Leader();
    const uint32_t dmg = GuestPtr(leader) ? Deref(leader + 0x30) : 0;
    if (!GuestPtr(dmg)) return;
    const uint32_t state = Memory::Read32(dmg + 0x78);
    if (state == last) return;
    RT_LOG(RT_TAG_HLE) << "[opuc] knockdown: leader damage state " << static_cast<int32_t>(last) << " -> 0x" << std::hex
                       << state << std::dec << " (HP " << LeaderHp() << ")" << std::endl;
    last = state;
}

void TestKnockdown(const CpuContext&) {
    static const char* e = std::getenv("OPUC_TEST_KNOCKDOWN");
    if (!e) return;
    static int first = -1, period = 600, frame = 0;
    if (first < 0) {
        first = std::atoi(e);
        if (const char* comma = std::strchr(e, ',')) period = std::max(60, std::atoi(comma + 1));
    }
    ++frame;
    if (frame < first || (frame - first) % period != 0) return;
    const uint32_t leader = Leader();
    const uint32_t hw = GuestPtr(leader) ? LeaderHitWork(leader) : 0;
    if (!hw || Memory::Read8(hw)) return;
    Memory::Write32(hw + 4, 0);
    Memory::Write16(hw + 8, 0);
    Memory::Write16(hw + 0xA, 0);
    Memory::Write16(hw + 0xC, 0);
    Memory::Write8(hw + 0xE, 4);
    Memory::Write8(hw + 0x11, 0);
    Memory::Write8(hw + 0x12, 0);
    Memory::WriteFloat32(hw + 0x14, 0.0f);
    Memory::WriteFloat32(hw + 0x18, 15.0f);
    Memory::WriteFloat32(hw + 0x1C, -5.0f);
    if (Memory::ReadFloat32(hw + 0x30) == 0.0f) Memory::WriteFloat32(hw + 0x30, 1.0f);
    Memory::Write8(hw + 1, 1);
    Memory::Write8(hw + 0, 1);
    RT_LOG(RT_TAG_HLE) << "[opuc] test: queued a launch hit (kind 4) on the leader at field frame " << frame
                       << ", No Knockdown " << g_noKnockdown << ", airborne " << Airborne(leader) << std::endl;
}
}  // namespace OpucDev

extern "C" void OpucDev_ApplyHitWork(CpuContext* ctx) {
    const uint32_t hw = ctx->gpr[3], chara = ctx->gpr[4];
    const uint32_t leader = OpucDev::Leader();
    if (!(OpucDev::g_noKnockdown || TraceKnockdown()) || !OpucDev::GuestPtr(leader) || chara != leader ||
        !OpucDev::GuestPtr(hw) || !Memory::Read8(hw)) {
        GuestFunctions::NextTranslation(MKW_GADDR(8012FE28))(ctx);
        return;
    }
    const uint32_t kind = Memory::Read8(hw + 0xE);
    const bool air = Airborne(leader);
    const float damage = static_cast<float>(static_cast<int16_t>(Memory::Read16(hw + 8))) * Memory::ReadFloat32(hw + 0x30);
    const bool lethal = !OpucDev::InfiniteHp() && static_cast<float>(LeaderHp()) <= damage;
    if (TraceKnockdown())
        RT_LOG(RT_TAG_HLE) << "[opuc] knockdown: leader hit kind " << kind << " damage " << damage << " HP " << LeaderHp()
                           << " v (" << Memory::ReadFloat32(hw + 0x14) << ", " << Memory::ReadFloat32(hw + 0x18) << ", "
                           << Memory::ReadFloat32(hw + 0x1C) << ") flags 0x" << std::hex << Memory::Read32(hw + 4)
                           << std::dec << (air ? " airborne" : " grounded") << (lethal ? " lethal" : "") << std::endl;
    if (OpucDev::g_noKnockdown) {
        if (!lethal && KnockdownKind(kind, false)) {
            Memory::WriteFloat32(hw + 0x14, 0.0f);
            Memory::WriteFloat32(hw + 0x18, 0.0f);
            Memory::WriteFloat32(hw + 0x1C, -4.0f);
            Memory::Write32(hw + 4, Memory::Read32(hw + 4) & ~0x8000000u);
        }
        g_leaderApply = true;
    }
    GuestFunctions::NextTranslation(MKW_GADDR(8012FE28))(ctx);
    g_leaderApply = false;
}
REGISTER_NATIVE_WRAPPER_AS(0x8012FE28, OpucDev_ApplyHitWork, "OpucDev_ApplyHitWork");

extern "C" void OpucDev_EnterFromHitWork(CpuContext* ctx) {
    const uint32_t dmg = ctx->gpr[3], hw = ctx->gpr[4];
    const uint32_t leader = OpucDev::Leader();
    const bool mine = (OpucDev::g_noKnockdown || TraceKnockdown()) && OpucDev::GuestPtr(leader) &&
                      dmg == OpucDev::Deref(leader + 0x30) && OpucDev::GuestPtr(hw);
    if (mine && OpucDev::g_noKnockdown && (g_leaderApply || hw == dmg + 0x84)) {
        const uint32_t kind = Memory::Read8(hw + 0xE);
        const bool air = Airborne(leader);
        if (LeaderHp() > 0 && KnockdownKind(kind, air)) {
            const uint8_t to = air ? 0x0B : 1;
            Memory::Write8(hw + 0xE, to);
            RT_LOG(RT_TAG_HLE) << "[opuc] knockdown: No Knockdown: leader kind " << kind << " -> " << int(to)
                               << (air ? " (airborne: no reaction)" : " (stagger)") << std::endl;
        }
    }
    GuestFunctions::NextTranslation(MKW_GADDR(8012911C))(ctx);
    if (mine && TraceKnockdown())
        RT_LOG(RT_TAG_HLE) << "[opuc] knockdown: EnterFromHitWork kind " << int(Memory::Read8(hw + 0xE)) << " -> state 0x"
                           << std::hex << Memory::Read32(dmg + 0x78) << std::dec << " (returned " << ctx->gpr[3] << ")"
                           << std::endl;
}
REGISTER_NATIVE_WRAPPER_AS(0x8012911C, OpucDev_EnterFromHitWork, "OpucDev_EnterFromHitWork");

// OPUC_TRACE_KNOCKDOWN=1: CharaBreakRush::RollSequence(self r3) 8002f0cc for the leader's object (CharaObj +0x1630).
extern "C" void OpucDev_BreakRushRollSequence(CpuContext* ctx) {
    const uint32_t self = ctx->gpr[3];
    const uint32_t leader = OpucDev::Leader();
    if (TraceKnockdown() && OpucDev::GuestPtr(leader) && self == leader + 0x1630)
        RT_LOG(RT_TAG_HLE) << "[opuc] knockdown: leader Break Rush list re-rolled (RollSequence)" << std::endl;
    GuestFunctions::NextTranslation(MKW_GADDR(8002F0CC))(ctx);
}
REGISTER_NATIVE_WRAPPER_AS(0x8002F0CC, OpucDev_BreakRushRollSequence, "OpucDev_BreakRushRollSequence");

// RandMT::NextU32 803c2850: the Enemy AI view reads each roll (ai_view.cpp).
extern "C" void OpucDev_RandNextU32(CpuContext* ctx) {
    GuestFunctions::NextTranslation(MKW_GADDR(803C2850))(ctx);
    OpucAiView::OnRand(ctx->gpr[3]);
}
REGISTER_NATIVE_WRAPPER_AS(0x803C2850, OpucDev_RandNextU32, "OpucDev_RandNextU32");

// The overlay (settings_overlay.cpp, ImGui thread): the Enemy AI view panels.
void OpucDev_DrawOverlays() { OpucAiView::DrawPanels(); }

// Instant Level Up. CharaObj::TryLevelSkillFromSlot 8006e2d0 gives the slot one XP per qualifying hit on an enemy,
// then levels the skill up when XP >= CharaBattleParam::GetCachedExpNeed(param = chara +0x140 r3, slot r4, level r5)
// 800748a8 (u16 at param +0x510 + slot * 58 + (level - 1) * 2, 0 while the exp_ cache param +0x6F0 is null) and puts
// XP back to 0; its only caller is the bl at 8006e464. GetExpNeedBySkillId(param r3, skillId r4, level r5) 800748d8
// reads the same need from the exp_ rows (*(param +0x6F0), count param +8, 64 bytes: +0 skillId, +4 u16 per level) for
// the menus (bl at 8019a4fc, 80242920, 80244e04). Both are byte-identical to UC1's 80073738 / 80073768. With the switch
// on, both answer 1 wherever the game would ask for more, so every hit that awards XP levels the skill once (one level
// per call; the max cap and the skill level limit gates are untouched). OPUC_TRACE_SKILLXP=1 logs each
// GetCachedExpNeed call.
namespace {
bool TraceSkillXp() {
    static const bool on = std::getenv("OPUC_TRACE_SKILLXP") != nullptr;
    return on;
}
}  // namespace

extern "C" void OpucDev_GetCachedExpNeed(CpuContext* ctx) {
    const uint32_t slot = ctx->gpr[4], level = ctx->gpr[5];
    GuestFunctions::NextTranslation(MKW_GADDR(800748A8))(ctx);
    const uint32_t need = ctx->gpr[3];
    if (OpucDev::InstantLevelUp() && need > 1) ctx->gpr[3] = 1;
    if (TraceSkillXp())
        RT_LOG(RT_TAG_HLE) << "[opuc] skill xp: slot " << slot << " level " << level << " need " << need << " -> "
                           << ctx->gpr[3] << (OpucDev::InstantLevelUp() ? " (Instant Level Up)" : "") << std::endl;
}
REGISTER_NATIVE_WRAPPER_AS(0x800748A8, OpucDev_GetCachedExpNeed, "OpucDev_GetCachedExpNeed");

extern "C" void OpucDev_GetExpNeedBySkillId(CpuContext* ctx) {
    GuestFunctions::NextTranslation(MKW_GADDR(800748D8))(ctx);
    if (OpucDev::InstantLevelUp() && ctx->gpr[3] > 1) ctx->gpr[3] = 1;
}
REGISTER_NATIVE_WRAPPER_AS(0x800748D8, OpucDev_GetExpNeedBySkillId, "OpucDev_GetExpNeedBySkillId");

#undef OPUC_NATIVE_GATE
#define OPUC_NATIVE_GATE true
