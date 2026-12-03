/*
 * Lightforged Draenei racials (skill line 793, spells 901040-901049).
 *
 * Holy Providence and Forge of Light are spell data (Forge of Light summons an anvil, gameobject 901046, and an
 * unseen forge, 901047, so both Blacksmithing spell focuses are there). Light's Reckoning, Light's Judgment and
 * Demonbane need the scripts below.
 */

#include "RetailRacials.h"
#include "Creature.h"
#include "SpellAuraEffects.h"
#include <cmath>

enum LightforgedDraeneiRacialSpells
{
    SPELL_LIGHTS_RECKONING        = 901041, // passive marker
    SPELL_LIGHTS_RECKONING_DAMAGE = 901042,
    SPELL_LIGHTS_RECKONING_HEAL   = 901043,
    SPELL_LIGHTS_JUDGMENT         = 901044,
    SPELL_LIGHTS_JUDGMENT_STRIKE  = 901045,
    SPELL_DEMONBANE               = 901048,
};

static constexpr int32 LIGHTS_RECKONING_PCT      = 10;    // percent of max health, as damage and as healing
static constexpr uint32 LIGHTS_JUDGMENT_DELAY_MS = 3000;
static constexpr uint32 LIGHTS_JUDGMENT_FULL_TARGETS = 8; // beyond this, each target takes sqrt(8 / targets)

// Light's Reckoning: erupt with Light on death, harming enemies within 8 yd and healing allies.
class player_retail_racials_lights_reckoning : public PlayerScript
{
public:
    player_retail_racials_lights_reckoning() : PlayerScript("player_retail_racials_lights_reckoning") { }

    void OnPlayerJustDied(Player* player) override
    {
        if (!player->HasAura(SPELL_LIGHTS_RECKONING))
            return;

        int32 amount = int32(player->CountPctFromMaxHealth(LIGHTS_RECKONING_PCT));
        if (amount <= 0)
            return;

        player->CastCustomSpell(SPELL_LIGHTS_RECKONING_DAMAGE, SPELLVALUE_BASE_POINT0, amount, player, true);
        player->CastCustomSpell(SPELL_LIGHTS_RECKONING_HEAL, SPELLVALUE_BASE_POINT0, amount, player, true);
    }
};

// The strike, 3 sec after Light's Judgment: cast by an unseen trigger at the spot, so its look plays there,
// on behalf of the player, who deals the damage.
class LightsJudgmentStrikeEvent : public BasicEvent
{
public:
    LightsJudgmentStrikeEvent(Creature* trigger, ObjectGuid caster) : _trigger(trigger), _caster(caster) { }

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        _trigger->CastSpell(_trigger, SPELL_LIGHTS_JUDGMENT_STRIKE, true, nullptr, nullptr, _caster);
        return true;
    }

private:
    Creature* _trigger;
    ObjectGuid _caster;
};

// 901044 - Light's Judgment: mark the spot for the strike.
class spell_retail_racials_lights_judgment : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_lights_judgment);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIGHTS_JUDGMENT_STRIKE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        if (!caster || !dest)
            return;

        // The trigger outlives the strike by a second, so the strike's look can finish.
        Creature* trigger = caster->SummonTrigger(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ(), 0.0f, LIGHTS_JUDGMENT_DELAY_MS + 1000, true);
        if (!trigger)
            return;

        trigger->m_Events.AddEventAtOffset(new LightsJudgmentStrikeEvent(trigger, caster->GetGUID()), Milliseconds(LIGHTS_JUDGMENT_DELAY_MS));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_lights_judgment::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901045 - Light's Judgment's strike: full damage to up to 8 targets, shared out beyond that.
class spell_retail_racials_lights_judgment_strike : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_lights_judgment_strike);

    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targets = uint32(targets.size());
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (_targets > LIGHTS_JUDGMENT_FULL_TARGETS)
            SetHitDamage(int32(GetHitDamage() * std::sqrt(float(LIGHTS_JUDGMENT_FULL_TARGETS) / float(_targets))));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_retail_racials_lights_judgment_strike::CountTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_lights_judgment_strike::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

private:
    uint32 _targets = 0;
};

// Demonbane: 20% more experience from killing Demons.
class player_retail_racials_demonbane : public PlayerScript
{
public:
    player_retail_racials_demonbane() : PlayerScript("player_retail_racials_demonbane") { }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 /*xpSource*/) override
    {
        if (!victim || !victim->IsCreature() || victim->GetCreatureType() != CREATURE_TYPE_DEMON)
            return;

        if (AuraEffect const* demonbane = player->GetAuraEffect(SPELL_DEMONBANE, EFFECT_0))
            amount = uint32(amount * (100 + demonbane->GetAmount()) / 100);
    }
};

void AddSC_racials_lightforged_draenei()
{
    new player_retail_racials_lights_reckoning();
    RegisterSpellScript(spell_retail_racials_lights_judgment);
    RegisterSpellScript(spell_retail_racials_lights_judgment_strike);
    new player_retail_racials_demonbane();
}
