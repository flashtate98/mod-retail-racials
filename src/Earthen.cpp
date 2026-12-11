/*
 * Earthen racials (skill line 802, spells 901130-901139, and 900210-900227 for the gems' Well Feds).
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
 * Ingest Minerals (901138): Earthen can't eat or drink. Cast on a gem, it sits her down to eat it for 4 sec
 * (Ingesting, 901139), then takes the gem and gives the Well Fed of its color until she eats another: 900210-900217
 * uncut, 900220-900227 cut (twice as much). Vanilla's uncut gems are all "simple" and get their color from the table
 * below; later uncut gems have their color as their subclass, and cut gems have gem properties. The Well Feds grow
 * with her level (spell data), so they are re-applied when she levels. An Earthen without one gets uncut red.
 */

#include "RetailRacials.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "Item.h"
#include "Random.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "Chat.h"
#include "SpellScript.h"
#include <unordered_map>

enum EarthenRacials
{
    SPELL_WIDE_EYED_WONDER    = 901131,
    SPELL_HYPER_PRODUCTIVE    = 901132,
    SPELL_AZERITE_SURGE       = 901133,
    SPELL_AZERITE_SURGE_I     = 901134,
    SPELL_AZERITE_SURGE_II    = 901135,
    SPELL_AZERITE_SURGE_III   = 901136,
    SPELL_INGEST_MINERALS     = 901138,
    SPELL_INGESTING           = 901139,
    SPELL_WELL_FED_UNCUT      = 900210,    // + the color below
    SPELL_WELL_FED_CUT        = 900220,
};

enum EarthenGemColor : uint8
{
    GEM_RED, GEM_BLUE, GEM_YELLOW, GEM_PURPLE, GEM_GREEN, GEM_ORANGE, GEM_PRISMATIC, GEM_META,
    GEM_COLOR_COUNT,
    GEM_NONE = 0xFF,
};

static constexpr uint32 WIDE_EYED_WONDER_BONUS_PCT = 200;
static constexpr float HYPER_PRODUCTIVE_CHANCE = 25.0f;
static constexpr int32 AZERITE_SURGE_STAGE_II_MS = 800;     // the marks on the cast bar sit at these times
static constexpr int32 AZERITE_SURGE_STAGE_III_MS = 1700;
static constexpr uint32 AZERITE_SURGE_COOLDOWN_MS = 2 * MINUTE * IN_MILLISECONDS;

// The color of a gem an Earthen can eat, or GEM_NONE.
static EarthenGemColor GemColor(ItemTemplate const* proto)
{
    if (!proto || proto->Class != ITEM_CLASS_GEM || proto->Quality == ITEM_QUALITY_POOR)
        return GEM_NONE;

    switch (proto->SubClass)
    {
        case ITEM_SUBCLASS_GEM_RED:       return GEM_RED;
        case ITEM_SUBCLASS_GEM_BLUE:      return GEM_BLUE;
        case ITEM_SUBCLASS_GEM_YELLOW:    return GEM_YELLOW;
        case ITEM_SUBCLASS_GEM_PURPLE:    return GEM_PURPLE;
        case ITEM_SUBCLASS_GEM_GREEN:     return GEM_GREEN;
        case ITEM_SUBCLASS_GEM_ORANGE:    return GEM_ORANGE;
        case ITEM_SUBCLASS_GEM_PRISMATIC: return GEM_PRISMATIC;
        case ITEM_SUBCLASS_GEM_META:      return GEM_META;
        default: break;
    }

    // Vanilla's uncut gems, and pearls: "simple", colored by what they look like.
    static std::unordered_map<uint32, EarthenGemColor> const simple =
    {
        { 774, GEM_GREEN },       // Malachite
        { 818, GEM_ORANGE },      // Tigerseye
        { 1210, GEM_PURPLE },     // Shadowgem
        { 1206, GEM_GREEN },      // Moss Agate
        { 1705, GEM_BLUE },       // Lesser Moonstone
        { 1529, GEM_GREEN },      // Jade
        { 3864, GEM_YELLOW },     // Citrine
        { 7909, GEM_BLUE },       // Aquamarine
        { 7910, GEM_RED },        // Star Ruby
        { 12361, GEM_BLUE },      // Blue Sapphire
        { 12363, GEM_PURPLE },    // Arcane Crystal
        { 12364, GEM_GREEN },     // Huge Emerald
        { 12799, GEM_ORANGE },    // Large Opal
        { 12800, GEM_PRISMATIC }, // Azerothian Diamond
        { 11382, GEM_RED },       // Blood of the Mountain
        { 19774, GEM_PURPLE },    // Souldarite
        { 5498, GEM_BLUE },       // Small Lustrous Pearl
        { 5500, GEM_PRISMATIC },  // Iridescent Pearl
        { 7971, GEM_PURPLE },     // Black Pearl
        { 13926, GEM_YELLOW },    // Golden Pearl
        { 24478, GEM_BLUE },      // Jaggal Pearl
        { 24479, GEM_PURPLE },    // Shadow Pearl
        { 36783, GEM_BLUE },      // Northsea Pearl
        { 36784, GEM_BLUE },      // Siren's Tear
    };

    auto found = simple.find(proto->ItemId);
    return found != simple.end() ? found->second : GEM_NONE;
}

static bool IsCutGem(ItemTemplate const* proto)
{
    return proto->GemProperties != 0;
}

static bool HasGemWellFed(Player* player)
{
    for (uint8 color = 0; color < GEM_COLOR_COUNT; ++color)
        if (player->HasAura(SPELL_WELL_FED_UNCUT + color) || player->HasAura(SPELL_WELL_FED_CUT + color))
            return true;
    return false;
}

