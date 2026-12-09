/*
 * Mechagnome racials (skill line 801, spells 901110-901121, creature 901110).
 *
 * Skeleton Pinkie is spell data: a rogue's Pick Lock, so it opens locks up to 5 skill per level (400 at 80).
 * Combat Analysis and Emergency Failsafe are scripted here, and so is Mastercraft, through the FlashWOW core's
 * CanIgnoreSpellFocus and CanIgnoreTotem hooks. The client skips the tool checks too (xlclient Mastercraft.h).
 *
 * Hyper Organic Light Originator summons two Organic Light duplicates (creature 901110) through Mirror Image's
 * summons; their AI is here.
 */

#include "RetailRacials.h"
#include "SpellHistory.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "DBCStores.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "CreatureScript.h"
#include "MotionMaster.h"
#include "Pet.h"
#include "ScriptedCreature.h"

enum MechagnomeRacials
{
    SPELL_COMBAT_ANALYSIS              = 901110,
    SPELL_COMBAT_ANALYSIS_STRENGTH     = 901111,
    SPELL_COMBAT_ANALYSIS_AGILITY      = 901112,
    SPELL_COMBAT_ANALYSIS_INTELLECT    = 901113,
    SPELL_EMERGENCY_FAILSAFE           = 901114,
    SPELL_EMERGENCY_FAILSAFE_HEAL      = 901115,
    SPELL_MASTERCRAFT                  = 901117,
    SPELL_ORGANIC_LIGHT                = 901121,
    SPELL_CLONE_ME                     = 45204,     // Mirror Image's: the caster's look and weapons
};

static constexpr uint32 COMBAT_ANALYSIS_STACKS[] =
    { SPELL_COMBAT_ANALYSIS_STRENGTH, SPELL_COMBAT_ANALYSIS_AGILITY, SPELL_COMBAT_ANALYSIS_INTELLECT };
static constexpr int32 EMERGENCY_FAILSAFE_HEALTH_PCT = 20;
static constexpr Milliseconds EMERGENCY_FAILSAFE_COOLDOWN = 150s;

// 901110 - Combat Analysis: every 5 sec in combat, one more stack of +5 primary stat (up to 10); out of combat, one
// stack fewer. The primary stat is whichever of Strength, Agility and Intellect is highest when the first stack lands.
class spell_retail_racials_combat_analysis : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_combat_analysis);

    static Aura* FindStacks(Unit* owner)
    {
        for (uint32 spellId : COMBAT_ANALYSIS_STACKS)
            if (Aura* aura = owner->GetAura(spellId))
                return aura;
        return nullptr;
    }

    static uint32 PrimaryStatStacks(Unit* owner)
    {
        float strength = owner->GetStat(STAT_STRENGTH);
        float agility = owner->GetStat(STAT_AGILITY);
        float intellect = owner->GetStat(STAT_INTELLECT);
        if (intellect > strength && intellect > agility)
            return SPELL_COMBAT_ANALYSIS_INTELLECT;
        return agility > strength ? SPELL_COMBAT_ANALYSIS_AGILITY : SPELL_COMBAT_ANALYSIS_STRENGTH;
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetUnitOwner();
        if (!owner || !owner->IsAlive())
            return;

        Aura* stacks = FindStacks(owner);
        if (owner->IsInCombat())
        {
            if (!stacks)
                owner->CastSpell(owner, PrimaryStatStacks(owner), true);
            else if (stacks->GetStackAmount() < stacks->GetSpellInfo()->StackAmount)
                stacks->ModStackAmount(1);
        }
        else if (stacks)
            stacks->ModStackAmount(-1);     // removes the aura at 0
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* owner = GetUnitOwner())
            for (uint32 spellId : COMBAT_ANALYSIS_STACKS)
                owner->RemoveAurasDueToSpell(spellId);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_combat_analysis::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_combat_analysis::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901114 - Emergency Failsafe: a hit that leaves you alive but below 20% health heals you for 15% of your maximum
