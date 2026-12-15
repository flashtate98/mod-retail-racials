/*
 * Racials that make one kind of cast faster: Mass Production (Dark Iron Dwarf, Blacksmithing recipes 10%), Pride of
 * Ironhorn (Highmountain Tauren, mining 25%) and Flayer (Worgen, skinning 25%).
 *
 * A spell modifier can't single out these casts: recipes and gathering spells have no spell family, and a modifier
 * from a family-0 spell speeds up every cast. So each racial's percent is a dummy in its passive, and a hidden speed
 * aura (-X% cast time on every spell) goes on just as one of those casts starts and comes off once its cast time is
 * set. If a cast fails before that, the next one takes it off first.
 */

#include "RetailRacials.h"
#include "DBCStores.h"
#include "SpellMgr.h"

namespace
{
    enum CastSpeedSpells
    {
        SPELL_MASS_PRODUCTION       = 901085,
        SPELL_MASS_PRODUCTION_SPEED = 901089,
        SPELL_PRIDE_OF_IRONHORN     = 901025,
        SPELL_PRIDE_SPEED           = 901027,
        SPELL_FLAYER                = 900122,
        SPELL_FLAYER_SPEED          = 901214,
    };

    constexpr uint32 LOCKTYPE_MINING_ID = 3;

    bool IsBlacksmithingRecipe(SpellInfo const* spellInfo)
    {
        SkillLineAbilityMapBounds bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spellInfo->Id);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
            if (itr->second->SkillLine == SKILL_BLACKSMITHING)
                return true;
        return false;
    }

    // Mining a node: the Mining profession spells open locks of the mining type.
    bool IsMining(SpellInfo const* spellInfo)
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.Effect == SPELL_EFFECT_OPEN_LOCK && uint32(effect.MiscValue) == LOCKTYPE_MINING_ID)
                return true;
        return false;
    }

    bool IsSkinning(SpellInfo const* spellInfo)
    {
        return spellInfo->HasEffect(SPELL_EFFECT_SKINNING);
    }

    struct CastSpeedRacial
    {
        uint32 passive;
        uint32 speed;
        bool (*applies)(SpellInfo const*);
    };

    CastSpeedRacial const kCastSpeedRacials[] =
    {
        { SPELL_MASS_PRODUCTION,   SPELL_MASS_PRODUCTION_SPEED, IsBlacksmithingRecipe },
        { SPELL_PRIDE_OF_IRONHORN, SPELL_PRIDE_SPEED,           IsMining },
        { SPELL_FLAYER,            SPELL_FLAYER_SPEED,          IsSkinning },
    };

    // The cast a speed aura was put on for, and which aura.
    struct CastSpeedState : public DataMap::Base
    {
        Spell const* spell = nullptr;
        uint32 speed = 0;
    };
}

class spell_all_retail_racials_cast_speed : public AllSpellScript
{
public:
    spell_all_retail_racials_cast_speed() : AllSpellScript("spell_all_retail_racials_cast_speed",
        { ALLSPELLHOOK_CAN_PREPARE, ALLSPELLHOOK_ON_PREPARE }) { }

    bool CanPrepare(Spell* spell, SpellCastTargets const* /*targets*/, AuraEffect const* /*triggeredByAura*/) override
    {
        Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return true;

        CastSpeedState* state = player->CustomData.GetDefault<CastSpeedState>("RetailRacialsCastSpeed");
        if (state->spell)
        {
            player->RemoveAurasDueToSpell(state->speed);
            state->spell = nullptr;
        }

        for (CastSpeedRacial const& racial : kCastSpeedRacials)
        {
            if (!player->HasAura(racial.passive) || !racial.applies(spell->GetSpellInfo()))
                continue;
            if (player->AddAura(racial.speed, player))
            {
                state->spell = spell;
                state->speed = racial.speed;
            }
            break;
        }

        return true;
    }

    void OnSpellPrepare(Spell* spell, Unit* caster, SpellInfo const* /*spellInfo*/) override
    {
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player)
            return;

        CastSpeedState* state = player->CustomData.GetDefault<CastSpeedState>("RetailRacialsCastSpeed");
        if (state->spell != spell)
            return;

        player->RemoveAurasDueToSpell(state->speed);
        state->spell = nullptr;
    }
};

void AddSC_racials_cast_speed()
{
    new spell_all_retail_racials_cast_speed();
}
