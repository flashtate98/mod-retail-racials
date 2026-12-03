/*
 * Highmountain Tauren racials (skill line 791, spells 901020-901029).
 *
 * Mountaineer and Pride of Ironhorn are spell data (Pride's faster mining is a cast-time modifier aimed at the
 * mining spells, which carry SpellFamilyFlags[2] 0x80000000 for it). Bull Rush, Rugged Tenacity and Waste Not,
 * Want Not need the scripts below.
 */

#include "RetailRacials.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "GameTime.h"
#include "Log.h"
#include "StringFormat.h"
#include "SpellAuraEffects.h"
#include <unordered_map>
#include <unordered_set>

enum HighmountainTaurenRacialSpells
{
    SPELL_BULL_RUSH           = 901020,
    SPELL_BULL_RUSH_RUSH      = 901021, // 1.5 sec, ticks every 0.2 sec
    SPELL_BULL_RUSH_KNOCKDOWN = 901022, // 1.5 sec stun
    SPELL_RUGGED_TENACITY     = 901023,
    SPELL_WASTE_NOT_WANT_NOT  = 901026,
};

static constexpr float BULL_RUSH_DISTANCE    = 20.0f; // yards; Retail's rush covers about 20-30
static constexpr float BULL_RUSH_SPEED       = 20.0f; // yards per second, so the rush takes about a second
static constexpr float BULL_RUSH_HIT_RADIUS  = 4.0f;  // yards around the tauren
static constexpr float RUGGED_TENACITY_PCT   = 0.045f; // percent of max health taken off each hit
static constexpr uint32 WASTE_NOT_COOLDOWN_MS = 6000;

// 901020 - Bull Rush: charge straight ahead (no target needed); enemies in the path are knocked down.
class spell_retail_racials_bull_rush : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_bull_rush);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BULL_RUSH_RUSH, SPELL_BULL_RUSH_KNOCKDOWN });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // Stop short of walls and cliffs: the first collision on the way.
        Position dest = caster->GetPosition();
        caster->MovePositionToFirstCollision(dest, BULL_RUSH_DISTANCE, 0.0f);

        caster->CastSpell(caster, SPELL_BULL_RUSH_RUSH, true);
        caster->GetMotionMaster()->MoveCharge(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), BULL_RUSH_SPEED);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_bull_rush::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901021 - Bull Rush (the rush): every tick, knock down enemies close to the tauren that it hasn't hit yet.
class spell_retail_racials_bull_rush_rush : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_bull_rush_rush);

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetTarget();
        ++_ticks;

        std::list<Unit*> targets;
        Acore::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, BULL_RUSH_HIT_RADIUS);
        Acore::UnitListSearcher<Acore::AnyUnfriendlyUnitInObjectRangeCheck> searcher(caster, targets, check);
        Cell::VisitObjects(caster, searcher, BULL_RUSH_HIT_RADIUS);

        for (Unit* target : targets)
        {
            if (!caster->IsValidAttackTarget(target) || !_hit.insert(target->GetGUID()).second)
                continue;

            SpellCastResult result = caster->CastSpell(target, SPELL_BULL_RUSH_KNOCKDOWN, true);
            if (result == SPELL_CAST_OK)
                ++_knockedDown;
            else
                _lastFailure = result;
        }
    }

    // One line per rush in the worldserver log, to see what it found and did.
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        LOG_INFO("module", "mod-retail-racials: Bull Rush by {}: {} ticks, {} enemies reached, {} knocked down{}",
            GetTarget()->GetName(), _ticks, _hit.size(), _knockedDown,
            _lastFailure == SPELL_CAST_OK ? std::string() : Acore::StringFormat(", last failure: cast result {}", uint32(_lastFailure)));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_bull_rush_rush::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_bull_rush_rush::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    std::unordered_set<ObjectGuid> _hit; // each enemy is knocked down once per rush
    uint32 _ticks = 0;
    uint32 _knockedDown = 0;
    SpellCastResult _lastFailure = SPELL_CAST_OK;
};

// 901023 - Rugged Tenacity: each hit taken is reduced by 0.045% of max health (Retail: Stamina x 0.00045 x 20,
// and 20 is Retail's health per Stamina). The amount follows max health, refreshed every 5 sec.
class spell_retail_racials_rugged_tenacity : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_rugged_tenacity);

    void CalcAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = true;
        if (Unit* owner = GetUnitOwner())
            amount = -int32(owner->GetMaxHealth() * RUGGED_TENACITY_PCT / 100.0f);
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* reduction = GetEffect(EFFECT_0))
            reduction->RecalculateAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_retail_racials_rugged_tenacity::CalcAmount, EFFECT_0, SPELL_AURA_MOD_DAMAGE_TAKEN);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_rugged_tenacity::HandleTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 901026 - Waste Not, Want Not: looting meat or fish (Trade Goods: Meat, which raw fish is too) gives one more,
// at most once every 6 sec.
class player_retail_racials_waste_not_want_not : public PlayerScript
{
public:
    player_retail_racials_waste_not_want_not() : PlayerScript("player_retail_racials_waste_not_want_not") { }

    void OnPlayerLootItem(Player* player, Item* item, uint32 /*count*/, ObjectGuid /*lootguid*/) override
    {
        if (!player || !item || !player->HasAura(SPELL_WASTE_NOT_WANT_NOT))
            return;

        ItemTemplate const* proto = item->GetTemplate();
        if (!proto || proto->Class != ITEM_CLASS_TRADE_GOODS || proto->SubClass != ITEM_SUBCLASS_MEAT)
            return;

        uint32 const now = uint32(GameTime::GetGameTimeMS().count());
        uint32& readyAt = _readyAt[player->GetGUID()];
        if (now < readyAt)
            return;

        readyAt = now + WASTE_NOT_COOLDOWN_MS;
        player->AddItem(proto->ItemId, 1);
    }

private:
    std::unordered_map<ObjectGuid, uint32> _readyAt;
};

void AddSC_racials_highmountain_tauren()
{
    RegisterSpellScript(spell_retail_racials_bull_rush);
    RegisterSpellScript(spell_retail_racials_bull_rush_rush);
    RegisterSpellScript(spell_retail_racials_rugged_tenacity);
    new player_retail_racials_waste_not_want_not();
}
