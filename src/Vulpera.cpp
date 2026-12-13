/*
 * Vulpera racials (skill line 807, spells 901170-901177, beside the user's passive 900160 Fire Resistance).
 *
 * Bag of Tricks (901170) throws the Vulpera's chosen trick at the target: a harmful trick at an enemy for 60% of their
 * attack power or spell power, whichever is higher, snaring it by 80% for 4 sec, or a helpful trick at an ally,
 * healing it for 90% and speeding it by 20% for 4 sec. Every Vulpera knows Corrosive Vial (901171) and Healing Vial
 * (901172). Flames of Fury (901178, Fire), Sinister Shadows (901179, Shadow) and Holy Relic (901180, a Holy heal) are
 * found in dungeons: each drops as an item that teaches a hidden spell (901184-901186) marking it known. More tricks
 * can be added to kTricks the same way.
 *
 * Rummage Your Bag (901176) puts the bag (creature 901170) down in front of the Vulpera. Its menu works like retail's:
 * pick harmful or helpful tricks, then a trick, then turn it on or off. Turning one on turns off the other of its
 * kind, so each kind has at most one. Starting tricks are on until turned off, with a hidden aura that marks them off
 * (901173 Corrosive Vial, 901174 Healing Vial); learned tricks will have one that marks them on. The auras are saved
 * with the character and kept through death. With nothing of a kind turned on, Bag of Tricks can't target that kind.
 *
 * Make Camp (901190) saves the spot (characters table retail_racials_camp) and builds the camp there, all of it
 * gameobjects: the tent (901192, at 75%, solid if its model has collision) behind the Vulpera, so they stand at its
 * entrance, the campfire (901190, a cooking fire like Basic Campfire) in front, and the Caravaneer's Pack (901191,
 * right-click for its menu) beside it. Dust (901193) goes up first, bigger at the tent and smaller at the pack,
 * carried by invisible helpers (creature 901194) since the doodads have no attachment points; the camp appears as it
 * settles.
 * Camping (901191) lasts 10 minutes and keeps the Vulpera resting near the tent; when it ends or is cancelled, the
 * camp is packed away. Return to Camp (901192) takes them back, half a second after the cast so the screen can fade
 * (ScreenFade.lua, which also hides the UI for the ride): the camp goes up again, and they ride in on the back of the
 * caravan cart (creature 901195, vehicle 775, seat 7771), which sets them down beside the camp and rolls on.
 *
 * Nose For Trouble (901177): the first damage each enemy deals to the Vulpera is reduced by 5% of their maximum
 * health. It forgets those enemies once the Vulpera is out of combat.
 */

#include "CreatureScript.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "GameObjectScript.h"
#include "Map.h"
#include "Player.h"
#include "PassiveAI.h"
#include "PlayerScript.h"
#include "RetailRacials.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TemporarySummon.h"
#include "Unit.h"
#include <unordered_set>

enum VulperaSpells
{
    SPELL_BAG_OF_TRICKS    = 901170,
    SPELL_CORROSIVE_VIAL   = 901171,
    SPELL_HEALING_VIAL     = 901172,
    SPELL_TRICK_CORROSIVE  = 901173,
    SPELL_TRICK_HEALING    = 901174,
    SPELL_RUMMAGE_YOUR_BAG = 901176,
};

enum VulperaCreatures
{
    NPC_BAG_OF_TRICKS = 901170,
};

// npc_text for the bag's pages; each trick has its own (BagTrick::text).
enum VulperaTexts
{
    NPC_TEXT_BAG_MAIN    = 901170,
    NPC_TEXT_BAG_HARMFUL = 901171,
    NPC_TEXT_BAG_HELPFUL = 901172,
};

static constexpr float TRICK_DAMAGE_PCT = 0.60f;
static constexpr float TRICK_HEAL_PCT = 0.90f;
static constexpr uint32 BAG_DURATION_MS = 60000;
static constexpr int32 NOSE_FOR_TROUBLE_PCT = 5;

