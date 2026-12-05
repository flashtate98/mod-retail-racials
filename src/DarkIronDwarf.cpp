/*
 * Dark Iron Dwarf racials (skill line 797, spells 901080-901089).
 *
 * Forged in Flames is spell data. Mole Machine, Fireblood, Mass Production's speed and Dungeon Delver are scripted
 * here.
 *
 * Mole Machine destinations are drill sites placed in the world (gameobject 901081, ".gobject add 901081"). A Dark
 * Iron discovers one by clicking it, and each spawned site is one destination, named after the area it stands in.
 * Discoveries are kept per character in the characters database.
 */

#include "RetailRacials.h"
#include "Chat.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GameTime.h"
#include "Group.h"
#include "MapMgr.h"
#include "ObjectMgr.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <set>
#include <unordered_map>
#include <vector>

enum DarkIronDwarfRacials
{
    SPELL_MOLE_MACHINE          = 901080,
    SPELL_FIREBLOOD             = 901081,
    SPELL_FIREBLOOD_STRENGTH    = 901082,
    SPELL_FIREBLOOD_AGILITY     = 901083,
    SPELL_FIREBLOOD_INTELLECT   = 901084,
    SPELL_MASS_PRODUCTION       = 901085,
    SPELL_DUNGEON_DELVER        = 901087,
    SPELL_DUNGEON_DELVER_SPEED  = 901088,
    SPELL_MASS_PRODUCTION_SPEED = 901089, // -10% cast time on every spell: only on while a Blacksmithing recipe starts

    GO_MOLE_MACHINE             = 901080, // the one Mole Machine summons
    GO_MOLE_MACHINE_DRILL_SITE  = 901081, // a destination, placed in the world
    NPC_TEXT_MOLE_MACHINE       = 901080,
};

static constexpr Seconds MOLE_MACHINE_DURATION = 180s;
static constexpr float MOLE_MACHINE_DISTANCE = 3.0f;    // summoned this far in front of you
static constexpr float MOLE_MACHINE_LANDING = 3.0f;     // you come up this far in front of a drill site

// ---------------------------------------------------------------------------------------------------------------
// Mole Machine

// A character's discovered drill sites (gameobject spawn ids), read from the database the first time they're needed.
struct MoleMachineDiscoveries : public DataMap::Base
{
    std::set<ObjectGuid::LowType> sites;
    bool loaded = false;
};

static MoleMachineDiscoveries* Discoveries(Player* player)
{
    MoleMachineDiscoveries* discoveries = player->CustomData.GetDefault<MoleMachineDiscoveries>("RetailRacialsMoleMachine");
    if (!discoveries->loaded)
    {
        discoveries->loaded = true;
        if (QueryResult result = CharacterDatabase.Query("SELECT `spawn_id` FROM `character_retail_racials_mole_machine` WHERE `guid` = {}",
            player->GetGUID().GetCounter()))
        {
            do
                discoveries->sites.insert((*result)[0].Get<uint32>());
            while (result->NextRow());
        }
    }
    return discoveries;
}

struct MoleMachineDestination
{
    ObjectGuid::LowType site = 0;
    uint32 map = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f, o = 0.0f;
    std::string name;
};

// Where a drill site takes you: just in front of it, facing away from it. Its name is its area's.
static bool GetDestination(ObjectGuid::LowType site, LocaleConstant locale, MoleMachineDestination& dest)
{
    GameObjectData const* data = sObjectMgr->GetGameObjectData(site);
    if (!data || data->id != GO_MOLE_MACHINE_DRILL_SITE)
        return false;

    dest.site = site;
    dest.map = data->mapid;
    dest.o = data->orientation;
    dest.x = data->posX + MOLE_MACHINE_LANDING * std::cos(data->orientation);
    dest.y = data->posY + MOLE_MACHINE_LANDING * std::sin(data->orientation);
    dest.z = data->posZ + 0.5f;

    static std::mutex areaLock;
    static std::unordered_map<ObjectGuid::LowType, uint32> areas; // looking an area up can load terrain: once per site
    uint32 areaId;
    {
        std::lock_guard<std::mutex> guard(areaLock);
        auto itr = areas.find(site);
        if (itr == areas.end())
            itr = areas.emplace(site, sMapMgr->GetAreaId(PHASEMASK_NORMAL, data->mapid, data->posX, data->posY, data->posZ)).first;
        areaId = itr->second;
    }

    AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
    dest.name = area && area->area_name[locale] && *area->area_name[locale] ? area->area_name[locale] : "Unknown";
    return true;
}

