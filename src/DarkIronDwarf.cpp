/*
 * Dark Iron Dwarf racials (skill line 797, spells 901080-901089).
 *
 * Forged in Flames is spell data. Mole Machine, Fireblood, Mass Production's speed and Dungeon Delver are scripted
 * here.
 *
 * Mole Machine destinations are dormant mole machines placed in the world (gameobject 901081,
 * ".gobject add 901081"). A Dark Iron unlocks one by clicking it; it stays in view until they leave the zone, and
 * after that they no longer see it. Each placed machine is one destination, named after the area it stands in, and
 * listed under its continent. Unlocks are kept per character in the characters database.
 *
 * Travelling: you climb into the summoned machine (hidden and rooted), it burrows, and you load in where you're
 * going; there a machine bursts out of the ground, you step out, and it goes back under.
 */

#include "RetailRacials.h"
#include "Chat.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "Group.h"
#include "MapMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include <algorithm>
#include <cmath>
#include <map>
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

    // Brewfest's mole machine spells: hidden (stealth) and rooted inside the machine; the landing animation stepping out
    SPELL_MOLE_MACHINE_HIDE     = 47521,
    SPELL_MOLE_MACHINE_LAND     = 47676,

    MODEL_INVISIBLE             = 11686,  // the invisible stalker's
    KIT_MOLE_MACHINE_SHAKE      = 8423,   // Brewfest's mole machine: the ground shakes as one comes up

    GO_MOLE_MACHINE             = 901080, // the one Mole Machine summons, and the one you come out of
    GO_MOLE_MACHINE_DORMANT     = 901081, // a destination, placed in the world
    NPC_TEXT_MOLE_MACHINE       = 901080,

    GOSSIP_SENDER_CONTINENT     = 1,      // action: map id
    GOSSIP_SENDER_DESTINATION   = 2,      // action: dormant machine spawn id
};

static constexpr Seconds MOLE_MACHINE_DURATION = 180s;
static constexpr float MOLE_MACHINE_DISTANCE = 3.0f;        // summoned this far in front of you
static constexpr float MOLE_MACHINE_LANDING = 4.0f;         // you come up this far in front of a dormant machine
static constexpr float MOLE_MACHINE_FOLLOW_RANGE = 40.0f;   // group members this close can follow you through it
static constexpr Milliseconds MOLE_MACHINE_BURROW = 2000ms; // in the machine, until the loading screen
static constexpr Milliseconds MOLE_MACHINE_STEP_OUT = 2500ms; // after it bursts out, until you step out
static constexpr Milliseconds MOLE_MACHINE_CLOSE = 4500ms;  // after it bursts out, until it goes back under
static constexpr float MOLE_MACHINE_RUN_OUT = 4.0f;         // you run this far out of it

// ---------------------------------------------------------------------------------------------------------------
// Mole Machine