struct BagTrick
{
    uint32 spell;       // what Bag of Tricks throws
    uint32 marker;      // hidden aura: a starting trick turned off, or a learned trick turned on
    bool harmful;
    uint32 taughtBy;    // the spell a Vulpera learns for it; 0 for the starting tricks
    uint32 text;        // npc_text for its page in the bag
    char const* name;
};

static BagTrick const kTricks[] =
{
    { SPELL_CORROSIVE_VIAL, SPELL_TRICK_CORROSIVE, true,  0, 901180, "Corrosive Vial" },
    { SPELL_HEALING_VIAL,   SPELL_TRICK_HEALING,   false, 0, 901181, "Healing Vial" },
    // Found in dungeons (vulpera.sql): their items teach 901184-901186.
    { 901178, 901181, true,  901184, 901182, "Flames of Fury" },     // Emperor Dagran Thaurissan
    { 901179, 901182, true,  901185, 901183, "Sinister Shadows" },   // Archmage Arugal
    { 901180, 901183, false, 901186, 901184, "Holy Relic" },         // High Inquisitor Whitemane
};

static bool KnowsTrick(Unit const* unit, BagTrick const& trick)
{
    if (!trick.taughtBy)
        return true;

    Player const* player = unit->ToPlayer();
    return player && player->HasSpell(trick.taughtBy);
}

// Starting tricks are on until turned off; learned tricks are off until turned on.
static bool IsTrickOn(Unit const* unit, BagTrick const& trick)
{
    if (!KnowsTrick(unit, trick))
        return false;

    return trick.taughtBy ? unit->HasAura(trick.marker) : !unit->HasAura(trick.marker);
}

static void SetTrickOn(Player* player, BagTrick const& trick, bool on)
{
    bool wantMarker = trick.taughtBy ? on : !on;
    if (wantMarker && !player->HasAura(trick.marker))
        player->AddAura(trick.marker, player);
    else if (!wantMarker)
        player->RemoveAurasDueToSpell(trick.marker);
}

// Turning a trick on turns off any other of its kind.
static void EnableTrick(Player* player, BagTrick const& chosen)
{
    for (BagTrick const& trick : kTricks)
        if (trick.harmful == chosen.harmful && &trick != &chosen && IsTrickOn(player, trick))
            SetTrickOn(player, trick, false);

    SetTrickOn(player, chosen, true);
}

// The trick turned on for a kind, if any.
static BagTrick const* ActiveTrick(Unit const* unit, bool harmful)
{
    for (BagTrick const& trick : kTricks)
        if (trick.harmful == harmful && IsTrickOn(unit, trick))
            return &trick;

    return nullptr;
}

// 901170 - Bag of Tricks
class spell_retail_racials_bag_of_tricks : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_bag_of_tricks);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CORROSIVE_VIAL, SPELL_HEALING_VIAL });
    }

    SpellCastResult CheckTarget()
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target)
            target = caster;

        bool harmful = caster->IsValidAttackTarget(target);
        if (!harmful && !caster->IsValidAssistTarget(target))
            return SPELL_FAILED_BAD_TARGETS;

        // Nothing of that kind turned on in the bag.
        if (!ActiveTrick(caster, harmful))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        bool harmful = caster->IsValidAttackTarget(target);
        if (!harmful && !caster->IsValidAssistTarget(target))
            return;

        BagTrick const* trick = ActiveTrick(caster, harmful);
        if (!trick)
            return;

        float ap = std::max(caster->GetTotalAttackPowerValue(BASE_ATTACK), caster->GetTotalAttackPowerValue(RANGED_ATTACK));
        float sp = float(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ALL));
        if (!harmful)
            sp = std::max(sp, float(caster->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_ALL)));
        float power = std::max(ap, sp);

        int32 amount = std::max<int32>(1, int32(power * (harmful ? TRICK_DAMAGE_PCT : TRICK_HEAL_PCT)));
        caster->CastCustomSpell(target, trick->spell, &amount, nullptr, nullptr, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_bag_of_tricks::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_bag_of_tricks::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// The caster's bag, if it's still out.
static Creature* FindBag(Unit* caster)
{
    std::list<Creature*> bags;
    caster->GetCreatureListWithEntryInGrid(bags, NPC_BAG_OF_TRICKS, 50.0f);

    for (Creature* bag : bags)
        if (TempSummon* summon = bag->ToTempSummon())
            if (summon->GetSummonerGUID() == caster->GetGUID())
                return bag;

    return nullptr;
}

// 901176 - Rummage Your Bag
class spell_retail_racials_rummage_your_bag : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_rummage_your_bag);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (Creature* old = FindBag(caster))
            old->DespawnOrUnsummon();

        Position pos = caster->GetNearPosition(1.5f, 0.0f);
        pos.SetOrientation(Position::NormalizeOrientation(caster->GetOrientation() + float(M_PI)));
        caster->SummonCreature(NPC_BAG_OF_TRICKS, pos, TEMPSUMMON_TIMED_DESPAWN, BAG_DURATION_MS);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_rummage_your_bag::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// The bag Rummage Your Bag puts down. Only its owner can reach into it. Like retail: the first page picks harmful or
