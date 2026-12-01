/*
 * FlashWOW racials: the server side of the custom races' racial spells.
 *
 * Most racials are plain spell data (Spell.dbc, a racial skill line in SkillLine.dbc, and its SkillLineAbility and
 * SkillRaceClassInfo rows). A racial gets a script here only when data alone can't express it.
 */

#include "Containers.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include <algorithm>
#include <array>

enum FlashWOWRacialSpells
{
    // Mag'har Orc
    SPELL_ANCESTRAL_CALL               = 901000,
    SPELL_RICTUS_OF_THE_LAUGHING_SKULL = 901001, // critical strike rating
    SPELL_ZEAL_OF_THE_BURNING_BLADE    = 901002, // haste rating
    SPELL_FEROCITY_OF_THE_FROSTWOLF    = 901003, // armor penetration rating (retail: mastery)
    SPELL_MIGHT_OF_THE_BLACKROCK       = 901008, // defense rating (retail: versatility)
};

// 901000 - Ancestral Call: raises one of the caster's two strongest combat ratings for 15 sec.
// Retail picks between the two highest of critical strike, haste, mastery and versatility. 3.3.5 has no mastery or
// versatility, so the four candidates are:
//   critical strike, haste, armor penetration (Ferocity, retail's mastery), and the defensive ratings: the best of
//   defense, dodge, parry, block and resilience (Might, retail's versatility), whose buff is always defense rating.
// Ratings are compared raw: in WotLK every rating point costs the same item budget, so the raw amount is what the
// character has invested in. Hit and expertise are left out: they are caps to reach, not stats to have more of.
// Every buff gives the same amount of rating, the amount that is worth BONUS_CRIT_PCT critical strike at the caster's
// level (like retail's flat 225 of whichever stat), so it is worth as much at level 20 as at 80.
static constexpr float BONUS_CRIT_PCT = 5.0f;

class spell_flashwow_ancestral_call : public SpellScript
{
    PrepareSpellScript(spell_flashwow_ancestral_call);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RICTUS_OF_THE_LAUGHING_SKULL, SPELL_ZEAL_OF_THE_BURNING_BLADE,
            SPELL_FEROCITY_OF_THE_FROSTWOLF, SPELL_MIGHT_OF_THE_BLACKROCK });
    }

    static uint32 Highest(Player const* player, std::initializer_list<CombatRating> ratings)
    {
        uint32 best = 0;
        for (CombatRating cr : ratings)
            best = std::max(best, player->GetUInt32Value(static_cast<uint16>(PLAYER_FIELD_COMBAT_RATING_1) + cr));
        return best;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        struct Choice { uint32 spell; uint32 rating; };
        std::array<Choice, 4> choices = {{
            { SPELL_RICTUS_OF_THE_LAUGHING_SKULL, Highest(player, { CR_CRIT_MELEE, CR_CRIT_RANGED, CR_CRIT_SPELL }) },
            { SPELL_ZEAL_OF_THE_BURNING_BLADE,    Highest(player, { CR_HASTE_MELEE, CR_HASTE_RANGED, CR_HASTE_SPELL }) },
            { SPELL_FEROCITY_OF_THE_FROSTWOLF,    Highest(player, { CR_ARMOR_PENETRATION }) },
            { SPELL_MIGHT_OF_THE_BLACKROCK,       Highest(player, { CR_DEFENSE_SKILL, CR_DODGE, CR_PARRY, CR_BLOCK, CR_CRIT_TAKEN_MELEE }) },
        }};

        // Shuffle first so equal ratings (a character with none of them, say) are picked at random.
        Acore::Containers::RandomShuffle(choices);
        std::stable_sort(choices.begin(), choices.end(), [](Choice const& a, Choice const& b) { return a.rating > b.rating; });

        // The rating worth BONUS_CRIT_PCT critical strike at this level (GetRatingMultiplier is percent per rating point).
        float const perPoint = player->GetRatingMultiplier(CR_CRIT_MELEE);
        int32 const amount = std::max<int32>(1, int32(BONUS_CRIT_PCT / (perPoint > 0.0f ? perPoint : 1.0f) + 0.5f));

        player->CastCustomSpell(choices[urand(0, 1)].spell, SPELLVALUE_BASE_POINT0, amount, player, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_flashwow_ancestral_call::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_FlashWOWRacials()
{
    RegisterSpellScript(spell_flashwow_ancestral_call);
}
