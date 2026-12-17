/*
 * Dracthyr racials (races 20 and 21, skill line 810, spells 901220-901225; their Visage toggle is the user's 372014,
 * mod-retail-customization's TwoForms.ToggleSpell).
 *
 * Wing Buffet (901220), Tail Swipe (901221) and Awakened (901223) are spell data. Chosen Identity (901222) is in
 * FormToggles.cpp, with the Worgen's Calm the Wolf.
 *
 * Visage (901225): Retail's Visage regeneration (372014 there; that ID is our Visage toggle). A passive party aura
 * (40 yards) on every Dracthyr that heals 2% of maximum health every 2 sec, out of combat. It reaches the party only
 * while its Dracthyr is in the Visage, and heals no one in combat.
 */

#include "RetailRacials.h"
#include "SpellAuraEffects.h"

namespace
{
    constexpr uint32 ALTERED_FORM_FLAG2 = 0x00080000;     // UNIT_FLAG2_ALTERED_FORM (the FlashWOW core): the Visage

    bool InVisage(Unit const* unit)
    {
        return unit && unit->HasFlag(UNIT_FIELD_FLAGS_2, ALTERED_FORM_FLAG2);
    }
}

// 901225 - Visage: the party regeneration.
class spell_retail_racials_visage_regeneration : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_visage_regeneration);

    // The party gets it while its Dracthyr is in the Visage (the area aura is checked about once a second).
    bool CheckAreaTarget(Unit* /*target*/)
    {
        return InVisage(GetCaster());
    }

    // Out of combat only; and not on the Dracthyr's own aura while it isn't in the Visage.
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->IsInCombat() || !InVisage(GetCaster()) || target->IsFullHealth())
            PreventDefaultAction();
    }

    void Register() override
    {
        DoCheckAreaTarget += AuraCheckAreaTargetFn(spell_retail_racials_visage_regeneration::CheckAreaTarget);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_visage_regeneration::HandlePeriodic, EFFECT_0,
            SPELL_AURA_OBS_MOD_HEALTH);
    }
};

void AddSC_racials_dracthyr()
{
    RegisterSpellScript(spell_retail_racials_visage_regeneration);
}
