/*
 * Earthen racials (skill line 802, spells 901130-901132 for now).
 *
 * Titan-Wrought Frame is spell data. Wide-Eyed Wonder's exploration experience and Hyper Productive's extra gems are
 * scripted here, behind the dummy effects of those passives. Hyper Productive's Finesse 25 is a 25% chance of one more
 * gem, the way Haranir's One With Nature turns Finesse 10 into a 10% chance of one more herb.
 *
 * Not yet: Ingest Minerals, Quiet Contemplation and Azerite Surge.
 */

#include "RetailRacials.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "Item.h"
#include "Random.h"

enum EarthenRacials
{
    SPELL_WIDE_EYED_WONDER    = 901131,
    SPELL_HYPER_PRODUCTIVE    = 901132,
};

static constexpr uint32 WIDE_EYED_WONDER_BONUS_PCT = 200;
static constexpr float HYPER_PRODUCTIVE_CHANCE = 25.0f;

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

void AddSC_racials_earthen()
{
    new player_retail_racials_earthen();
}
