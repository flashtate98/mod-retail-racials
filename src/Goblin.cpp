/*
 * Goblin racials (skill line 798, spells 901090-901095).
 *
 * Time is Money and Better Living Through Chemistry are spell data; Rocket Barrage is spell data plus its
 * spell_bonus_data row. Pack Hobgoblin, Rocket Jump and Best Deals Anywhere are scripted here.
 */

#include "RetailRacials.h"
#include "MotionMaster.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include <algorithm>

enum GoblinRacials
{
    SPELL_PACK_HOBGOBLIN       = 901090,
    SPELL_ROCKET_JUMP          = 901092,
    SPELL_BEST_DEALS_ANYWHERE  = 901095,

    NPC_GOBBER                 = 901090, // a banker: clicking him opens your bank, as any banker does
};

static constexpr Milliseconds GOBBER_DURATION = 60s;
static constexpr float GOBBER_DISTANCE = 2.0f;          // he turns up this far in front of you
static constexpr float ROCKET_JUMP_DISTANCE = 20.0f;
static constexpr float ROCKET_JUMP_SPEED_Z = 7.5f;     // Retail's: as high as a jump goes, it's about 1.5 yards
static constexpr float JUMP_GRAVITY = 19.291105f;      // Movement::gravity
static constexpr float BEST_DEALS_DISCOUNT = 0.8f;     // Exalted's 20%

// 901090 - Pack Hobgoblin: Gobber comes for 1 min, facing you, and opens your bank.
class spell_retail_racials_pack_hobgoblin : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_pack_hobgoblin);

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        Position pos = player->GetNearPosition(GOBBER_DISTANCE, 0.0f);
        pos.SetOrientation(Position::NormalizeOrientation(player->GetOrientation() + float(M_PI)));
        if (TempSummon* gobber = player->SummonCreature(NPC_GOBBER, pos, TEMPSUMMON_TIMED_DESPAWN, uint32(GOBBER_DURATION.count())))
        {
            gobber->SetLevel(player->GetLevel());
            player->GetSession()->SendShowBank(gobber->GetGUID());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_retail_racials_pack_hobgoblin::HandleAfterCast);
    }
};

// 901092 - Rocket Jump: 20 yards forward, or up to whatever is in the way.
class spell_retail_racials_rocket_jump : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_rocket_jump);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Position dest = caster->GetFirstCollisionPosition(ROCKET_JUMP_DISTANCE, 0.0f);
        float dist = caster->GetExactDist2d(dest.GetPositionX(), dest.GetPositionY());
        if (dist < 1.0f)
            return;

        // Up and back down in 2 * speedZ / gravity seconds, covering the distance meanwhile
        float speedXY = dist * JUMP_GRAVITY / (2.0f * ROCKET_JUMP_SPEED_Z);
        caster->GetMotionMaster()->MoveJump(dest, speedXY, ROCKET_JUMP_SPEED_Z);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_rocket_jump::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901095 - Best Deals Anywhere: every vendor, trainer, flight master and repair gives you the Exalted discount.
class player_retail_racials_best_deals_anywhere : public PlayerScript
{
public:
    player_retail_racials_best_deals_anywhere() : PlayerScript("player_retail_racials_best_deals_anywhere",
        { PLAYERHOOK_ON_GET_REPUTATION_PRICE_DISCOUNT }) { }

    using PlayerScript::OnPlayerGetReputationPriceDiscount;

    void OnPlayerGetReputationPriceDiscount(Player const* player, FactionTemplateEntry const* /*factionTemplate*/, float& discount) override
    {
        if (player->HasAura(SPELL_BEST_DEALS_ANYWHERE))
            discount = std::min(discount, BEST_DEALS_DISCOUNT);
    }
};

void AddSC_racials_goblin()
{
    RegisterSpellScript(spell_retail_racials_pack_hobgoblin);
    RegisterSpellScript(spell_retail_racials_rocket_jump);
    new player_retail_racials_best_deals_anywhere();
}