// The summoned mole machines: whose each is, and where its owner went (0 until they pick), so their group can follow.
struct MoleMachine
{
    ObjectGuid owner;
    ObjectGuid::LowType destination = 0;
    Seconds expires = 0s;
};

static std::mutex s_moleMachinesLock;
static std::unordered_map<ObjectGuid, MoleMachine> s_moleMachines;

static void MoleMachineTravel(Player* player, MoleMachineDestination const& dest)
{
    player->TeleportTo(dest.map, dest.x, dest.y, dest.z, dest.o);
}

static void MoleMachineShowDestinations(Player* player, GameObject* machine)
{
    std::vector<MoleMachineDestination> list;
    LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
    for (ObjectGuid::LowType site : Discoveries(player)->sites)
    {
        MoleMachineDestination dest;
        if (GetDestination(site, locale, dest))
            list.push_back(dest);
    }
    std::sort(list.begin(), list.end(), [](MoleMachineDestination const& a, MoleMachineDestination const& b) { return a.name < b.name; });

    ClearGossipMenuFor(player);
    for (MoleMachineDestination const& dest : list)
        AddGossipItemFor(player, GOSSIP_ICON_TAXI, dest.name, GOSSIP_SENDER_MAIN, dest.site);
    SendGossipMenuFor(player, NPC_TEXT_MOLE_MACHINE, machine->GetGUID());
}

// 901080 - Mole Machine: not in instances or battlegrounds, and only once you've found somewhere to go. When the cast
// finishes, a mole machine comes up in front of you and asks where to.
class spell_retail_racials_mole_machine : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_mole_machine);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_DONT_REPORT;

        if (player->GetMap()->Instanceable())
            return SPELL_FAILED_NOT_HERE;

        if (Discoveries(player)->sites.empty())
        {
            ChatHandler(player->GetSession()).SendSysMessage("You haven't discovered anywhere for your Mole Machine to go yet.");
            return SPELL_FAILED_DONT_REPORT;
        }

        return SPELL_CAST_OK;
    }

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        Position pos = player->GetNearPosition(MOLE_MACHINE_DISTANCE, 0.0f);
        pos.SetOrientation(Position::NormalizeOrientation(player->GetOrientation() + float(M_PI)));
        GameObject* machine = player->GetMap()->SummonGameObject(GO_MOLE_MACHINE, pos, 0.0f, 0.0f, 0.0f, 0.0f,
            uint32(MOLE_MACHINE_DURATION.count()));
        if (!machine)
            return;

        machine->SetPhaseMask(player->GetPhaseMask(), true);
        machine->DespawnOrUnsummon(std::chrono::duration_cast<Milliseconds>(MOLE_MACHINE_DURATION));

        {
            std::lock_guard<std::mutex> guard(s_moleMachinesLock);
            Seconds now = GameTime::GetGameTime();
            for (auto itr = s_moleMachines.begin(); itr != s_moleMachines.end();)
                itr = itr->second.expires <= now ? s_moleMachines.erase(itr) : std::next(itr);

            MoleMachine& state = s_moleMachines[machine->GetGUID()];
            state.owner = player->GetGUID();
            state.expires = now + MOLE_MACHINE_DURATION;
        }

        MoleMachineShowDestinations(player, machine);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_mole_machine::CheckCast);
        AfterCast += SpellCastFn(spell_retail_racials_mole_machine::HandleAfterCast);
    }
};

// 901080 (gameobject) - the summoned mole machine. Its owner picks a destination (again, if they closed the menu);
// once they've gone, their group can click it to follow them there.
class go_retail_racials_mole_machine : public GameObjectScript
{
public:
    go_retail_racials_mole_machine() : GameObjectScript("go_retail_racials_mole_machine") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        MoleMachine state;
        {
            std::lock_guard<std::mutex> guard(s_moleMachinesLock);
            auto itr = s_moleMachines.find(go->GetGUID());
            if (itr == s_moleMachines.end())
                return true;
            state = itr->second;
        }

        if (player->GetGUID() == state.owner)
        {
            MoleMachineShowDestinations(player, go);
            return true;
        }