// helpful tricks, the next lists the ones known, and each trick's page turns it on or off.
class npc_retail_racials_bag_of_tricks : public CreatureScript
{
public:
    npc_retail_racials_bag_of_tricks() : CreatureScript("npc_retail_racials_bag_of_tricks") { }

    enum Pages : uint32
    {
        SENDER_KIND = GOSSIP_SENDER_MAIN + 1,   // action: 1 harmful, 0 helpful
        SENDER_TRICK,                           // action: index in kTricks
        SENDER_ENABLE,
        SENDER_DISABLE,
        SENDER_BACK,
    };

    static bool IsOwner(Player* player, Creature* creature)
    {
        TempSummon* summon = creature->ToTempSummon();
        return summon && summon->GetSummonerGUID() == player->GetGUID();
    }

    static void ShowMain(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Tricks To Harm Your Foes", SENDER_KIND, 1);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Tricks to Help Your Allies", SENDER_KIND, 0);
        SendGossipMenuFor(player, NPC_TEXT_BAG_MAIN, creature);
    }

    static void ShowKind(Player* player, Creature* creature, bool harmful)
    {
        ClearGossipMenuFor(player);
        for (uint32 i = 0; i < std::size(kTricks); ++i)
        {
            BagTrick const& trick = kTricks[i];
            if (trick.harmful != harmful || !KnowsTrick(player, trick))
                continue;

            std::string text = trick.name;
            if (IsTrickOn(player, trick))
                text += " (enabled)";
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, text, SENDER_TRICK, i);
        }
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", SENDER_BACK, 0);
        SendGossipMenuFor(player, harmful ? NPC_TEXT_BAG_HARMFUL : NPC_TEXT_BAG_HELPFUL, creature);
    }

    static void ShowTrick(Player* player, Creature* creature, uint32 index)
    {
        BagTrick const& trick = kTricks[index];
        bool on = IsTrickOn(player, trick);

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, on ? "Enable (enabled)" : "Enable", SENDER_ENABLE, index);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, on ? "Disable" : "Disable (disabled)", SENDER_DISABLE, index);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", SENDER_KIND, trick.harmful ? 1 : 0);
        SendGossipMenuFor(player, trick.text, creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!IsOwner(player, creature))
        {
            CloseGossipMenuFor(player);
            return true;
        }

        ShowMain(player, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (!IsOwner(player, creature))
        {
            CloseGossipMenuFor(player);
            return true;
        }

        switch (sender)
        {
            case SENDER_KIND:
                ShowKind(player, creature, action != 0);
                return true;
            case SENDER_TRICK:
            case SENDER_ENABLE:
            case SENDER_DISABLE:
            {
                if (action >= std::size(kTricks) || !KnowsTrick(player, kTricks[action]))
                    break;

                if (sender == SENDER_ENABLE)
                    EnableTrick(player, kTricks[action]);
                else if (sender == SENDER_DISABLE)
                    SetTrickOn(player, kTricks[action], false);

                ShowTrick(player, creature, action);
                return true;
            }
            case SENDER_BACK:
                ShowMain(player, creature);
                return true;
            default:
                break;
        }

        CloseGossipMenuFor(player);
        return true;
    }
};

