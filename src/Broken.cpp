/*
 * Broken racials (skill line 805, spells 901150-901153, beside the user's passives 900190-900192).
 *
 * Spirit of Nobundo (901150) is a 6 sec channel that pulses 901152 every second: the pulse heals the Broken for 4% of
 * her maximum health and allies within 10 yards for a third as much, and gives each Elemental Ward (901153, spell
 * data). The amounts are set here, from her health; spell_bonus_data keeps spell power out of them.
 */

#include "RetailRacials.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "Unit.h"

enum BrokenSpells
{
    SPELL_SPIRIT_OF_NOBUNDO_PULSE = 901152,
};

static constexpr float NOBUNDO_SELF_PCT = 4.0f;            // of her maximum health, each second
static constexpr float NOBUNDO_ALLY_SHARE = 1.0f / 3.0f;   // of her own heal

// 901152 - Spirit of Nobundo, its pulse.
class spell_retail_racials_spirit_of_nobundo_pulse : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_spirit_of_nobundo_pulse);

    void SetHeal(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        float heal = caster->CountPctFromMaxHealth(NOBUNDO_SELF_PCT);
        if (target != caster)
            heal *= NOBUNDO_ALLY_SHARE;

        SetEffectValue(std::max<int32>(1, int32(heal)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_spirit_of_nobundo_pulse::SetHeal, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

void AddSC_racials_broken()
{
    RegisterSpellScript(spell_retail_racials_spirit_of_nobundo_pulse);
}
