/*
 * Haranir racials (skill line 799, spells 901100-901105).
 *
 * Lash Out is spell data. One With Nature's Herbalism bonus and Subterranean Predator's damage bonus are spell data
 * too; One With Nature's Finesse and Subterranean Predator's experience bonus are scripted here, behind the dummy
 * effects of those passives. Retail's Aberrations don't exist in Wrath, so Subterranean Predator covers Beasts and
 * Elementals.
 *
 * Thorn Bloom (901103, with its halves 901104 and 901105) is spell data plus spell_bonus_data rows.
 *
 * Not yet: Rootwalking (waits for Harandar).
 */

#include "RetailRacials.h"
#include "Creature.h"
#include "Item.h"
#include "Random.h"

enum HaranirRacials
{
    SPELL_ONE_WITH_NATURE        = 901101,
    SPELL_SUBTERRANEAN_PREDATOR  = 901102,
};

static constexpr float ONE_WITH_NATURE_FINESSE_CHANCE = 10.0f;   // percent: one more of the herb you gathered
static constexpr uint32 SUBTERRANEAN_PREDATOR_XP_PCT = 10;

class player_retail_racials_haranir : public PlayerScript
{
public:
    player_retail_racials_haranir() : PlayerScript("player_retail_racials_haranir",
        { PLAYERHOOK_ON_GIVE_EXP, PLAYERHOOK_ON_LOOT_ITEM }) { }

    using PlayerScript::OnPlayerGiveXP;
    using PlayerScript::OnPlayerLootItem;

    // 901102 - Subterranean Predator: 10% more experience for killing Beasts and Elementals.
    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        if (xpSource != XPSOURCE_KILL || !victim || !player->HasAura(SPELL_SUBTERRANEAN_PREDATOR))
            return;

        uint32 type = victim->GetCreatureType();
        if (type == CREATURE_TYPE_BEAST || type == CREATURE_TYPE_ELEMENTAL)
            amount += amount * SUBTERRANEAN_PREDATOR_XP_PCT / 100;
    }

    // 901101 - One With Nature (Finesse): a chance of one more of each herb you gather from a herb node.
    void OnPlayerLootItem(Player* player, Item* item, uint32 /*count*/, ObjectGuid lootguid) override
    {
        if (!item || !lootguid.IsGameObject() || !player->HasAura(SPELL_ONE_WITH_NATURE))
            return;

        ItemTemplate const* proto = item->GetTemplate();
        if (proto->Class != ITEM_CLASS_TRADE_GOODS || proto->SubClass != ITEM_SUBCLASS_HERB)
            return;

        if (roll_chance_f(ONE_WITH_NATURE_FINESSE_CHANCE))
            player->AddItem(proto->ItemId, 1);
    }
};

void AddSC_racials_haranir()
{
    new player_retail_racials_haranir();
}