// 901177 - Nose For Trouble
class spell_retail_racials_nose_for_trouble : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_nose_for_trouble);

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;   // never runs out; Absorb decides each time
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;

        Unit* victim = GetTarget();
        Unit* attacker = dmgInfo.GetAttacker();
        if (!attacker || attacker == victim || !attacker->IsHostileTo(victim))
            return;

        if (!_seen.insert(attacker->GetGUID()).second)
            return;

        absorbAmount = std::min<uint32>(dmgInfo.GetDamage(), victim->CountPctFromMaxHealth(NOSE_FOR_TROUBLE_PCT));
    }

    void Forget(AuraEffect const* /*aurEff*/)
    {
        if (!_seen.empty() && !GetTarget()->IsInCombat())
            _seen.clear();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_retail_racials_nose_for_trouble::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_retail_racials_nose_for_trouble::Absorb, EFFECT_0);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_nose_for_trouble::Forget, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    std::unordered_set<ObjectGuid> _seen;
};

// ---------------------------------------------------------------------------------------------------------------
// Make Camp, Camping, Return to Camp

enum VulperaCamp
{
    SPELL_MAKE_CAMP      = 901190,
    SPELL_CAMPING        = 901191,
    SPELL_RETURN_TO_CAMP = 901192,
    SPELL_CAMP_DUST      = 901193,

    GO_CAMP_CAMPFIRE     = 901190,
    GO_CAMP_PACK         = 901191,
    GO_CAMP_TENT         = 901192,
    NPC_CAMP_DUST        = 901194,
    NPC_TEXT_CAMP_PACK   = 901185,
};

static constexpr float CAMP_REST_RANGE = 12.0f;
static constexpr uint32 CAMP_DURATION_MS = 10 * MINUTE * IN_MILLISECONDS;
static constexpr Milliseconds CAMP_TELEPORT_DELAY = 500ms;   // the screen fades to black first
static constexpr float PACK_LIFT = -0.04f;                   // settles the pack on the ground once it lies down
static constexpr Milliseconds CAMP_DUST_LEAD = 1200ms;       // the camp appears as its dust settles
static constexpr float DUST_SCALE_TENT = 1.4f;
static constexpr float DUST_SCALE_CAMPFIRE = 1.0f;
static constexpr float DUST_SCALE_PACK = 0.6f;

// Where the Vulpera's camp is (saved), and the camp that's up now.
struct VulperaCampData : public DataMap::Base
{
    bool loaded = false;
    bool saved = false;
    uint32 mapId = 0;
    Position pos;

    std::vector<ObjectGuid> objects;   // the tent, campfire and pack
    Position upAt;
    bool restingHere = false;
    bool buildOnArrival = false;
    uint32 generation = 0;            // which camp is going up
};

static VulperaCampData* CampData(Player* player)
{
    VulperaCampData* data = player->CustomData.GetDefault<VulperaCampData>("RetailRacialsCamp");
    if (!data->loaded)
    {
        data->loaded = true;
        if (QueryResult result = CharacterDatabase.Query("SELECT `map`, `x`, `y`, `z`, `o` FROM `retail_racials_camp` WHERE `guid` = {}",
            player->GetGUID().GetCounter()))
        {
            Field* fields = result->Fetch();
            data->saved = true;
            data->mapId = fields[0].Get<uint32>();
            data->pos.Relocate(fields[1].Get<float>(), fields[2].Get<float>(), fields[3].Get<float>(), fields[4].Get<float>());
        }
    }

    return data;
}