// A character's unlocked dormant machines (gameobject spawn ids), read from the database the first time they're
// needed. Those unlocked in the current zone stay in view until the character leaves it.
struct MoleMachineDiscoveries : public DataMap::Base
{
    std::set<ObjectGuid::LowType> sites;
    std::set<ObjectGuid::LowType> stillVisible;
    uint32 stillVisibleZone = 0;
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

// Where a dormant machine takes you: just in front of it, facing away from it. Its name is its area's.
static bool GetDestination(ObjectGuid::LowType site, LocaleConstant locale, MoleMachineDestination& dest)
{
    GameObjectData const* data = sObjectMgr->GetGameObjectData(site);
    if (!data || data->id != GO_MOLE_MACHINE_DORMANT)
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

static std::string ContinentName(uint32 mapId, LocaleConstant locale)
{
    MapEntry const* map = sMapStore.LookupEntry(mapId);
    return map && map->name[locale] && *map->name[locale] ? map->name[locale] : "Unknown";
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

static void RegisterMoleMachine(GameObject* machine, MoleMachine const& state)
{
    std::lock_guard<std::mutex> guard(s_moleMachinesLock);
    Seconds now = GameTime::GetGameTime();
    for (auto itr = s_moleMachines.begin(); itr != s_moleMachines.end();)
        itr = itr->second.expires <= now ? s_moleMachines.erase(itr) : std::next(itr);
    s_moleMachines[machine->GetGUID()] = state;
}

// Inside the machine you're out of sight (your own camera included: an invisible model) and can't move.
static void MoleMachineHide(Player* player)
{
    if (!player->HasAura(SPELL_MOLE_MACHINE_HIDE))
        player->CastSpell(player, SPELL_MOLE_MACHINE_HIDE, true);
    player->SetDisplayId(MODEL_INVISIBLE);
}

static void MoleMachineReveal(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_MOLE_MACHINE_HIDE);
    player->RestoreDisplayId();
}

// Arrival, as soon as you're in the world at the destination (a loading screen holds your events back): still
// hidden, a machine bursts out of the ground around you; you run out of it, and it goes back under.
static void MoleMachineArrive(Player* player, MoleMachineDestination dest, uint32 tries)
{
    player->m_Events.AddEventAtOffset([player, dest, tries]
    {
        if (!player->IsInWorld() || player->GetMapId() != dest.map || player->GetExactDist2d(dest.x, dest.y) > 30.0f)
        {
            if (tries < 80)
                MoleMachineArrive(player, dest, tries + 1);
            else
                MoleMachineReveal(player);
            return;
        }

        MoleMachineHide(player);
        // On the ground under you: you arrive a little above it, rooted, so you don't fall to it
        float x = player->GetPositionX(), y = player->GetPositionY(), z = player->GetPositionZ();
        player->UpdateGroundPositionZ(x, y, z);
        GameObject* machine = player->SummonGameObject(GO_MOLE_MACHINE, x, y, z, dest.o, 0.0f, 0.0f, 0.0f, 0.0f, 30);
        ObjectGuid machineGuid = machine ? machine->GetGUID() : ObjectGuid::Empty;
        player->SendPlaySpellVisual(KIT_MOLE_MACHINE_SHAKE);

        player->m_Events.AddEventAtOffset([player, dest]
        {
            MoleMachineReveal(player);
            // Straight out the way the dormant machine faces, stopping short of anything in the way (no path: a path
            // finder would happily take you round the railing into the forge). The angle is from the way you face,
            // which after the loading screen can be your camera's, not the one you were sent with.
            Position out = player->GetFirstCollisionPosition(MOLE_MACHINE_RUN_OUT, dest.o - player->GetOrientation());
            player->GetMotionMaster()->MovePoint(0, out.GetPositionX(), out.GetPositionY(), out.GetPositionZ(),
                FORCED_MOVEMENT_NONE, 0.0f, dest.o, false);
        }, MOLE_MACHINE_STEP_OUT);

        player->m_Events.AddEventAtOffset([player, machineGuid]
        {
            if (GameObject* machine = ObjectAccessor::GetGameObject(*player, machineGuid))
                machine->DespawnOrUnsummon();
        }, MOLE_MACHINE_CLOSE);
    }, tries ? 250ms : 0ms);
}

// Departure: into the machine, a moment for it to burrow, then the loading screen.
static void MoleMachineTravel(Player* player, MoleMachineDestination const& dest)
{
    MoleMachineHide(player);
    player->m_Events.AddEventAtOffset([player, dest]
    {
        player->TeleportTo(dest.map, dest.x, dest.y, dest.z, dest.o);
        MoleMachineArrive(player, dest, 0);
    }, MOLE_MACHINE_BURROW);
}

// The menu: the continents you have unlocked destinations on, then a continent's destinations.
static void MoleMachineShowContinents(Player* player, GameObject* machine)
{
    LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
    std::set<uint32> maps;
    for (ObjectGuid::LowType site : Discoveries(player)->sites)
        if (GameObjectData const* data = sObjectMgr->GetGameObjectData(site))
            maps.insert(data->mapid);

    ClearGossipMenuFor(player);
    for (uint32 mapId : maps)
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, ContinentName(mapId, locale), GOSSIP_SENDER_CONTINENT, mapId);
    SendGossipMenuFor(player, NPC_TEXT_MOLE_MACHINE, machine->GetGUID());
}

static void MoleMachineShowDestinations(Player* player, GameObject* machine, uint32 mapId)
{
    std::vector<MoleMachineDestination> list;
    LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
    for (ObjectGuid::LowType site : Discoveries(player)->sites)
    {
        MoleMachineDestination dest;
        if (GetDestination(site, locale, dest) && dest.map == mapId)
            list.push_back(dest);
    }
    std::sort(list.begin(), list.end(), [](MoleMachineDestination const& a, MoleMachineDestination const& b) { return a.name < b.name; });

    ClearGossipMenuFor(player);
    for (MoleMachineDestination const& dest : list)
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, dest.name, GOSSIP_SENDER_DESTINATION, dest.site);
    SendGossipMenuFor(player, NPC_TEXT_MOLE_MACHINE, machine->GetGUID());
}