        MoleMachineDestination dest;
        Group* group = player->GetGroup();
        if (state.destination && group && group->IsMember(state.owner)
            && GetDestination(state.destination, player->GetSession()->GetSessionDbcLocale(), dest))
            MoleMachineTravel(player, dest);
        else
            ChatHandler(player->GetSession()).SendSysMessage("This mole machine isn't going your way.");

        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* go, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);

        MoleMachineDestination dest;
        if (!Discoveries(player)->sites.count(action) || !GetDestination(action, player->GetSession()->GetSessionDbcLocale(), dest))
            return true;

        {
            std::lock_guard<std::mutex> guard(s_moleMachinesLock);
            auto itr = s_moleMachines.find(go->GetGUID());
            if (itr == s_moleMachines.end() || itr->second.owner != player->GetGUID())
                return true;
            itr->second.destination = dest.site;
        }

        if (Group* group = player->GetGroup())
        {
            std::string text = player->GetName() + " tunneled to " + dest.name + ". Click the mole machine to follow.";
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->GetSource())
                    if (member != player && member->IsInMap(go) && member->IsWithinDist(go, 100.0f))
                        ChatHandler(member->GetSession()).SendSysMessage(text);
        }

        MoleMachineTravel(player, dest);
        return true;
    }
};

// 901081 (gameobject) - a Mole Machine drill site. Clicking one discovers it as a destination.
class go_retail_racials_mole_machine_drill_site : public GameObjectScript
{
public:
    go_retail_racials_mole_machine_drill_site() : GameObjectScript("go_retail_racials_mole_machine_drill_site") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        ObjectGuid::LowType site = go->GetSpawnId();
        if (!site || !player->HasSpell(SPELL_MOLE_MACHINE))
            return true;

        MoleMachineDestination dest;
        if (!GetDestination(site, player->GetSession()->GetSessionDbcLocale(), dest))
            return true;

        ChatHandler handler(player->GetSession());
        if (!Discoveries(player)->sites.insert(site).second)
        {
            handler.PSendSysMessage("Your Mole Machine can already reach {}.", dest.name);
            return true;
        }

        CharacterDatabase.Execute("REPLACE INTO `character_retail_racials_mole_machine` (`guid`, `spawn_id`) VALUES ({}, {})",
            player->GetGUID().GetCounter(), site);
        handler.PSendSysMessage("Mole Machine destination discovered: {}.", dest.name);
        return true;
    }
};

// A deleted character's discoveries go with it.
class player_retail_racials_mole_machine : public PlayerScript
{
public:
    player_retail_racials_mole_machine() : PlayerScript("player_retail_racials_mole_machine", { PLAYERHOOK_ON_DELETE_FROM_DB }) { }

    void OnPlayerDeleteFromDB(CharacterDatabaseTransaction trans, uint32 guid) override
    {
        trans->Append("DELETE FROM `character_retail_racials_mole_machine` WHERE `guid` = {}", guid);
    }
};

// ---------------------------------------------------------------------------------------------------------------
// Fireblood