// health (901115), at most once every 2.5 min.
class unit_retail_racials_emergency_failsafe : public UnitScript
{
public:
    unit_retail_racials_emergency_failsafe() : UnitScript("unit_retail_racials_emergency_failsafe", true, { UNITHOOK_ON_DAMAGE }) { }

    void OnDamage(Unit* /*attacker*/, Unit* victim, uint32& damage) override
    {
        Player* player = victim ? victim->ToPlayer() : nullptr;
        if (!player || !damage || !player->IsAlive() || !player->HasAura(SPELL_EMERGENCY_FAILSAFE))
            return;

        uint32 health = player->GetHealth();
        if (damage >= health || player->GetSpellHistory()->HasCooldown(SPELL_EMERGENCY_FAILSAFE_HEAL))
            return;

        uint32 threshold = player->CountPctFromMaxHealth(EMERGENCY_FAILSAFE_HEALTH_PCT);
        if (health - damage >= threshold)
            return;

        player->CastSpell(player, SPELL_EMERGENCY_FAILSAFE_HEAL, true);
        player->GetSpellHistory()->AddCooldown(SPELL_EMERGENCY_FAILSAFE_HEAL, 0, EMERGENCY_FAILSAFE_COOLDOWN);
    }
};

// 901117 - Mastercraft: "You function as a personal Blacksmithing Anvil, Cooking Fire, and Mining Forge. In addition,
// your limbs include every profession tool." For spells of a profession or secondary skill only: no anvil, forge or
// cooking fire needed nearby, and no tool (Totem item or TotemCategory) in the bags. Enchanting is left out (its rods
// stay required), as on Retail.
enum MastercraftFocus : uint32
{
    SPELL_FOCUS_ANVIL         = 1,
    SPELL_FOCUS_FORGE         = 3,
    SPELL_FOCUS_COOKING_FIRE  = 4,
};

class spell_retail_racials_mastercraft : public AllSpellScript
{
public:
    spell_retail_racials_mastercraft() : AllSpellScript("spell_retail_racials_mastercraft",
        { ALLSPELLHOOK_CAN_IGNORE_SPELL_FOCUS, ALLSPELLHOOK_CAN_IGNORE_TOTEM }) { }

    bool CanIgnoreSpellFocus(Spell* spell, WorldObject* caster, uint32 focusId) override
    {
        if (focusId != SPELL_FOCUS_ANVIL && focusId != SPELL_FOCUS_FORGE && focusId != SPELL_FOCUS_COOKING_FIRE)
            return false;
        Unit* unit = caster ? caster->ToUnit() : nullptr;
        return unit && unit->HasAura(SPELL_MASTERCRAFT) && IsProfessionSpell(spell);
    }

    bool CanIgnoreTotem(Spell* spell, Player* player, uint32 /*totem*/, bool /*isCategory*/) override
    {
        return player && player->HasAura(SPELL_MASTERCRAFT) && IsProfessionSpell(spell);
    }

private:
    static bool IsProfessionSpell(Spell* spell)
    {
        if (!spell || !spell->GetSpellInfo())
            return false;

        SkillLineAbilityMapBounds bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spell->GetSpellInfo()->Id);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
            if (itr->second->SkillLine == SKILL_ENCHANTING)
                continue;
            else if (SkillLineEntry const* line = sSkillLineStore.LookupEntry(itr->second->SkillLine))
                if (line->categoryId == SKILL_CATEGORY_PROFESSION || line->categoryId == SKILL_CATEGORY_SECONDARY)
                    return true;
        return false;
    }
};

// 901110 Organic Light: one of Hyper Organic Light Originator's two duplicates. It looks like its Mechagnome (Mirror
// Image's Clone Me!), appears where a lightning strike lands (901119/901120's visual) with a cyan hologram glow that
// fades after 4 sec (901121), takes
// over their threat so their foes turn on it, and attacks their target until it fades after 15 sec. Mirror Image's
// creature hits like a level 80, so each duplicate gets half its Mechagnome's health and hits for a quarter of their
// weapon damage.
// The client rebuilds the duplicate's model once Mirror Image's look arrives, which drops anything already on it, so
// the glow waits for that.
static constexpr Milliseconds ORGANIC_LIGHT_APPEAR_DELAY = 1s;
static constexpr float ORGANIC_LIGHT_HEALTH_PCT = 50.0f;
static constexpr float ORGANIC_LIGHT_DAMAGE_PCT = 25.0f;