// 901080 - Mole Machine: not in instances or battlegrounds, and only once you've unlocked somewhere to go. When the
// cast finishes, a mole machine bursts up in front of you; click it to pick where to go. (Its menu uses chat icons:
// the client picks a lone option with any other icon by itself.)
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
            ChatHandler(player->GetSession()).SendSysMessage("You haven't unlocked anywhere for your Mole Machine to go yet.");
            return SPELL_FAILED_DONT_REPORT;
        }

        return SPELL_CAST_OK;
    }

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        // Owned by you, so it bursts out of the ground (a gameobject with an owner plays its Spawn animation)
        Position pos = player->GetNearPosition(MOLE_MACHINE_DISTANCE, 0.0f);
        GameObject* machine = player->SummonGameObject(GO_MOLE_MACHINE, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(),
            Position::NormalizeOrientation(player->GetOrientation() + float(M_PI)), 0.0f, 0.0f, 0.0f, 0.0f,
            uint32(MOLE_MACHINE_DURATION.count()));
        if (!machine)
            return;

        player->SendPlaySpellVisual(KIT_MOLE_MACHINE_SHAKE);

        MoleMachine state;
        state.owner = player->GetGUID();
        state.expires = GameTime::GetGameTime() + MOLE_MACHINE_DURATION;
        RegisterMoleMachine(machine, state);

    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_mole_machine::CheckCast);
        AfterCast += SpellCastFn(spell_retail_racials_mole_machine::HandleAfterCast);
    }
};

// 901080 (gameobject) - the summoned mole machine. Its owner picks a continent and a destination (again, if they
// closed the menu); once they've gone, their group can click it to follow them there.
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
            if (!state.destination)
                MoleMachineShowContinents(player, go);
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

    bool OnGossipSelect(Player* player, GameObject* go, uint32 sender, uint32 action) override
    {
        if (sender == GOSSIP_SENDER_CONTINENT)
        {
            MoleMachineShowDestinations(player, go, action);
            return true;
        }

        CloseGossipMenuFor(player);

        MoleMachineDestination dest;
        if (sender != GOSSIP_SENDER_DESTINATION || !Discoveries(player)->sites.count(action)
            || !GetDestination(action, player->GetSession()->GetSessionDbcLocale(), dest))
            return true;

        MoleMachine state;
        {
            std::lock_guard<std::mutex> guard(s_moleMachinesLock);
            auto itr = s_moleMachines.find(go->GetGUID());
            if (itr == s_moleMachines.end() || itr->second.owner != player->GetGUID() || itr->second.destination)
                return true;
            itr->second.destination = dest.site;
            state = itr->second;
        }

        // Group members close by can follow. The machine is yours, so it would leave with you: a copy of it (no owner)
        // stays for them in its place. Otherwise it burrows with you inside.
        std::vector<Player*> followers;
        if (Group* group = player->GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->GetSource())
                    if (member != player && member->IsInMap(go) && member->IsWithinDist(go, MOLE_MACHINE_FOLLOW_RANGE))
                        followers.push_back(member);

        if (followers.empty())
            go->DespawnOrUnsummon();
        else
        {
            Seconds left = state.expires - GameTime::GetGameTime();
            if (GameObject* stays = go->GetMap()->SummonGameObject(GO_MOLE_MACHINE, *go, 0.0f, 0.0f, 0.0f, 0.0f,
                uint32(std::max<int64>(left.count(), 10))))
            {
                stays->SetPhaseMask(go->GetPhaseMask(), true);
                RegisterMoleMachine(stays, state);
                go->Delete();
            }

            std::string text = player->GetName() + " tunneled to " + dest.name + ". Click the mole machine to follow.";
            for (Player* member : followers)
                ChatHandler(member->GetSession()).SendSysMessage(text);
        }

        MoleMachineTravel(player, dest);
        return true;
    }
};