static void SaveCamp(Player* player, VulperaCampData* data)
{
    data->saved = true;
    data->mapId = player->GetMapId();
    data->pos.Relocate(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetOrientation());
    CharacterDatabase.Execute("REPLACE INTO `retail_racials_camp` (`guid`, `map`, `x`, `y`, `z`, `o`) VALUES ({}, {}, {}, {}, {}, {})",
        player->GetGUID().GetCounter(), data->mapId, data->pos.GetPositionX(), data->pos.GetPositionY(), data->pos.GetPositionZ(),
        data->pos.GetOrientation());
}

static bool InCapital(Player* player)
{
    AreaTableEntry const* zone = sAreaTableStore.LookupEntry(player->GetZoneId());
    return zone && (zone->flags & AREA_FLAG_CAPITAL);
}

static void StopCampResting(Player* player, VulperaCampData* data)
{
    if (data->restingHere && !InCapital(player))
        player->RemoveRestFlag(REST_FLAG_IN_CITY);
    data->restingHere = false;
}

static void PackUpCamp(Player* player, VulperaCampData* data)
{
    for (ObjectGuid const& guid : data->objects)
        if (GameObject* object = ObjectAccessor::GetGameObject(*player, guid))
            object->DespawnOrUnsummon();
    data->objects.clear();

    StopCampResting(player, data);
}

// The camp at the saved spot: the tent behind, its entrance where the Vulpera stood; the campfire in front; the pack
// beside it.
static void BuildCamp(Player* player)
{
    VulperaCampData* data = CampData(player);
    if (!data->saved || player->GetMapId() != data->mapId)
        return;

    player->RemoveAurasDueToSpell(SPELL_CAMPING);   // packs up any camp still out
    PackUpCamp(player, data);

    Position const& at = data->pos;
    float o = at.GetOrientation();
    auto place = [&](float distance, float angle) -> Position
    {
        Position p(at.GetPositionX() + distance * std::cos(o + angle), at.GetPositionY() + distance * std::sin(o + angle), at.GetPositionZ(), o);
        p.m_positionZ = player->GetMap()->GetHeight(player->GetPhaseMask(), p.GetPositionX(), p.GetPositionY(), at.GetPositionZ() + 2.0f);
        if (p.m_positionZ <= INVALID_HEIGHT)
            p.m_positionZ = at.GetPositionZ();
        return p;
    };

    Position tent = place(2.5f, float(M_PI));
    Position fire = place(3.0f, 0.0f);
    Position pack = place(3.0f, 0.75f);
    pack.SetOrientation(Position::NormalizeOrientation(o + float(M_PI)));

    // The pack's model stands upright around its middle; tip it onto its back (90 degrees about its own Y axis) so it
    // lies on the ground, and lift it by what's then below its origin.
    float packHalfYaw = pack.GetOrientation() / 2.0f;
    float const tip = std::sqrt(0.5f);
    G3D::Quat packRotation(-std::sin(packHalfYaw) * tip, std::cos(packHalfYaw) * tip, std::sin(packHalfYaw) * tip, std::cos(packHalfYaw) * tip);
    pack.m_positionZ += PACK_LIFT;

    struct Piece { uint32 entry; Position pos; G3D::Quat rotation; float dustScale; };
    std::vector<Piece> pieces =
    {
        { GO_CAMP_TENT,     tent, G3D::Quat(0.0f, 0.0f, 0.0f, 0.0f), DUST_SCALE_TENT },
        { GO_CAMP_CAMPFIRE, fire, G3D::Quat(0.0f, 0.0f, 0.0f, 0.0f), DUST_SCALE_CAMPFIRE },
        { GO_CAMP_PACK,     pack, packRotation,                      DUST_SCALE_PACK },
    };

    // The dust goes up first, bigger at the tent and smaller at the pack...
    for (Piece const& piece : pieces)
        if (TempSummon* dust = player->SummonCreature(NPC_CAMP_DUST, piece.pos, TEMPSUMMON_TIMED_DESPAWN, 3500))
        {
            dust->SetObjectScale(piece.dustScale);
            dust->CastSpell(dust, SPELL_CAMP_DUST, true);
        }

    // ...and the camp appears as it settles.
    uint32 generation = ++data->generation;
    ObjectGuid guid = player->GetGUID();
    uint32 mapId = player->GetMapId();
    Position campAt = at;
    player->m_Events.AddEventAtOffset([player, guid, generation, mapId, campAt, pieces]()
    {
        if (!player->IsInWorld() || player->GetGUID() != guid || player->GetMapId() != mapId)
            return;

        VulperaCampData* data = CampData(player);
        if (data->generation != generation)   // another camp went up since
            return;

        for (Piece const& piece : pieces)
            if (GameObject* object = player->SummonGameObject(piece.entry, piece.pos.GetPositionX(), piece.pos.GetPositionY(),
                piece.pos.GetPositionZ(), piece.pos.GetOrientation(), piece.rotation.x, piece.rotation.y, piece.rotation.z,
                piece.rotation.w, CAMP_DURATION_MS / IN_MILLISECONDS + 5))
                data->objects.push_back(object->GetGUID());

        data->upAt = campAt;
        player->CastSpell(player, SPELL_CAMPING, true);
    }, CAMP_DUST_LEAD);
}

