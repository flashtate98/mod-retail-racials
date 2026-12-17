/*
 * Dracthyr racials (races 20 and 21, skill line 810, spells 901220-901227; their Visage toggle is the user's 372014,
 * mod-retail-customization's TwoForms.ToggleSpell).
 *
 * Wing Buffet (901220), Tail Swipe (901221) and Awakened (901223) are spell data. Chosen Identity (901222) is in
 * FormToggles.cpp, with the Worgen's Calm the Wolf.
 *
 * Visage (901225): Retail's Visage regeneration (372014 there; that ID is our Visage toggle). A passive party aura
 * (40 yards) on every Dracthyr that heals 2% of maximum health every 2 sec, out of combat. It reaches the party only
 * while its Dracthyr is in the Visage, and heals no one in combat.
 *
 * Glide (901226): only while falling. Its aura (901227) slows the fall and ends on landing; Forward Thrust (901204,
 * Pterrordax Swoop's) launches forward at the glide's speed. The FlashWOW client casts Glide for the jump key while
 * falling, steers the glide and plays the dragon's glide (1694) while the aura is up (xlclient, InputControl_Scripts.cpp
 * and Unit_C.cpp). With Chosen Identity on, landing out of combat brings the Visage back.
 */

#include "RetailRacials.h"
#include "SpellAuraEffects.h"

namespace
{
    enum DracthyrRacials
    {
        SPELL_GLIDE         = 901226,
        SPELL_GLIDE_AURA    = 901227,
        SPELL_FORWARD_THRUST = 901204,      // Zandalari.cpp's
    };

    constexpr int32 GLIDE_GRACE_MS = 500;               // the launch takes a moment to leave the ground
    constexpr Milliseconds VISAGE_AFTER_LANDING = 250ms;
    constexpr uint32 FALLING_FLAGS = MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR;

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

// 901226 - Glide
class spell_retail_racials_glide : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_glide);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GLIDE_AURA, SPELL_FORWARD_THRUST });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (caster->IsMounted())
            return SPELL_FAILED_NOT_MOUNTED;
        if (caster->HasAuraType(SPELL_AURA_FLY) || caster->IsFlying())
            return SPELL_FAILED_NOT_FLYING;
        if (!caster->HasUnitMovementFlag(FALLING_FLAGS))
            return SPELL_FAILED_NOT_ON_GROUND;
        if (caster->HasAura(SPELL_GLIDE_AURA))
            return SPELL_FAILED_DONT_REPORT;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_GLIDE_AURA, true);
        caster->CastSpell(caster, SPELL_FORWARD_THRUST, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_glide::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_glide::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901227 - Glide's aura: ends on landing (or in water); then, with Chosen Identity on, the Visage.
class spell_retail_racials_glide_aura : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_glide_aura);

    void CheckLanded(AuraEffect const* aurEff)
    {
        // The aura doesn't expire, so the grace is counted in ticks (every 250 ms)
        if (aurEff->GetAmplitude() > 0 && int32(aurEff->GetTickNumber()) * aurEff->GetAmplitude() < GLIDE_GRACE_MS)
            return;

        if (!GetTarget()->HasUnitMovementFlag(FALLING_FLAGS))
            Remove();
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            RetailRacialsReturnToAlteredForm(player, VISAGE_AFTER_LANDING);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_glide_aura::CheckLanded, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_glide_aura::AfterRemove, EFFECT_0, SPELL_AURA_FEATHER_FALL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_racials_dracthyr()
{
    RegisterSpellScript(spell_retail_racials_visage_regeneration);
    RegisterSpellScript(spell_retail_racials_glide);
    RegisterSpellScript(spell_retail_racials_glide_aura);
}