// 901081 - Fireblood: removes the poison, disease, curse, magic and bleed effects on you, then raises your highest of
// Strength, Agility and Intellect by 2 per level, plus 2 per 3 levels for each effect removed, for 8 sec.
class spell_retail_racials_fireblood : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_fireblood);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIREBLOOD_STRENGTH, SPELL_FIREBLOOD_AGILITY, SPELL_FIREBLOOD_INTELLECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::vector<std::pair<uint32, ObjectGuid>> removable;
        for (auto const& [spellId, app] : caster->GetAppliedAuras())
        {
            Aura const* aura = app->GetBase();
            if (app->IsPositive() || aura->IsPassive())
                continue;

            SpellInfo const* info = aura->GetSpellInfo();
            bool dispelled = info->Dispel == DISPEL_MAGIC || info->Dispel == DISPEL_CURSE || info->Dispel == DISPEL_DISEASE
                || info->Dispel == DISPEL_POISON;
            bool bleed = (info->GetAllEffectsMechanicMask() & (UI64LIT(1) << MECHANIC_BLEED)) != 0;
            std::pair<uint32, ObjectGuid> key(spellId, aura->GetCasterGUID());
            if ((dispelled || bleed) && std::find(removable.begin(), removable.end(), key) == removable.end())
                removable.push_back(key);
        }

        uint32 removed = 0;
        for (auto const& [spellId, casterGuid] : removable)
        {
            if (!caster->HasAura(spellId, casterGuid))
                continue;
            caster->RemoveAurasDueToSpell(spellId, casterGuid, 0, AURA_REMOVE_BY_ENEMY_SPELL);
            ++removed;
        }

        uint32 level = caster->GetLevel();
        int32 amount = int32(level * 2 + removed * (level * 2 / 3));

        uint32 buff = SPELL_FIREBLOOD_STRENGTH;
        float best = caster->GetStat(STAT_STRENGTH);
        if (caster->GetStat(STAT_AGILITY) > best)
        {
            buff = SPELL_FIREBLOOD_AGILITY;
            best = caster->GetStat(STAT_AGILITY);
        }
        if (caster->GetStat(STAT_INTELLECT) > best)
            buff = SPELL_FIREBLOOD_INTELLECT;

        caster->CastCustomSpell(buff, SPELLVALUE_BASE_POINT0, amount, caster, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_fireblood::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// ---------------------------------------------------------------------------------------------------------------
// Mass Production

// Mass Production: Blacksmithing recipes cast 10% faster. A spell modifier can't single out recipes (they have no
// spell family), so 901089, which speeds up every cast, goes on just as a recipe starts and comes off once its cast
// time is set. If a cast fails before that, the next one takes it off first.
struct MassProductionState : public DataMap::Base
{
    Spell const* spell = nullptr;
};

static bool IsBlacksmithingRecipe(SpellInfo const* spellInfo)
{
    SkillLineAbilityMapBounds bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spellInfo->Id);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
        if (itr->second->SkillLine == SKILL_BLACKSMITHING)
            return true;
    return false;
}

class spell_all_retail_racials_mass_production : public AllSpellScript
{
public:
    spell_all_retail_racials_mass_production() : AllSpellScript("spell_all_retail_racials_mass_production",
        { ALLSPELLHOOK_CAN_PREPARE, ALLSPELLHOOK_ON_PREPARE }) { }

    bool CanPrepare(Spell* spell, SpellCastTargets const* /*targets*/, AuraEffect const* /*triggeredByAura*/) override
    {
        Player* player = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return true;

        MassProductionState* state = player->CustomData.GetDefault<MassProductionState>("RetailRacialsMassProduction");
        if (state->spell)
        {
            player->RemoveAurasDueToSpell(SPELL_MASS_PRODUCTION_SPEED);
            state->spell = nullptr;
        }

        if (player->HasAura(SPELL_MASS_PRODUCTION) && IsBlacksmithingRecipe(spell->GetSpellInfo()))
            if (player->AddAura(SPELL_MASS_PRODUCTION_SPEED, player))
                state->spell = spell;

        return true;
    }

    void OnSpellPrepare(Spell* spell, Unit* caster, SpellInfo const* /*spellInfo*/) override
    {
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player)
            return;

        MassProductionState* state = player->CustomData.GetDefault<MassProductionState>("RetailRacialsMassProduction");
        if (state->spell != spell)
            return;

        player->RemoveAurasDueToSpell(SPELL_MASS_PRODUCTION_SPEED);
        state->spell = nullptr;
    }
};

// ---------------------------------------------------------------------------------------------------------------
// Dungeon Delver

// 901087 - Dungeon Delver: checked each second; indoors, 901088 (+4% run speed) is on you.
class spell_retail_racials_dungeon_delver : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_dungeon_delver);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DUNGEON_DELVER_SPEED });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        bool indoors = !target->IsOutdoors();
        bool fast = target->HasAura(SPELL_DUNGEON_DELVER_SPEED);
        if (indoors && !fast)
            target->CastSpell(target, SPELL_DUNGEON_DELVER_SPEED, true);
        else if (!indoors && fast)
            target->RemoveAurasDueToSpell(SPELL_DUNGEON_DELVER_SPEED);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DUNGEON_DELVER_SPEED);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_dungeon_delver::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_dungeon_delver::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_racials_dark_iron_dwarf()
{
    RegisterSpellScript(spell_retail_racials_mole_machine);
    new go_retail_racials_mole_machine();
    new go_retail_racials_mole_machine_drill_site();
    new player_retail_racials_mole_machine();
    RegisterSpellScript(spell_retail_racials_fireblood);
    new spell_all_retail_racials_mass_production();
    RegisterSpellScript(spell_retail_racials_dungeon_delver);
}
