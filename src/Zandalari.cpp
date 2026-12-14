/*
 * Zandalari Troll racials (skill line 808, spells 901200-901205). Embrace of the Loa waits for Zandalar itself.
 *
 * Regeneratin' (901200): a 6 sec channel healing 50% of maximum health, a sixth each second. Direct damage breaks it,
 * damage over time doesn't: its second effect, a dummy, procs on direct hits taken (the DBC's proc flags leave out
 * periodic damage) and stops the channel. The core's own "interrupt on damage" flags count DoT ticks too.
 *
 * City of Gold (901201): a passive. Gold looted from creatures is 2% more: raised in the loot itself when looting
 * alone, so the chat line shows it; in a group each Zandalari with City of Gold gets 2% of their share on top, as the
 * share is what they earn.
 *
 * Pterrordax Swoop (901202): only while falling. A pterrordax (creature 901200, display 60250) catches the troll: the
 * glide (901203) mounts it, slows the fall and ends on landing; Forward Thrust (901204) launches them forward at the
 * glide's speed. The FlashWOW client steers the glide and plays the pterrordax's Retail glide animation (364) while
 * the glide is up (xlclient, Unit_C.cpp and MovementShared.cpp). If the glide is knocked off in mid-air, by anything
 * but the player cancelling it or its 2 minutes running out, Landing (901205) keeps the slow fall to the ground.
 */

#include "RetailRacials.h"
#include "Group.h"
#include "LootMgr.h"
#include "SpellAuraEffects.h"

enum ZandalariRacials
{
    SPELL_REGENERATIN           = 901200,
    SPELL_CITY_OF_GOLD          = 901201,
    SPELL_PTERRORDAX_SWOOP      = 901202,
    SPELL_PTERRORDAX_GLIDE      = 901203,
    SPELL_FORWARD_THRUST        = 901204,
    SPELL_SWOOP_LANDING         = 901205,
};

static constexpr int32 REGENERATIN_PCT = 50;          // of maximum health, over the whole channel
static constexpr uint32 CITY_OF_GOLD_PCT = 2;
static constexpr int32 GLIDE_GRACE_MS = 500;          // the launch takes a moment to leave the ground
static constexpr uint32 FALLING_FLAGS = MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR;

// ---------------------------------------------------------------------------------------------------------------
// Regeneratin'

class spell_retail_racials_regeneratin : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_regeneratin);

    void CalculateAmount(AuraEffect const* aurEff, int32& amount, bool& /*canBeRecalculated*/)
    {
        int32 ticks = aurEff->GetAmplitude() ? GetMaxDuration() / aurEff->GetAmplitude() : 0;
        amount = ticks > 0 ? int32(GetUnitOwner()->CountPctFromMaxHealth(REGENERATIN_PCT)) / ticks : 0;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo* damage = eventInfo.GetDamageInfo();
        return damage && (damage->GetDamage() || damage->GetAbsorb());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        // Not from inside the proc: stopping the channel removes this aura.
        Unit* target = GetTarget();
        target->m_Events.AddEventAtOffset([target]()
        {
            if (Spell* channel = target->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                if (channel->GetSpellInfo()->Id == SPELL_REGENERATIN)
                    target->InterruptSpell(CURRENT_CHANNELED_SPELL);
        }, 0ms);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_retail_racials_regeneratin::CalculateAmount, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        DoCheckProc += AuraCheckProcFn(spell_retail_racials_regeneratin::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_retail_racials_regeneratin::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// ---------------------------------------------------------------------------------------------------------------
// City of Gold

class player_retail_racials_city_of_gold : public PlayerScript
{
public:
    player_retail_racials_city_of_gold() : PlayerScript("player_retail_racials_city_of_gold", { PLAYERHOOK_ON_BEFORE_LOOT_MONEY }) { }

    void OnPlayerBeforeLootMoney(Player* player, Loot* loot) override
    {
        if (!loot || !loot->gold)
            return;

        ObjectGuid guid = player->GetLootGUID();
        if (!guid.IsCreatureOrVehicle())
            return;

        // As the loot handler decides it: a dead creature's gold is shared with the group nearby, a pickpocket isn't.
        Creature* creature = player->GetMap()->GetCreature(guid);
        Group* group = player->GetGroup();
        if (!group || !creature || creature->IsAlive())
        {
            if (HasCityOfGold(player))
                loot->gold += Bonus(loot->gold);
            return;
        }

        std::vector<Player*> sharers;
        for (GroupReference* itr = group->GetFirstMember(); itr; itr = itr->next())
            if (Player* member = itr->GetSource())
                if (player->IsAtLootRewardDistance(member))
                    sharers.push_back(member);

        if (sharers.empty())
            return;

        uint32 share = loot->gold / sharers.size();
        for (Player* member : sharers)
            if (HasCityOfGold(member))
                if (uint32 bonus = Bonus(share))
                    member->ModifyMoney(bonus);
    }

private:
    static bool HasCityOfGold(Player* player) { return player->HasAura(SPELL_CITY_OF_GOLD); }
    static uint32 Bonus(uint32 gold) { return (gold * CITY_OF_GOLD_PCT + 50) / 100; }   // rounded
};

// ---------------------------------------------------------------------------------------------------------------
// Pterrordax Swoop

class spell_retail_racials_pterrordax_swoop : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_pterrordax_swoop);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PTERRORDAX_GLIDE, SPELL_FORWARD_THRUST });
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
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_SWOOP_LANDING);
        caster->CastSpell(caster, SPELL_PTERRORDAX_GLIDE, true);
        caster->CastSpell(caster, SPELL_FORWARD_THRUST, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_pterrordax_swoop::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_pterrordax_swoop::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// The glide (901203) and Landing (901205): both end once their owner is on the ground (or in water).
class spell_retail_racials_swoop_glide : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_swoop_glide);

    void CheckLanded(AuraEffect const* /*aurEff*/)
    {
        if (GetMaxDuration() - GetDuration() < GLIDE_GRACE_MS)
            return;

        if (!GetTarget()->HasUnitMovementFlag(FALLING_FLAGS))
            Remove();
    }

    // Knocked off the pterrordax in mid-air (dismounted by a spell, say): keep the slow fall down.
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetId() != SPELL_PTERRORDAX_GLIDE)
            return;

        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode == AURA_REMOVE_BY_CANCEL || removeMode == AURA_REMOVE_BY_EXPIRE || removeMode == AURA_REMOVE_BY_DEATH)
            return;

        Unit* target = GetTarget();
        if (target->IsAlive() && target->HasUnitMovementFlag(FALLING_FLAGS))
            target->CastSpell(target, SPELL_SWOOP_LANDING, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_swoop_glide::CheckLanded, EFFECT_ALL, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_swoop_glide::AfterRemove, EFFECT_1, SPELL_AURA_FEATHER_FALL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_racials_zandalari()
{
    RegisterSpellScript(spell_retail_racials_regeneratin);
    new player_retail_racials_city_of_gold();
    RegisterSpellScript(spell_retail_racials_pterrordax_swoop);
    RegisterSpellScript(spell_retail_racials_swoop_glide);
}
