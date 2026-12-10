/*
 * Earthen racials (skill line 802, spells 901130-901137 for now).
 *
 * Titan-Wrought Frame is spell data. Wide-Eyed Wonder's exploration experience and Hyper Productive's extra gems are
 * scripted here, behind the dummy effects of those passives. Hyper Productive's Finesse 25 is a 25% chance of one more
 * gem, the way Haranir's One With Nature turns Finesse 10 into a 10% chance of one more herb.
 *
 * Azerite Surge is Retail's empowered spell on a 3.3.5 channel. The charge (901133) is a 2.5 sec channel; pressing it
 * again releases it, and it lets go by itself when full. How long it charged picks the stage: I under 0.8 sec, II
 * under 1.7 sec, III after that. Each stage adds a spell to the ones before it: 901134 burns enemies in front, 901135
 * heals allies in front, 901136 burns the healthiest enemy in front again. Their amounts are spell_bonus_data rows.
 * The 2 min cooldown starts on the release, so an interrupted charge costs nothing.
 *
 * Quiet Contemplation (901137) is spell data: Food made the racial, seated and out of combat.
 *
 * Not yet: Ingest Minerals.
 */

#include "RetailRacials.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "Item.h"
#include "Random.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"

enum EarthenRacials
{
    SPELL_WIDE_EYED_WONDER    = 901131,
    SPELL_HYPER_PRODUCTIVE    = 901132,
    SPELL_AZERITE_SURGE       = 901133,
    SPELL_AZERITE_SURGE_I     = 901134,
    SPELL_AZERITE_SURGE_II    = 901135,
    SPELL_AZERITE_SURGE_III   = 901136,
};

static constexpr uint32 WIDE_EYED_WONDER_BONUS_PCT = 200;
static constexpr float HYPER_PRODUCTIVE_CHANCE = 25.0f;
static constexpr int32 AZERITE_SURGE_STAGE_II_MS = 800;     // the marks on the cast bar sit at these times
static constexpr int32 AZERITE_SURGE_STAGE_III_MS = 1700;
static constexpr uint32 AZERITE_SURGE_COOLDOWN_MS = 2 * MINUTE * IN_MILLISECONDS;

class player_retail_racials_earthen : public PlayerScript
{
public:
    player_retail_racials_earthen() : PlayerScript("player_retail_racials_earthen",
        { PLAYERHOOK_ON_GIVE_EXP, PLAYERHOOK_ON_LOOT_ITEM }) { }

    using PlayerScript::OnPlayerGiveXP;
    using PlayerScript::OnPlayerLootItem;

    // 901131 - Wide-Eyed Wonder: 200% more experience for discovering an area.
    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* /*victim*/, uint8 xpSource) override
    {
        if (xpSource == XPSOURCE_EXPLORE && player->HasAura(SPELL_WIDE_EYED_WONDER))
            amount += amount * WIDE_EYED_WONDER_BONUS_PCT / 100;
    }

    // 901132 - Hyper Productive: a 25% chance of one more of each gem you get from a mining node or from prospecting.
    void OnPlayerLootItem(Player* player, Item* item, uint32 /*count*/, ObjectGuid lootguid) override
    {
        if (!item || item->GetTemplate()->Class != ITEM_CLASS_GEM || !player->HasAura(SPELL_HYPER_PRODUCTIVE))
            return;

        if (!IsMiningNode(player, lootguid) && !lootguid.IsItem())    // an item's loot is prospecting's
            return;

        if (roll_chance_f(HYPER_PRODUCTIVE_CHANCE))
            player->AddItem(item->GetEntry(), 1);
    }

private:
    static bool IsMiningNode(Player* player, ObjectGuid lootguid)
    {
        if (!lootguid.IsGameObject())
            return false;

        GameObject* go = player->GetMap()->GetGameObject(lootguid);
        if (!go)
            return false;

        LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
        if (!lock)
            return false;

        for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
            if (lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == LOCKTYPE_MINING)
                return true;
        return false;
    }
};

// Lets an Azerite Surge charge go at the stage it reached, and starts the cooldown.
static void ReleaseAzeriteSurge(Unit* caster, int32 chargedMs)
{
    caster->CastSpell(caster, SPELL_AZERITE_SURGE_I, true);
    if (chargedMs >= AZERITE_SURGE_STAGE_II_MS)
        caster->CastSpell(caster, SPELL_AZERITE_SURGE_II, true);
    if (chargedMs >= AZERITE_SURGE_STAGE_III_MS)
        caster->CastSpell(caster, SPELL_AZERITE_SURGE_III, true);

    if (Player* player = caster->ToPlayer())
    {
        player->GetSpellHistory()->AddCooldown(SPELL_AZERITE_SURGE, 0, Milliseconds(AZERITE_SURGE_COOLDOWN_MS));
        WorldPacket data;
        player->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_NONE, SPELL_AZERITE_SURGE, AZERITE_SURGE_COOLDOWN_MS);
        player->SendDirectMessage(&data);
    }
}

// 901133 - Azerite Surge: pressed again while charging, it releases the charge instead of starting a new one.
class spell_retail_racials_azerite_surge : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_azerite_surge);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_AZERITE_SURGE_I, SPELL_AZERITE_SURGE_II, SPELL_AZERITE_SURGE_III });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        Spell* charge = caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!charge || charge == GetSpell() || charge->GetSpellInfo()->Id != SPELL_AZERITE_SURGE)
            return SPELL_CAST_OK;

        Aura* aura = caster->GetAura(SPELL_AZERITE_SURGE, caster->GetGUID());
        int32 chargedMs = aura ? aura->GetMaxDuration() - aura->GetDuration() : 0;

        // Removed by default, not by expiring: only a full charge releases from the aura's own end.
        caster->RemoveAurasDueToSpell(SPELL_AZERITE_SURGE, caster->GetGUID());
        charge->SendChannelUpdate(0);
        charge->finish();

        ReleaseAzeriteSurge(caster, chargedMs);
        return SPELL_FAILED_DONT_REPORT;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_azerite_surge::CheckCast);
    }
};

// 901133 - Azerite Surge: a full charge lets go by itself, at stage III.
class spell_retail_racials_azerite_surge_aura : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_azerite_surge_aura);

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            ReleaseAzeriteSurge(GetTarget(), aurEff->GetBase()->GetMaxDuration());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_azerite_surge_aura::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901136 - Azerite Surge III: of the enemies in front, only the one with the most health.
class spell_retail_racials_azerite_surge_iii : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_azerite_surge_iii);

    void PickHealthiest(std::list<WorldObject*>& targets)
    {
        WorldObject* healthiest = nullptr;
        for (WorldObject* target : targets)
            if (Unit* unit = target->ToUnit())
                if (!healthiest || unit->GetHealth() > healthiest->ToUnit()->GetHealth())
                    healthiest = target;

        targets.clear();
        if (healthiest)
            targets.push_back(healthiest);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_retail_racials_azerite_surge_iii::PickHealthiest, EFFECT_0, TARGET_UNIT_CONE_ENEMY_104);
    }
};

void AddSC_racials_earthen()
{
    new player_retail_racials_earthen();
    RegisterSpellAndAuraScriptPair(spell_retail_racials_azerite_surge, spell_retail_racials_azerite_surge_aura);
    RegisterSpellScript(spell_retail_racials_azerite_surge_iii);
}
