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
#include <cmath>

enum GoblinRacials
{
    SPELL_PACK_HOBGOBLIN       = 901090,
    SPELL_ROCKET_JUMP          = 901092,
    SPELL_BEST_DEALS_ANYWHERE  = 901095,

    NPC_GOBBER                 = 901090, // a banker: clicking him opens your bank, as any banker does
};

static constexpr Milliseconds GOBBER_DURATION = 60s;
static constexpr float GOBBER_DISTANCE = 2.0f;          // he turns up this far in front of you
static constexpr float GOBBER_FOLLOW_DISTANCE = 2.0f;
static constexpr float GOBBER_FOLLOW_ANGLE = float(M_PI) * 0.75f; // behind you, off your left shoulder
static constexpr float ROCKET_JUMP_SPEED_XY = 12.0f;   // with the height's 1.15 sec in the air, about 14 yards forward
static constexpr float ROCKET_JUMP_SPEED_Z = 11.0f;    // up about 3.1 yards
static constexpr Milliseconds ROCKET_JUMP_FLAMES = 500ms;
static constexpr float BEST_DEALS_DISCOUNT = 0.8f;     // Exalted's 20%

// 901090 - Pack Hobgoblin: Gobber comes for 1 min and follows you around; click him for your bank.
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
            gobber->GetMotionMaster()->MoveFollow(player, GOBBER_FOLLOW_DISTANCE, GOBBER_FOLLOW_ANGLE);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_retail_racials_pack_hobgoblin::HandleAfterCast);
    }
};

// 901092 - Rocket Jump: your rocket belt throws you up and forward, from wherever you are (a knockback: the client
// flies you, mid-jump too). Its flames are the state of the spell's second effect, an aura taken off half a second in.
class spell_retail_racials_rocket_jump : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_rocket_jump);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // Knocked back from a point just behind you: forward
        float o = caster->GetOrientation();
        caster->KnockbackFrom(caster->GetPositionX() - std::cos(o), caster->GetPositionY() - std::sin(o),
            ROCKET_JUMP_SPEED_XY, ROCKET_JUMP_SPEED_Z);

        caster->m_Events.AddEventAtOffset([caster]
        {
            caster->RemoveAurasDueToSpell(SPELL_ROCKET_JUMP);
        }, ROCKET_JUMP_FLAMES);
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