// Gives the Well Fed of a gem, in place of any other.
static void GiveGemWellFed(Player* player, EarthenGemColor color, bool cut)
{
    for (uint8 other = 0; other < GEM_COLOR_COUNT; ++other)
    {
        player->RemoveAurasDueToSpell(SPELL_WELL_FED_UNCUT + other);
        player->RemoveAurasDueToSpell(SPELL_WELL_FED_CUT + other);
    }

    player->CastSpell(player, (cut ? SPELL_WELL_FED_CUT : SPELL_WELL_FED_UNCUT) + color, true);
}

// The gem each Earthen is eating, until Ingesting ends.
static std::unordered_map<ObjectGuid, ObjectGuid> s_ingesting;

static bool IsEarthen(Player* player)
{
    return player->HasSpell(SPELL_INGEST_MINERALS);
}

class player_retail_racials_earthen : public PlayerScript
{
public:
    player_retail_racials_earthen() : PlayerScript("player_retail_racials_earthen",
        { PLAYERHOOK_ON_GIVE_EXP, PLAYERHOOK_ON_LOOT_ITEM, PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LEVEL_CHANGED }) { }

    using PlayerScript::OnPlayerGiveXP;
    using PlayerScript::OnPlayerLootItem;
    using PlayerScript::OnPlayerLogin;
    using PlayerScript::OnPlayerLevelChanged;

    // 901138 - Ingest Minerals: an Earthen is never without a Well Fed; uncut red until she eats a gem.
    void OnPlayerLogin(Player* player) override
    {
        if (IsEarthen(player) && !HasGemWellFed(player))
            GiveGemWellFed(player, GEM_RED, false);
    }

    // The Well Feds grow with her level, but an aura keeps the amount it was cast with.
    void OnPlayerLevelChanged(Player* player, uint8 /*oldLevel*/) override
    {
        for (uint8 color = 0; color < GEM_COLOR_COUNT; ++color)
        {
            for (uint32 base : { uint32(SPELL_WELL_FED_UNCUT), uint32(SPELL_WELL_FED_CUT) })
            {
                if (player->HasAura(base + color))
                {
                    player->RemoveAurasDueToSpell(base + color);
                    player->CastSpell(player, base + color, true);
                    return;
                }
            }
        }
    }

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

// 901138 - Ingest Minerals: on a gem she can eat, sits her down to eat it.
class spell_retail_racials_ingest_minerals : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_ingest_minerals);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INGESTING, SPELL_WELL_FED_UNCUT, SPELL_WELL_FED_CUT + GEM_COLOR_COUNT - 1 });
    }

    SpellCastResult CheckCast()
    {
        Item* gem = GetExplTargetItem();
        if (!gem || GemColor(gem->GetTemplate()) == GEM_NONE || gem->GetOwnerGUID() != GetCaster()->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        Item* gem = GetExplTargetItem();
        if (!gem || !caster->IsPlayer())
            return;

        s_ingesting[caster->GetGUID()] = gem->GetGUID();
        caster->CastSpell(caster, SPELL_INGESTING, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_ingest_minerals::CheckCast);
        AfterCast += SpellCastFn(spell_retail_racials_ingest_minerals::HandleAfterCast);
    }
};

// 901139 - Ingesting: eaten to the end, the gem is gone and its Well Fed comes. Standing up keeps the gem.
class spell_retail_racials_ingesting : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_ingesting);

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        auto eating = s_ingesting.find(player->GetGUID());
        if (eating == s_ingesting.end())
            return;

        ObjectGuid gemGuid = eating->second;
        s_ingesting.erase(eating);

        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Item* gem = player->GetItemByGuid(gemGuid);
        if (!gem)
            return;

        ItemTemplate const* proto = gem->GetTemplate();
        EarthenGemColor color = GemColor(proto);
        if (color == GEM_NONE)
            return;

        bool cut = IsCutGem(proto);
        uint32 count = 1;
        player->DestroyItemCount(gem, count, true);
        GiveGemWellFed(player, color, cut);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_ingesting::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Earthen can't eat or drink: no food or drink items, feasts or other food spells.
class spell_retail_racials_earthen_no_food : public AllSpellScript
{
public:
    spell_retail_racials_earthen_no_food() : AllSpellScript("spell_retail_racials_earthen_no_food",
        { ALLSPELLHOOK_ON_SPELL_CHECK_CAST }) { }

    void OnSpellCheckCast(Spell* spell, bool /*strict*/, SpellCastResult& res) override
    {
        if (res != SPELL_CAST_OK)
            return;

        Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
        if (!player || !IsEarthen(player) || !IsFoodOrDrink(spell))
            return;

        ChatHandler(player->GetSession()).SendNotification("Earthen can't eat or drink. Ingest a gem instead.");
        res = SPELL_FAILED_DONT_REPORT;
    }

private:
    static bool IsFoodOrDrink(Spell* spell)
    {
        if (Item* item = spell->m_CastItem)
            if (ItemTemplate const* proto = item->GetTemplate())
                if (proto->Class == ITEM_CLASS_CONSUMABLE && proto->SubClass == ITEM_SUBCLASS_FOOD)
                    return true;

        uint32 category = spell->GetSpellInfo()->GetCategory();
        return category == SPELL_CATEGORY_FOOD || category == SPELL_CATEGORY_DRINK;
    }
};

void AddSC_racials_earthen()
{
    new player_retail_racials_earthen();
    RegisterSpellAndAuraScriptPair(spell_retail_racials_azerite_surge, spell_retail_racials_azerite_surge_aura);
    RegisterSpellScript(spell_retail_racials_azerite_surge_iii);
    RegisterSpellScript(spell_retail_racials_ingest_minerals);
    RegisterSpellScript(spell_retail_racials_ingesting);
    new spell_retail_racials_earthen_no_food();
}
