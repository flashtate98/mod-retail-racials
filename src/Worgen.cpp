/*
 * Worgen racials (skill line 809, spells 901210-901214, beside the user's passives 900120 Viciousness,
 * 900121 Aberration and 900122 Flayer, and Two Forms, 68996).
 *
 * Viciousness, Aberration and Darkflight (901210) are spell data. Flayer's faster skinning is in CastSpeed.cpp. Two Forms
 * and the return to the wolf form for Darkflight and Running Wild are mod-retail-customization's (TwoForms.ToggleSpell,
 * TwoForms.NativeFormSpells).
 *
 * Running Wild (901211): a mount whose mount is the Worgen itself, as in Cataclysm. The aura mounts the Worgen on their
 * own display; a FlashWOW client then draws no mount and plays the Worgen's own all-fours animations (MountSelf, 618 and
 * up). FlashWOW mounts at 40: a Worgen learns it at 40 (not from the skill line; a questline may teach it one day),
 * and it needs Apprentice Riding, like any mount, and runs 60% faster with it, 100% with
 * Journeyman Riding (Wrath has no mount capability table to scale it like Retail): one spell, its speed read from the
 * riding skill as it's cast.
 *
 * Calm the Wolf (901212): a toggle. Its aura (901213, kept through death and logout) makes the Worgen take human form
 * (Two Forms) as they leave combat.
 */

#include "RetailRacials.h"
#include "SpellAuraEffects.h"

namespace
{
    enum WorgenSpells
    {
        SPELL_RUNNING_WILD   = 901211,
        SPELL_CALM_THE_WOLF  = 901212,
        SPELL_CALM_AURA      = 901213,
        SPELL_TWO_FORMS      = 68996,
    };

    constexpr uint8 RUNNING_WILD_LEVEL = 40;
    constexpr uint16 APPRENTICE_RIDING = 75;
    constexpr int32 RUNNING_WILD_SPEED = 60;
    constexpr int32 RUNNING_WILD_FAST = 100;
    constexpr uint16 JOURNEYMAN_RIDING = 150;
    constexpr uint32 ALTERED_FORM_FLAG2 = 0x00080000;     // UNIT_FLAG2_ALTERED_FORM (the FlashWOW core)
}

// 901211 - Running Wild: level 40 and Apprentice Riding, as for any mount.
class spell_retail_racials_running_wild : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_running_wild);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->IsGameMaster())                     // GM mode (.gm on) skips both, for testing
            return SPELL_CAST_OK;
        if (player->GetLevel() < RUNNING_WILD_LEVEL)
            return SPELL_FAILED_LEVEL_REQUIREMENT;
        if (player->GetSkillValue(SKILL_RIDING) < APPRENTICE_RIDING)
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_CANT_USE_THAT_MOUNT);
            return SPELL_FAILED_CUSTOM_ERROR;
        }
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_running_wild::CheckCast);
    }
};

// 901211 - Running Wild: the Worgen is their own mount, at their riding speed.
class spell_retail_racials_running_wild_aura : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_running_wild_aura);

    void HandleMount(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        target->Mount(target->GetNativeDisplayId());
    }

    void CalcSpeed(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        Player* player = GetUnitOwner() ? GetUnitOwner()->ToPlayer() : nullptr;
        amount = player && player->GetSkillValue(SKILL_RIDING) >= JOURNEYMAN_RIDING ? RUNNING_WILD_FAST : RUNNING_WILD_SPEED;
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_retail_racials_running_wild_aura::HandleMount, EFFECT_0, SPELL_AURA_MOUNTED,
            AURA_EFFECT_HANDLE_SEND_FOR_CLIENT_MASK);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_retail_racials_running_wild_aura::CalcSpeed, EFFECT_1,
            SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED);
    }
};

// 901212 - Calm the Wolf: turns its aura on or off.
class spell_retail_racials_calm_the_wolf : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_calm_the_wolf);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CALM_AURA });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_CALM_AURA))
            caster->RemoveAurasDueToSpell(SPELL_CALM_AURA);
        else
            caster->AddAura(SPELL_CALM_AURA, caster);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_calm_the_wolf::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Calm the Wolf: leaving combat in wolf form takes human form. Done a moment later, outside the combat update that
// calls this.
class player_retail_racials_calm_the_wolf : public PlayerScript
{
public:
    player_retail_racials_calm_the_wolf() : PlayerScript("player_retail_racials_calm_the_wolf",
        { PLAYERHOOK_ON_PLAYER_LEAVE_COMBAT }) { }

    void OnPlayerLeaveCombat(Player* player) override
    {
        if (!player || !player->HasAura(SPELL_CALM_AURA))
            return;

        ObjectGuid const guid = player->GetGUID();
        player->m_Events.AddEventAtOffset([player, guid]()
        {
            if (player->GetGUID() != guid || !player->IsInWorld() || !player->IsAlive() || player->IsInCombat() ||
                player->IsMounted() || !player->HasAura(SPELL_CALM_AURA) || player->HasFlag(UNIT_FIELD_FLAGS_2, ALTERED_FORM_FLAG2))
                return;
            player->CastSpell(player, SPELL_TWO_FORMS, true);
        }, 0ms);
    }
};

// Running Wild: learned at 40, and taken away below it (a character that had it from the skill line earlier).
class player_retail_racials_running_wild : public PlayerScript
{
public:
    player_retail_racials_running_wild() : PlayerScript("player_retail_racials_running_wild",
        { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LEVEL_CHANGED }) { }

    void OnPlayerLogin(Player* player) override { Update(player); }
    void OnPlayerLevelChanged(Player* player, uint8 /*oldLevel*/) override { Update(player); }

private:
    static void Update(Player* player)
    {
        if (player->getRace(true) != RACE_WORGEN)
            return;
        bool const knows = player->HasSpell(SPELL_RUNNING_WILD);
        if (player->GetLevel() >= RUNNING_WILD_LEVEL && !knows)
            player->learnSpell(SPELL_RUNNING_WILD);
        // A GM account keeps it under 40 (taught with .learn 901211, for testing)
        else if (player->GetLevel() < RUNNING_WILD_LEVEL && knows && player->GetSession()->GetSecurity() == SEC_PLAYER)
            player->removeSpell(SPELL_RUNNING_WILD, SPEC_MASK_ALL, false);
    }
};

void AddSC_racials_worgen()
{
    RegisterSpellAndAuraScriptPair(spell_retail_racials_running_wild, spell_retail_racials_running_wild_aura);
    RegisterSpellScript(spell_retail_racials_calm_the_wolf);
    new player_retail_racials_calm_the_wolf();
    new player_retail_racials_running_wild();
}
