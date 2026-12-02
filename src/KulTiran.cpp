/*
 * Kul Tiran racials (skill line 790, spells 901010-901019).
 *
 * Haymaker, Child of the Sea, Rime of the Ancient Mariner and Jack of All Trades are spell data (Haymaker's
 * attack power share is in spell_bonus_data; Jack of All Trades' last eight professions are three hidden spells
 * linked in spell_linked_spell). Brush It Off's heal needs the script below.
 */

#include "RetailRacials.h"
#include "SpellAuraEffects.h"
#include <algorithm>

enum KulTiranRacialSpells
{
    SPELL_BRUSH_IT_OFF      = 901011,
    SPELL_BRUSH_IT_OFF_HEAL = 901012, // 2 ticks, 2 sec apart
};

// 901011 - Brush It Off: when you take damage, heal for 2% of it over 4 sec. Retail's 1% versatility is the
// spell's other two effects (1% damage and healing done). Damage taken while the heal is running adds to what is
// left of it, so nothing is lost to the refresh.
class spell_retail_racials_brush_it_off : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_brush_it_off);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BRUSH_IT_OFF_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        // 2% of a small hit is a fraction of a point (15 damage heals 0.3), so fractions are kept until they add up
        // to at least one point per tick.
        _pending += float(eventInfo.GetDamageInfo()->GetDamage()) * aurEff->GetAmount() / 100.0f;

        Unit* target = GetTarget();
        float total = _pending;
        if (AuraEffect const* running = target->GetAuraEffect(SPELL_BRUSH_IT_OFF_HEAL, EFFECT_0))
            total += float(running->GetAmount() * std::max<int32>(0, running->GetTotalTicks() - int32(running->GetTickNumber())));

        int32 const perTick = int32(total / 2.0f);
        if (perTick < 1)
            return;

        _pending = 0.0f;
        target->CastCustomSpell(SPELL_BRUSH_IT_OFF_HEAL, SPELLVALUE_BASE_POINT0, perTick, target, true, nullptr, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_retail_racials_brush_it_off::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_retail_racials_brush_it_off::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
    }

    float _pending = 0.0f; // healing owed but not yet a whole point per tick
};

void AddSC_racials_kul_tiran()
{
    RegisterSpellScript(spell_retail_racials_brush_it_off);
}
