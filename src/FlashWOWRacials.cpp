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
    SPELL_RICTUS_OF_THE_LAUGHING_SKULL = 901001, // critical strike
    SPELL_ZEAL_OF_THE_BURNING_BLADE    = 901002, // haste
    SPELL_FEROCITY_OF_THE_FROSTWOLF    = 901003, // armor penetration
};

// 901000 - Ancestral Call: raises one of the caster's two strongest combat ratings for 15 sec.
// Retail picks between the two highest secondary stats. 3.3.5 has no mastery or versatility, so the candidates are
// critical strike, haste and armor penetration, compared by the percentage each one's rating gives right now.
class spell_flashwow_ancestral_call : public SpellScript
{
    PrepareSpellScript(spell_flashwow_ancestral_call);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RICTUS_OF_THE_LAUGHING_SKULL, SPELL_ZEAL_OF_THE_BURNING_BLADE, SPELL_FEROCITY_OF_THE_FROSTWOLF });
    }

    static float Best(Player const* player, std::initializer_list<CombatRating> ratings)
    {
        float best = 0.0f;
        for (CombatRating cr : ratings)
            best = std::max(best, player->GetRatingBonusValue(cr));
        return best;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        struct Choice { uint32 spell; float value; };
        std::array<Choice, 3> choices = {{
            { SPELL_RICTUS_OF_THE_LAUGHING_SKULL, 0.0f },
            { SPELL_ZEAL_OF_THE_BURNING_BLADE,    0.0f },
            { SPELL_FEROCITY_OF_THE_FROSTWOLF,    0.0f },
        }};

        if (Player const* player = caster->ToPlayer())
        {
            choices[0].value = Best(player, { CR_CRIT_MELEE, CR_CRIT_RANGED, CR_CRIT_SPELL });
            choices[1].value = Best(player, { CR_HASTE_MELEE, CR_HASTE_RANGED, CR_HASTE_SPELL });
            choices[2].value = Best(player, { CR_ARMOR_PENETRATION });
        }

        // Shuffle first so equal ratings (a character with none of them, say) are picked at random.
        Acore::Containers::RandomShuffle(choices);
        std::stable_sort(choices.begin(), choices.end(), [](Choice const& a, Choice const& b) { return a.value > b.value; });

        caster->CastSpell(caster, choices[urand(0, 1)].spell, true);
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