struct npc_retail_racials_organic_light : public ScriptedAI
{
    npc_retail_racials_organic_light(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();

        Unit* owner = me->GetOwner();
        if (!owner)
            return;

        // Each keeps to the side it appeared on (901119 summons it on the left, 901120 on the right) when it follows.
        _followAngle = owner->GetRelativeAngle(me) < float(M_PI) ? float(M_PI / 2) : float(3 * M_PI / 2);
        if (me->HasUnitTypeMask(UNIT_MASK_MINION))
            static_cast<Minion*>(me)->SetFollowAngle(_followAngle);

        me->SetLevel(owner->GetLevel());
        me->SetMaxHealth(std::max<uint32>(1, owner->CountPctFromMaxHealth(ORGANIC_LIGHT_HEALTH_PCT)));
        me->SetFullHealth();

        owner->CastSpell(me, SPELL_CLONE_ME, true);
        me->m_Events.AddEventAtOffset([this]() { me->CastSpell(me, SPELL_ORGANIC_LIGHT, true); }, ORGANIC_LIGHT_APPEAR_DELAY);
        me->SetReactState(REACT_DEFENSIVE);

        // The distraction: every foe that's after the Mechagnome is now after the duplicate just as much.
        for (auto const& pair : owner->GetThreatMgr().GetThreatenedByMeList())
            if (Unit* foe = pair.second->GetOwner())
                foe->GetThreatMgr().AddThreat(me, pair.second->GetThreat());

        if (Unit* target = OwnerTarget())
            AttackStart(target);
        else
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, _followAngle);
    }

    // A quarter of a hit from the Mechagnome's own weapon.
    void DamageDealt(Unit* /*victim*/, uint32& damage, DamageEffectType damageType, SpellSchoolMask /*schoolMask*/) override
    {
        Unit* owner = me->GetOwner();
        if (!owner || damageType != DIRECT_DAMAGE)
            return;

        float low = owner->GetFloatValue(UNIT_FIELD_MINDAMAGE);
        float high = std::max(low, owner->GetFloatValue(UNIT_FIELD_MAXDAMAGE));
        damage = std::max<uint32>(1, uint32(frand(low, high) * ORGANIC_LIGHT_DAMAGE_PCT / 100.0f));
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (me->IsInEvadeMode() || !me->IsAlive())
            return;

        me->CombatStop(true);
        if (Unit* owner = me->GetOwner())
        {
            me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, _followAngle);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        // The summon spell sends the duplicate to follow at its own angle after this AI is set up, so the first update
        // puts it back on its side.
        if (!_placed)
        {
            _placed = true;
            if (Unit* owner = me->GetOwner())
                if (!me->GetVictim())
                {
                    me->GetMotionMaster()->Clear(false);
                    me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, _followAngle);
                }
        }

        Unit* target = OwnerTarget();
        if (target && target != me->GetVictim())
            AttackStart(target);

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    float _followAngle = float(M_PI / 2);
    bool _placed = false;

    // What the Mechagnome is fighting: their target if it's hostile, else whatever they're attacking.
    Unit* OwnerTarget() const
    {
        Unit* owner = me->GetOwner();
        if (!owner || !owner->IsInCombat())
            return nullptr;

        if (Player* player = owner->ToPlayer())
            if (Unit* selected = player->GetSelectedUnit())
                if (selected->IsAlive() && me->IsValidAttackTarget(selected))
                    return selected;

        Unit* victim = owner->GetVictim();
        return victim && victim->IsAlive() && me->IsValidAttackTarget(victim) ? victim : nullptr;
    }
};

void AddSC_racials_mechagnome()
{
    RegisterSpellScript(spell_retail_racials_combat_analysis);
    new unit_retail_racials_emergency_failsafe();
    new spell_retail_racials_mastercraft();
    RegisterCreatureAI(npc_retail_racials_organic_light);
}
