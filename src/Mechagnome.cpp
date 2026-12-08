/*
 * Mechagnome racials (skill line 801, spells 901110-901116 for now).
 *
 * Skeleton Pinkie is spell data: a rogue's Pick Lock, so it opens locks up to 5 skill per level (400 at 80).
 * Combat Analysis and Emergency Failsafe are scripted here.
 *
 * Not yet: Mastercraft, and Hyper Organic Light Originator.
 */

#include "RetailRacials.h"
#include "SpellHistory.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"

enum MechagnomeRacials
{
    SPELL_COMBAT_ANALYSIS              = 901110,
    SPELL_COMBAT_ANALYSIS_STRENGTH     = 901111,
    SPELL_COMBAT_ANALYSIS_AGILITY      = 901112,
    SPELL_COMBAT_ANALYSIS_INTELLECT    = 901113,
    SPELL_EMERGENCY_FAILSAFE           = 901114,
    SPELL_EMERGENCY_FAILSAFE_HEAL      = 901115,
};

static constexpr uint32 COMBAT_ANALYSIS_STACKS[] =
    { SPELL_COMBAT_ANALYSIS_STRENGTH, SPELL_COMBAT_ANALYSIS_AGILITY, SPELL_COMBAT_ANALYSIS_INTELLECT };
static constexpr int32 EMERGENCY_FAILSAFE_HEALTH_PCT = 20;
static constexpr Milliseconds EMERGENCY_FAILSAFE_COOLDOWN = 150s;

// 901110 - Combat Analysis: every 5 sec in combat, one more stack of +5 primary stat (up to 10); out of combat, one
// stack fewer. The primary stat is whichever of Strength, Agility and Intellect is highest when the first stack lands.
class spell_retail_racials_combat_analysis : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_combat_analysis);

    static Aura* FindStacks(Unit* owner)
    {
        for (uint32 spellId : COMBAT_ANALYSIS_STACKS)
            if (Aura* aura = owner->GetAura(spellId))
                return aura;
        return nullptr;
    }

    static uint32 PrimaryStatStacks(Unit* owner)
    {
        float strength = owner->GetStat(STAT_STRENGTH);
        float agility = owner->GetStat(STAT_AGILITY);
        float intellect = owner->GetStat(STAT_INTELLECT);
        if (intellect > strength && intellect > agility)
            return SPELL_COMBAT_ANALYSIS_INTELLECT;
        return agility > strength ? SPELL_COMBAT_ANALYSIS_AGILITY : SPELL_COMBAT_ANALYSIS_STRENGTH;
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetUnitOwner();
        if (!owner || !owner->IsAlive())
            return;

        Aura* stacks = FindStacks(owner);
        if (owner->IsInCombat())
        {
            if (!stacks)
                owner->CastSpell(owner, PrimaryStatStacks(owner), true);
            else if (stacks->GetStackAmount() < stacks->GetSpellInfo()->StackAmount)
                stacks->ModStackAmount(1);
        }
        else if (stacks)
            stacks->ModStackAmount(-1);     // removes the aura at 0
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* owner = GetUnitOwner())
            for (uint32 spellId : COMBAT_ANALYSIS_STACKS)
                owner->RemoveAurasDueToSpell(spellId);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_combat_analysis::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_combat_analysis::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901114 - Emergency Failsafe: a hit that leaves you alive but below 20% health heals you for 15% of your maximum
// health (901115), at most once every 2.5 min.
class unit_retail_racials_emergency_failsafe : public UnitScript
{
public:
    unit_retail_racials_emergency_failsafe() : UnitScript("unit_retail_racials_emergency_failsafe", true, { UNITHOOK_ON_DAMAGE }) { }

    void OnDamage(Unit* /*attacker*/, Unit* victim, uint32& damage) override
    {
        Player* player = victim ? victim->ToPlayer() : nullptr;
        if (!player || !damage || !player->IsAlive() || !player->HasAura(SPELL_EMERGENCY_FAILSAFE))
            return;

        uint32 health = player->GetHealth();
        if (damage >= health || player->GetSpellHistory()->HasCooldown(SPELL_EMERGENCY_FAILSAFE_HEAL))
            return;

        uint32 threshold = player->CountPctFromMaxHealth(EMERGENCY_FAILSAFE_HEALTH_PCT);
        if (health - damage >= threshold)
            return;

        player->CastSpell(player, SPELL_EMERGENCY_FAILSAFE_HEAL, true);
        player->GetSpellHistory()->AddCooldown(SPELL_EMERGENCY_FAILSAFE_HEAL, 0, EMERGENCY_FAILSAFE_COOLDOWN);
    }
};

void AddSC_racials_mechagnome()
{
    RegisterSpellScript(spell_retail_racials_combat_analysis);
    new unit_retail_racials_emergency_failsafe();
}
