/*
 * Pandaren racials (both factions; skill line 794, spells 901050-901053 plus Gourmand, 900100).
 *
 * Quaking Palm and Gourmand are spell data. Bouncy, Epicurean and Inner Peace are markers that the scripts below
 * look for.
 */

#include "RetailRacials.h"
#include "SpellAuraEffects.h"
#include <algorithm>
#include <cstring>

enum PandarenRacialSpells
{
    SPELL_BOUNCY      = 901051,
    SPELL_EPICUREAN   = 901052,
    SPELL_INNER_PEACE = 901053,
};

// Bouncy: half falling damage. Environmental damage is the only self damage, and of that, only falling happens out of
// liquid (drowning, lava and slime all happen in it).
class unit_retail_racials_bouncy : public UnitScript
{
public:
    unit_retail_racials_bouncy() : UnitScript("unit_retail_racials_bouncy", true, { UNITHOOK_ON_DAMAGE }) { } // DealDamage reaches every unit script

    uint32 DealDamage(Unit* /*attacker*/, Unit* victim, uint32 damage, DamageEffectType damagetype) override
    {
        if (damagetype != SELF_DAMAGE || !victim || !victim->IsPlayer() || victim->IsInWater())
            return damage;

        if (AuraEffect const* bouncy = victim->GetAuraEffect(SPELL_BOUNCY, EFFECT_0))
            return damage * uint32(100 - std::min(bouncy->GetAmount(), 100)) / 100;

        return damage;
    }
};

// Epicurean: Well Fed gives twice its bonus. Every food buff is called "Well Fed"; its stat effects are doubled
// from their base amounts, so eating again (which refreshes the buff) never stacks the doubling.
class unit_retail_racials_epicurean : public UnitScript
{
public:
    unit_retail_racials_epicurean() : UnitScript("unit_retail_racials_epicurean", true, { UNITHOOK_ON_AURA_APPLY }) { }

    void OnAuraApply(Unit* unit, Aura* aura) override
    {
        if (!unit->IsPlayer() || !unit->HasAura(SPELL_EPICUREAN))
            return;

        SpellInfo const* spellInfo = aura->GetSpellInfo();
        if (!spellInfo->SpellName[0] || std::strcmp(spellInfo->SpellName[0], "Well Fed") != 0)
            return;

        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            AuraEffect* effect = aura->GetEffect(i);
            if (!effect)
                continue;

            switch (effect->GetAuraType())
            {
                case SPELL_AURA_MOD_STAT:
                case SPELL_AURA_MOD_DAMAGE_DONE:
                case SPELL_AURA_MOD_HEALING_DONE:
                case SPELL_AURA_MOD_ATTACK_POWER:
                case SPELL_AURA_MOD_RANGED_ATTACK_POWER:
                case SPELL_AURA_MOD_RATING:
                case SPELL_AURA_MOD_POWER_REGEN:
                case SPELL_AURA_MOD_RESISTANCE:
                    effect->ChangeAmount(effect->CalculateAmount(aura->GetCaster()) * 2);
                    break;
                default:
                    break;
            }
        }
    }
};

// Inner Peace: rested experience lasts twice as long. Rested points are spent right after this hook, one per point
// of bonus; topping the pool up by half of what will be spent (never more than the pool itself) halves the cost.
class player_retail_racials_inner_peace : public PlayerScript
{
public:
    player_retail_racials_inner_peace() : PlayerScript("player_retail_racials_inner_peace", { PLAYERHOOK_ON_GIVE_EXP }) { }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        if (xpSource != XPSOURCE_KILL || !victim || !player->HasAura(SPELL_INNER_PEACE))
            return;

        float rest = player->GetRestBonus();
        if (rest <= 0.0f)
            return;

        player->SetRestBonus(rest + std::min(rest, amount / 2.0f));
    }
};

void AddSC_racials_pandaren()
{
    new unit_retail_racials_bouncy();
    new unit_retail_racials_epicurean();
    new player_retail_racials_inner_peace();
}