// 901081 (gameobject) - a dormant mole machine. Clicking one unlocks it as a destination; it stays in view until you
// leave the zone, and you don't see it after that.
class go_retail_racials_mole_machine_dormant : public GameObjectScript
{
public:
    go_retail_racials_mole_machine_dormant() : GameObjectScript("go_retail_racials_mole_machine_dormant") { }

    struct go_retail_racials_mole_machine_dormantAI : public GameObjectAI
    {
        go_retail_racials_mole_machine_dormantAI(GameObject* go) : GameObjectAI(go) { }

        bool CanBeSeen(Player const* seer) override
        {
            ObjectGuid::LowType site = me->GetSpawnId();
            if (!site || !seer->HasSpell(SPELL_MOLE_MACHINE))
                return true;

            MoleMachineDiscoveries* discoveries = Discoveries(const_cast<Player*>(seer));
            return !discoveries->sites.count(site) || discoveries->stillVisible.count(site);
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_retail_racials_mole_machine_dormantAI(go);
    }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        ObjectGuid::LowType site = go->GetSpawnId();
        if (!site || !player->HasSpell(SPELL_MOLE_MACHINE))
            return true;

        MoleMachineDestination dest;
        if (!GetDestination(site, player->GetSession()->GetSessionDbcLocale(), dest))
            return true;

        MoleMachineDiscoveries* discoveries = Discoveries(player);
        if (!discoveries->sites.insert(site).second)
            return true;

        if (discoveries->stillVisibleZone != player->GetZoneId())
            discoveries->stillVisible.clear();
        discoveries->stillVisibleZone = player->GetZoneId();
        discoveries->stillVisible.insert(site);

        CharacterDatabase.Execute("REPLACE INTO `character_retail_racials_mole_machine` (`guid`, `spawn_id`) VALUES ({}, {})",
            player->GetGUID().GetCounter(), site);
        ChatHandler(player->GetSession()).PSendSysMessage("Mole Machine destination unlocked: {}.", dest.name);
        return true;
    }
};

// Unlocked machines vanish once you leave their zone; a deleted character's unlocks go with it.
class player_retail_racials_mole_machine : public PlayerScript
{
public:
    player_retail_racials_mole_machine() : PlayerScript("player_retail_racials_mole_machine",
        { PLAYERHOOK_ON_UPDATE_ZONE, PLAYERHOOK_ON_DELETE_FROM_DB }) { }

    void OnPlayerUpdateZone(Player* player, uint32 newZone, uint32 /*newArea*/) override
    {
        MoleMachineDiscoveries* discoveries = player->CustomData.Get<MoleMachineDiscoveries>("RetailRacialsMoleMachine");
        if (discoveries && discoveries->stillVisibleZone != newZone)
        {
            discoveries->stillVisible.clear();
            discoveries->stillVisibleZone = 0;
        }
    }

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
    new go_retail_racials_mole_machine_dormant();
    new player_retail_racials_mole_machine();
    RegisterSpellScript(spell_retail_racials_fireblood);
    new spell_all_retail_racials_mass_production();
    RegisterSpellScript(spell_retail_racials_dungeon_delver);
}
