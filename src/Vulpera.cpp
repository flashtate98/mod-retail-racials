/*
 * Vulpera racials (skill line 807, spells 901170-901177, beside the user's passive 900160 Fire Resistance).
 *
 * Bag of Tricks (901170) throws the Vulpera's chosen trick at the target: a harmful trick at an enemy for 60% of their
 * attack power or spell power, whichever is higher, snaring it by 80% for 4 sec, or a helpful trick at an ally,
 * healing it for 90% and speeding it by 20% for 4 sec. Every Vulpera knows Corrosive Vial (901171) and Healing Vial
 * (901172); more tricks can be added to kTricks, each with the spell that teaches it.
 *
 * Rummage Your Bag (901176) puts the bag (creature 901170) down in front of the Vulpera. Its menu lists the tricks
 * they know and sets the one to use in each slot. The choice is a hidden aura (901173 for Corrosive Vial, 901174 for
 * Healing Vial), so it's saved with the character and kept through death; with none, the starting tricks are used.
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
    NPC_TEXT_BAG_OF_TRICKS = 901170,
};

static constexpr float TRICK_DAMAGE_PCT = 0.60f;
static constexpr float TRICK_HEAL_PCT = 0.90f;
static constexpr uint32 BAG_DURATION_MS = 60000;
static constexpr int32 NOSE_FOR_TROUBLE_PCT = 5;

struct BagTrick
{
    uint32 spell;       // what Bag of Tricks throws
    uint32 marker;      // the hidden aura that marks it as chosen
    bool harmful;
    uint32 taughtBy;    // the spell a Vulpera learns for it; 0 for the starting tricks
    char const* name;
};

static BagTrick const kTricks[] =
{
    { SPELL_CORROSIVE_VIAL, SPELL_TRICK_CORROSIVE, true,  0, "Corrosive Vial" },
    { SPELL_HEALING_VIAL,   SPELL_TRICK_HEALING,   false, 0, "Healing Vial" },
};

static bool KnowsTrick(Unit const* unit, BagTrick const& trick)
{
    if (!trick.taughtBy)
        return true;

    Player const* player = unit->ToPlayer();
    return player && player->HasSpell(trick.taughtBy);
}

// The trick in use for a slot: the one chosen, or else the slot's starting trick.
static BagTrick const* ActiveTrick(Unit const* unit, bool harmful)
{
    BagTrick const* fallback = nullptr;
    for (BagTrick const& trick : kTricks)
    {
        if (trick.harmful != harmful)
            continue;
        if (unit->HasAura(trick.marker) && KnowsTrick(unit, trick))
            return &trick;
        if (!fallback && !trick.taughtBy)
            fallback = &trick;
    }

    return fallback;
}

static void ChooseTrick(Player* player, BagTrick const& chosen)
{
    for (BagTrick const& trick : kTricks)
        if (trick.harmful == chosen.harmful && trick.marker != chosen.marker)
            player->RemoveAurasDueToSpell(trick.marker);

    if (!player->HasAura(chosen.marker))
        player->AddAura(chosen.marker, player);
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

        if (!caster->IsValidAttackTarget(target) && !caster->IsValidAssistTarget(target))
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

// The bag Rummage Your Bag puts down. Only its owner can reach into it.
class npc_retail_racials_bag_of_tricks : public CreatureScript
{
public:
    npc_retail_racials_bag_of_tricks() : CreatureScript("npc_retail_racials_bag_of_tricks") { }

    static constexpr uint32 ACTION_CLOSE = 1000;

    static bool IsOwner(Player* player, Creature* creature)
    {
        TempSummon* summon = creature->ToTempSummon();
        return summon && summon->GetSummonerGUID() == player->GetGUID();
    }

    static void ShowTricks(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);

        for (bool harmful : { true, false })
        {
            BagTrick const* active = ActiveTrick(player, harmful);
            for (uint32 i = 0; i < std::size(kTricks); ++i)
            {
                BagTrick const& trick = kTricks[i];
                if (trick.harmful != harmful || !KnowsTrick(player, trick))
                    continue;

                std::string text = std::string(harmful ? "Harmful: " : "Helpful: ") + trick.name;
                if (&trick == active)
                    text += " (in use)";
                AddGossipItemFor(player, harmful ? GOSSIP_ICON_BATTLE : GOSSIP_ICON_INTERACT_1, text, GOSSIP_SENDER_MAIN, i);
            }
        }

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Close the bag.", GOSSIP_SENDER_MAIN, ACTION_CLOSE);
        SendGossipMenuFor(player, NPC_TEXT_BAG_OF_TRICKS, creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!IsOwner(player, creature))
        {
            CloseGossipMenuFor(player);
            return true;
        }

        ShowTricks(player, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        if (!IsOwner(player, creature) || action == ACTION_CLOSE || action >= std::size(kTricks))
        {
            CloseGossipMenuFor(player);
            if (IsOwner(player, creature))
                creature->DespawnOrUnsummon();
            return true;
        }

        BagTrick const& trick = kTricks[action];
        if (KnowsTrick(player, trick))
            ChooseTrick(player, trick);

        ShowTricks(player, creature);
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
