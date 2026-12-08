/*
 * The retail racials added to the original ten races (spells 901060-901069), each in its race's own racial skill line.
 *
 * Might of the Mountain (Dwarf), Brawn (Tauren), Nimble Fingers (Gnome) and Arcane Acuity (Blood Elf) are spell data.
 * No Place Like Home (Human), Touch of Elune (Night Elf) and Touch of the Grave (Forsaken) need the scripts below.
 */

#include "RetailRacials.h"
#include "SpellHistory.h"
#include "GameTime.h"
#include "SpellAuraEffects.h"
#include "Timer.h"
#include <algorithm>
#include <ctime>

enum VanillaRaceRacialSpells
{
    SPELL_HEARTHSTONE              = 8690,
    SPELL_NO_PLACE_LIKE_HOME       = 901060, // EFFECT_0 amount: seconds taken off the Hearthstone cooldown
    SPELL_TOUCH_OF_ELUNE           = 901063, // passive, ticks every minute
    SPELL_TOUCH_OF_ELUNE_NIGHT     = 901064, // Haste +1%
    SPELL_TOUCH_OF_ELUNE_DAY       = 901065, // critical strike chance +1%
    SPELL_TOUCH_OF_THE_GRAVE_DRAIN = 901068,
};

// Day runs from 6:00 to 19:00, server time (the clock the client's sky follows).
static constexpr int ELUNE_DAY_START_HOUR = 6;
static constexpr int ELUNE_DAY_END_HOUR = 19;

// Touch of the Grave: Max(attack power x 1.25, spell power) x 0.25, as damage and as healing.
static constexpr float TOUCH_OF_THE_GRAVE_AP = 1.25f;
static constexpr float TOUCH_OF_THE_GRAVE_PCT = 0.25f;

// 8690 - Hearthstone, for No Place Like Home: 5 min shorter, and a spare use. The spare is spent first (the
// Hearthstone is ready again at once) and comes back 25 min later; while it's away, the Hearthstone takes its
// shortened cooldown as usual.
class spell_retail_racials_no_place_like_home : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_no_place_like_home);

    void HandleAfterCast()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        AuraEffect const* racial = player->GetAuraEffect(SPELL_NO_PLACE_LIKE_HOME, EFFECT_0);
        if (!racial)
            return;

        int32 reductionMs = racial->GetAmount() * IN_MILLISECONDS;
        uint64 now = GameTime::GetGameTimeMS().count();
        uint64& spareReadyAt = player->CustomData.GetDefault<SpareCharge>("RetailRacialsHearthSpare")->readyAt;

        if (spareReadyAt <= now)
        {
            spareReadyAt = now + (HEARTHSTONE_COOLDOWN_MS - reductionMs);
            player->GetSpellHistory()->ResetCooldown(SPELL_HEARTHSTONE, true);
            return;
        }

        player->GetSpellHistory()->ModifyCooldown(SPELL_HEARTHSTONE, -reductionMs);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_retail_racials_no_place_like_home::HandleAfterCast);
    }

    struct SpareCharge : public DataMap::Base
    {
        uint64 readyAt = 0;
    };

    static constexpr int32 HEARTHSTONE_COOLDOWN_MS = 30 * MINUTE * IN_MILLISECONDS;
};

// 901063 - Touch of Elune: keep the night or the day bonus up, whichever fits the hour.
class spell_retail_racials_touch_of_elune : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_touch_of_elune);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOUCH_OF_ELUNE_NIGHT, SPELL_TOUCH_OF_ELUNE_DAY });
    }

    static bool IsDay()
    {
        std::tm local = Acore::Time::TimeBreakdown(GameTime::GetGameTime().count());
        return local.tm_hour >= ELUNE_DAY_START_HOUR && local.tm_hour < ELUNE_DAY_END_HOUR;
    }

    void Refresh()
    {
        Unit* target = GetTarget();
        uint32 wanted = IsDay() ? SPELL_TOUCH_OF_ELUNE_DAY : SPELL_TOUCH_OF_ELUNE_NIGHT;
        uint32 other = wanted == SPELL_TOUCH_OF_ELUNE_DAY ? SPELL_TOUCH_OF_ELUNE_NIGHT : SPELL_TOUCH_OF_ELUNE_DAY;
        target->RemoveAurasDueToSpell(other);
        if (!target->HasAura(wanted))
            target->CastSpell(target, wanted, true);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) { Refresh(); }
    void HandlePeriodic(AuraEffect const* /*aurEff*/) { Refresh(); }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_TOUCH_OF_ELUNE_DAY);
        GetTarget()->RemoveAurasDueToSpell(SPELL_TOUCH_OF_ELUNE_NIGHT);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_retail_racials_touch_of_elune::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_touch_of_elune::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_touch_of_elune::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901067 - Touch of the Grave: drain whoever you damaged (20%, once per 15 sec; spell_proc).
class spell_retail_racials_touch_of_the_grave : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_touch_of_the_grave);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOUCH_OF_THE_GRAVE_DRAIN });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        Unit* victim = eventInfo.GetActionTarget();
        if (!victim || victim == caster || !victim->IsAlive())
            return;

        float ap = caster->GetTotalAttackPowerValue(BASE_ATTACK) * TOUCH_OF_THE_GRAVE_AP;
        float sp = float(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
        int32 amount = int32(std::max(ap, sp) * TOUCH_OF_THE_GRAVE_PCT);
        if (amount <= 0)
            return;

        caster->CastCustomSpell(victim, SPELL_TOUCH_OF_THE_GRAVE_DRAIN, &amount, &amount, nullptr, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_retail_racials_touch_of_the_grave::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

void AddSC_racials_vanilla_races()
{
    RegisterSpellScript(spell_retail_racials_no_place_like_home);
    RegisterSpellScript(spell_retail_racials_touch_of_elune);
    RegisterSpellScript(spell_retail_racials_touch_of_the_grave);
}