// 901190 - Make Camp
class spell_retail_racials_make_camp : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_make_camp);

    SpellCastResult CheckPlace()
    {
        Unit* caster = GetCaster();
        if (!caster->ToPlayer() || caster->GetMap()->Instanceable() || caster->GetTransport())
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        SaveCamp(player, CampData(player));
        BuildCamp(player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_make_camp::CheckPlace);
        OnEffectHit += SpellEffectFn(spell_retail_racials_make_camp::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901191 - Camping: resting near the tent; the camp goes when it does.
class spell_retail_racials_camping : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_camping);

    void Tick(AuraEffect const* /*aurEff*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        VulperaCampData* data = CampData(player);
        if (data->objects.empty())   // a Camping buff without a camp (e.g. after logging back in)
        {
            Remove();
            return;
        }

        bool nearCamp = player->GetMapId() == data->mapId && player->GetExactDist(&data->upAt) <= CAMP_REST_RANGE;
        if (nearCamp && !player->HasRestFlag(REST_FLAG_IN_CITY))
        {
            player->SetRestFlag(REST_FLAG_IN_CITY);
            data->restingHere = true;
        }
        else if (!nearCamp)
            StopCampResting(player, data);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            PackUpCamp(player, CampData(player));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_camping::Tick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_camping::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// The caravan ride back: the cart (creature 901195, a vehicle) comes along a lane beside the camp with the Vulpera on
// its back, sets them down by the camp, and rolls on out of sight.
static constexpr float RIDE_LANE_OFFSET = 5.0f;     // the lane, to the camp's right
static constexpr float RIDE_LEAD_IN = 16.0f;        // about four seconds of riding
static constexpr float RIDE_ROLL_ON = 16.0f;        // after the Vulpera hops off
static constexpr float CART_BACK = 4.2f;            // from the cart's middle to its back, where the Vulpera sits
static constexpr float CART_SPEED = 4.0f;           // yards a second
static constexpr Milliseconds RIDE_SETTLE = 800ms;  // after a teleport on the same map, for the client to arrive
static constexpr uint32 DISPLAY_INVISIBLE = 11686;   // the Vulpera wears this between leaving and sitting on the cart

enum VulperaRide
{
    NPC_CARAVAN_CART  = 901195,
    POINT_CART_STOP   = 1,
    POINT_CART_GONE   = 2,
};

struct CampRide
{
    Position start, stop, gone, hopOff;
};

static CampRide RideFor(Player* player, Position const& camp)
{
    float o = camp.GetOrientation();
    float dx = std::cos(o), dy = std::sin(o);
    float rx = std::cos(o - float(M_PI) / 2.0f), ry = std::sin(o - float(M_PI) / 2.0f);
    float laneX = camp.GetPositionX() + rx * RIDE_LANE_OFFSET, laneY = camp.GetPositionY() + ry * RIDE_LANE_OFFSET;

    auto ground = [&](float x, float y, float orientation) -> Position
    {
        float z = player->GetMap()->GetHeight(player->GetPhaseMask(), x, y, camp.GetPositionZ() + 2.0f);
        return Position(x, y, z > INVALID_HEIGHT ? z : camp.GetPositionZ(), orientation);
    };

    CampRide ride;
    // The cart stops with its back level with the camp.
    float stopX = laneX + dx * CART_BACK, stopY = laneY + dy * CART_BACK;
    ride.start = ground(stopX - dx * RIDE_LEAD_IN, stopY - dy * RIDE_LEAD_IN, o);
    ride.stop = ground(stopX, stopY, o);
    ride.gone = ground(stopX + dx * RIDE_ROLL_ON, stopY + dy * RIDE_ROLL_ON, o);
    float hopX = laneX - dx * 1.5f, hopY = laneY - dy * 1.5f;
    ride.hopOff = ground(hopX, hopY, std::atan2(camp.GetPositionY() - hopY, camp.GetPositionX() - hopX));
    return ride;
}

struct npc_retail_racials_caravan_cart : public NullCreatureAI
{
    npc_retail_racials_caravan_cart(Creature* creature) : NullCreatureAI(creature) { }

    ObjectGuid rider;
    CampRide ride;

    void Roll()
    {
        me->GetMotionMaster()->MovePoint(POINT_CART_STOP, ride.stop, FORCED_MOVEMENT_WALK, CART_SPEED);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_CART_STOP)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, rider))
                if (player->GetVehicleBase() == me)
                    player->ExitVehicle(&ride.hopOff);

            me->m_Events.AddEventAtOffset([this]()
            {
                me->GetMotionMaster()->MovePoint(POINT_CART_GONE, ride.gone, FORCED_MOVEMENT_WALK, CART_SPEED);
            }, 600ms);
        }
        else if (id == POINT_CART_GONE)
            me->DespawnOrUnsummon();
    }
};

static void StartCampRide(Player* player)
{
    VulperaCampData* data = CampData(player);
    if (!data->saved || player->GetMapId() != data->mapId || !player->IsAlive())
    {
        player->RestoreDisplayId();
        return;
    }

    CampRide ride = RideFor(player, data->pos);
    TempSummon* cart = player->SummonCreature(NPC_CARAVAN_CART, ride.start, TEMPSUMMON_TIMED_DESPAWN, 30000);
    if (!cart)
    {
        player->RestoreDisplayId();
        return;
    }

    auto* ai = dynamic_cast<npc_retail_racials_caravan_cart*>(cart->AI());
    if (!ai)
    {
        cart->DespawnOrUnsummon();
        player->RestoreDisplayId();
        return;
    }

    ai->rider = player->GetGUID();
    ai->ride = ride;

    player->RemoveAurasByType(SPELL_AURA_MOUNTED);
    player->EnterVehicle(cart, 0);

    // Seen again once seated.
    ObjectGuid guid = player->GetGUID();
    player->m_Events.AddEventAtOffset([player, guid]()
    {
        if (player->IsInWorld() && player->GetGUID() == guid)
            player->RestoreDisplayId();
    }, 400ms);
    cart->m_Events.AddEventAtOffset([cart]()
    {
        if (auto* cartAI = dynamic_cast<npc_retail_racials_caravan_cart*>(cart->AI()))
            cartAI->Roll();
    }, 300ms);
}

// Both ways into the ride: the camp goes up as the Vulpera arrives, and they come in on the cart.
static void ArriveAtCamp(Player* player)
{
    BuildCamp(player);
    StartCampRide(player);
}

// 901192 - Return to Camp
class spell_retail_racials_return_to_camp : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_return_to_camp);

    SpellCastResult CheckCamp()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_DONT_REPORT;

        if (player->GetMap()->IsBattlegroundOrArena())
            return SPELL_FAILED_NOT_HERE;

        if (!CampData(player)->saved)
        {
            player->GetSession()->SendAreaTriggerMessage("You haven't made a camp yet.");
            return SPELL_FAILED_DONT_REPORT;
        }

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        ObjectGuid guid = player->GetGUID();
        player->m_Events.AddEventAtOffset([player, guid]()
        {
            if (!player->IsInWorld() || player->GetGUID() != guid)
                return;

            VulperaCampData* data = CampData(player);
            if (!data->saved)
                return;

            bool sameMap = player->GetMapId() == data->mapId;
            data->buildOnArrival = !sameMap;

            // Arrive where the cart's ride begins; on another map, that's worked out from the camp itself.
            Position to = data->pos;
            if (sameMap)
                to = RideFor(player, data->pos).start;

            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            player->SetDisplayId(DISPLAY_INVISIBLE);   // unseen until seated on the cart
            if (!player->TeleportTo(data->mapId, to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), to.GetOrientation()))
            {
                data->buildOnArrival = false;
                player->RestoreDisplayId();
                return;
            }

            if (sameMap)
                player->m_Events.AddEventAtOffset([player, guid]()
                {
                    if (player->IsInWorld() && player->GetGUID() == guid)
                        ArriveAtCamp(player);
                }, RIDE_SETTLE);
        }, CAMP_TELEPORT_DELAY);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_return_to_camp::CheckCamp);
        OnEffectHit += SpellEffectFn(spell_retail_racials_return_to_camp::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// The Caravaneer's Pack: right-click for its menu. Only its Vulpera can open it. It will hold the Caravan Hyena's
// canopy once that mount is in.
class go_retail_racials_caravaneers_pack : public GameObjectScript
{
public:
    go_retail_racials_caravaneers_pack() : GameObjectScript("go_retail_racials_caravaneers_pack") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        ClearGossipMenuFor(player);
        if (go->GetOwnerGUID() != player->GetGUID())
        {
            CloseGossipMenuFor(player);
            return true;
        }

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Close the pack.", GOSSIP_SENDER_MAIN, 0);
        SendGossipMenuFor(player, NPC_TEXT_CAMP_PACK, go->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* /*go*/, uint32 /*sender*/, uint32 /*action*/) override
    {
        CloseGossipMenuFor(player);
        return true;
    }
};

