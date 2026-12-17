/*
 * Racials that make a Two Forms race take its altered form as it leaves combat: Calm the Wolf (Worgen, 901212: human
 * form, through Two Forms 68996) and Chosen Identity (Dracthyr, 901222: the Visage, through Visage 372014).
 *
 * Each is a toggle: casting it turns its aura on or off (kept through death and logout). While the aura is up, leaving
 * combat in the race's own form casts the race's form toggle (mod-retail-customization's TwoForms.ToggleSpell), a
 * moment later, outside the combat update that reports it. The toggle is cast triggered, so the change is a quick one
 * on a FlashWOW client.
 */

#include "RetailRacials.h"

namespace
{
    struct FormToggle
    {
        uint32 spell;       // the racial the player casts
        uint32 aura;        // its aura, while on
        uint32 toggle;      // the race's form toggle, cast as combat ends
    };

    FormToggle const kFormToggles[] =
    {
        { 901212, 901213, 68996 },      // Calm the Wolf (Worgen): Two Forms
        { 901222, 901224, 372014 },     // Chosen Identity (Dracthyr): Visage
    };

    constexpr uint32 ALTERED_FORM_FLAG2 = 0x00080000;     // UNIT_FLAG2_ALTERED_FORM (the FlashWOW core)

    FormToggle const* FindToggle(uint32 spell)
    {
        for (FormToggle const& entry : kFormToggles)
            if (entry.spell == spell)
                return &entry;
        return nullptr;
    }
}

// 901212 Calm the Wolf, 901222 Chosen Identity: turn the aura on or off.
class spell_retail_racials_form_toggle : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_form_toggle);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        FormToggle const* entry = FindToggle(GetSpellInfo()->Id);
        Unit* caster = GetCaster();
        if (!entry)
            return;
        if (caster->HasAura(entry->aura))
            caster->RemoveAurasDueToSpell(entry->aura);
        else
            caster->AddAura(entry->aura, caster);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_form_toggle::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Leaving combat in the race's own form with the aura up: the altered form.
class player_retail_racials_form_toggle : public PlayerScript
{
public:
    player_retail_racials_form_toggle() : PlayerScript("player_retail_racials_form_toggle",
        { PLAYERHOOK_ON_PLAYER_LEAVE_COMBAT }) { }

    void OnPlayerLeaveCombat(Player* player) override
    {
        if (!player)
            return;

        for (FormToggle const& entry : kFormToggles)
        {
            if (!player->HasAura(entry.aura))
                continue;

            ObjectGuid const guid = player->GetGUID();
            uint32 const aura = entry.aura;
            uint32 const toggle = entry.toggle;
            player->m_Events.AddEventAtOffset([player, guid, aura, toggle]()
            {
                if (player->GetGUID() != guid || !player->IsInWorld() || !player->IsAlive() || player->IsInCombat() ||
                    player->IsMounted() || !player->HasAura(aura) || player->HasFlag(UNIT_FIELD_FLAGS_2, ALTERED_FORM_FLAG2))
                    return;
                player->CastSpell(player, toggle, true);
            }, 0ms);
            return;
        }
    }
};

void AddSC_racials_form_toggles()
{
    RegisterSpellScript(spell_retail_racials_form_toggle);
    new player_retail_racials_form_toggle();
}
