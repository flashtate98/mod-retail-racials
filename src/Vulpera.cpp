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
 * Nose For Trouble (901177): the first damage each enemy deals to the Vulpera is reduced by 5% of their maximum
 * health. It forgets those enemies once the Vulpera is out of combat.
 */

#include "CreatureScript.h"
#include "Player.h"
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

void AddSC_racials_vulpera()
{
    RegisterSpellScript(spell_retail_racials_bag_of_tricks);
    RegisterSpellScript(spell_retail_racials_rummage_your_bag);
    new npc_retail_racials_bag_of_tricks();
    RegisterSpellScript(spell_retail_racials_nose_for_trouble);
}