// Return to Camp to another map: the camp goes up once the Vulpera arrives.
class player_retail_racials_vulpera_camp : public PlayerScript
{
public:
    player_retail_racials_vulpera_camp() : PlayerScript("player_retail_racials_vulpera_camp", { PLAYERHOOK_ON_MAP_CHANGED }) { }

    void OnPlayerMapChanged(Player* player) override
    {
        VulperaCampData* data = player->CustomData.Get<VulperaCampData>("RetailRacialsCamp");
        if (!data || !data->buildOnArrival)
            return;

        data->buildOnArrival = false;

        // From another map they land at the camp itself; step back to where the cart's ride begins, then ride in.
        ObjectGuid guid = player->GetGUID();
        player->m_Events.AddEventAtOffset([player, guid]()
        {
            if (!player->IsInWorld() || player->GetGUID() != guid)
                return;

            VulperaCampData* camp = CampData(player);
            if (!camp->saved || player->GetMapId() != camp->mapId)
            {
                player->RestoreDisplayId();
                return;
            }

            Position start = RideFor(player, camp->pos).start;
            player->NearTeleportTo(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
            player->m_Events.AddEventAtOffset([player, guid]()
            {
                if (player->IsInWorld() && player->GetGUID() == guid)
                    ArriveAtCamp(player);
            }, RIDE_SETTLE);
        }, 200ms);
    }
};

void AddSC_racials_vulpera()
{
    RegisterSpellScript(spell_retail_racials_bag_of_tricks);
    RegisterSpellScript(spell_retail_racials_rummage_your_bag);
    new npc_retail_racials_bag_of_tricks();
    RegisterSpellScript(spell_retail_racials_nose_for_trouble);
    RegisterSpellScript(spell_retail_racials_make_camp);
    RegisterSpellScript(spell_retail_racials_camping);
    RegisterSpellScript(spell_retail_racials_return_to_camp);
    new player_retail_racials_vulpera_camp();
    new go_retail_racials_caravaneers_pack();
    RegisterCreatureAI(npc_retail_racials_caravan_cart);
}
