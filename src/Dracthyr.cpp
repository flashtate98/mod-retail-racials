/*
 * Dracthyr racials (races 20 and 21, skill line 810, spells 901220-901240; their Visage toggle is the user's 372014,
 * mod-retail-customization's TwoForms.ToggleSpell).
 *
 * Wing Buffet (901220), Tail Swipe (901221) and Awakened (901223) are spell data. Chosen Identity (901222) is in
 * FormToggles.cpp, with the Worgen's Calm the Wolf.
 *
 * Visage (901225): Retail's Visage regeneration (372014 there; that ID is our Visage toggle). A passive party aura
 * (40 yards) on every Dracthyr that heals 2% of maximum health every 2 sec, out of combat. It reaches the party only
 * while its Dracthyr is in the Visage, and heals no one in combat.
 *
 * Glide (901226): only while falling. Its aura (901227) slows the fall and ends on landing (Gliding, 901239, rides with
 * it for Glide's own sounds: a Soar glides on the same aura with its own); Forward Thrust (901204,
 * Pterrordax Swoop's) launches forward at the glide's speed. The FlashWOW client casts Glide for the jump key while
 * falling, steers the glide and plays the dragon's glide (1694) while the aura is up (xlclient, InputControl_Scripts.cpp
 * and Unit_C.cpp). With Chosen Identity on, landing out of combat brings the Visage back.
 *
 * Soar (901228): Dragonflight's first Soar, a launch and a glide (no flying). After its 1.5 sec cast, the launch aura
 * (901229) goes up and the Dracthyr is thrown about 40 yards straight up, the launch's burst (901237, the client's
 * 1712) leading the rise (1486). Soaring (901236) lasts from the throw to the landing (its sounds: the wind from the
 * jump); at the top of the throw the launch aura gives way to Glide's aura and Forward Thrust, and the client glides
 * with 1722 rather than Glide's 1694. Surge Forward
 * (901230) and Skyward Ascent (901232) work only while gliding from a Soar: their charges are auras (901234: 2,
 * 901235: 1; a charge each use) that end with the glide. Surge Forward's aura (901231) raises the glide's speed for
 * 2.4 sec (the client's glide speed table); Skyward Ascent's (901233) throws the glider about 20 yards up. Both auras
 * also pick the dragon's animations on the client (1680; 1726). Soar's cooldown is 2 min 45 sec, a minute less on a
 * continent whose Explore achievement the player has (Retail's Familiar Skies). Not in capital cities or their
 * subzones, whose walls and roofs hide spots a launch could reach and a player couldn't leave.
 *
 * Take Wing (901238): a flying mount whose mount is the Dracthyr itself, as Running Wild is the Worgen's ground mount.
 * The aura mounts the Dracthyr on their own display; a FlashWOW client draws no mount, keeps the dragon's own ground
 * animations and gives it Retail's flight set in the air: the takeoff (1472) as it's cast, a hover on the ground. Only where it can fly: Outland
 * or Northrend (with Cold Weather Flying), outside no-fly zones, and Expert Riding; a Dracthyr who ends up anywhere else
 * (a portal, a no-fly zone) lands. Its speeds come from the riding skill as it's cast: flight 150% (Expert), 280%
 * (Artisan); ground 60%, 100% (Journeyman).
 *
 * Discerning Eye (901240): passive. The Dracthyr sees gathering nodes (herbs, veins) from 200 yards, double the
 * continents' range (the FlashWOW core: Player::SetGatheringNodeSightRange, nodes far-visible).
 */

#include "RetailRacials.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"

namespace
{
    enum DracthyrRacials
    {
        SPELL_GLIDE         = 901226,
        SPELL_GLIDE_AURA    = 901227,
        SPELL_FORWARD_THRUST = 901204,      // Zandalari.cpp's
        SPELL_SOAR          = 901228,
        SPELL_SOAR_LAUNCH   = 901229,
        SPELL_SURGE_FORWARD = 901230,
        SPELL_SURGE_AURA    = 901231,
        SPELL_SKYWARD_ASCENT = 901232,
        SPELL_ASCENT_AURA   = 901233,
        SPELL_SURGE_CHARGES = 901234,
        SPELL_ASCENT_CHARGES = 901235,
        SPELL_SOARING       = 901236,
        SPELL_SOAR_BURST    = 901237,
        SPELL_GLIDING       = 901239,       // Glide's own (its sounds), not a Soar's
        SPELL_TAKE_WING     = 901238,
        SPELL_DISCERNING_EYE = 901240,
    };

    constexpr float DISCERNING_EYE_RANGE = 200.0f;     // the core's Large visibility distance

    constexpr uint16 JOURNEYMAN_RIDING = 150;
    constexpr uint16 EXPERT_RIDING = 225;
    constexpr uint16 ARTISAN_RIDING = 300;

    // Take Wing flies only: Outland or Northrend (the core's virtual map: the Blood Elf and Draenei starting zones are
    // Azeroth's), Cold Weather Flying in Northrend (canFlyInZone), outside no-fly zones
    bool CanTakeWing(Player* player, SpellInfo const* spellInfo)
    {
        uint32 const map = GetVirtualMapForMapAndZone(player->GetMapId(), player->GetZoneId());
        if (map != 530 && map != 571)
            return false;
        if (!player->canFlyInZone(player->GetMapId(), player->GetZoneId(), spellInfo))
            return false;
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(player->GetAreaId());
        return !area || !(area->flags & AREA_FLAG_NO_FLY_ZONE);
    }

    // Soar's throw: about 40 yards up (v = sqrt(2 g h), the client's gravity 19.29 yd/s^2), as the cast ends, and its
    // top (v / g)
    constexpr float SOAR_SPEED_Z = 39.3f;
    constexpr Milliseconds SOAR_RISE = 2040ms;
    constexpr int32 SOAR_LAUNCH_GRACE_MS = 1000;        // leaving the ground
    // Each animation aura ends ahead of its animation (by more than the aura's removal takes to reach the client), so
    // the animation doesn't restart for the moment the aura still shows
    constexpr int32 SOAR_BURST_MS = 550;                // the launch's burst (1712, 767 ms)
    constexpr int32 SURGE_MS = 2400;                    // Surge Forward's animation (1680, 2733 ms)
    constexpr float SURGE_SPEED_Z = 7.0f;               // a lift with the burst (about 1.3 yd: holds height between surges)
    constexpr float SURGE_SPEED_XY = 28.0f;             // as the client's glide speed table
    constexpr int32 ASCENT_MS = 1900;                   // Skyward Ascent's rising animation (1726, 2200 ms)
    constexpr float ASCENT_SPEED_Z = 28.0f;             // about 20 yards up
    constexpr float GLIDE_SPEED_XY = 14.0f;             // the client's kGlideSpeed
    constexpr int32 FAMILIAR_SKIES_MS = 60000;

    // Retail's Familiar Skies: a continent whose Explore achievement the player has
    uint32 ExploreAchievement(uint32 mapId)
    {
        switch (mapId)
        {
            case 0: return 42;      // Explore Eastern Kingdoms
            case 1: return 43;      // Explore Kalimdor
            case 530: return 44;    // Explore Outland
            case 571: return 45;    // Explore Northrend
            default: return 0;
        }
    }

    // Soar isn't for cities: a capital or one of its subzones (Stormwind Harbor's walls hide unreachable spots)
    bool InCapital(Unit* unit)
    {
        constexpr uint32 CITY_FLAGS = AREA_FLAG_CAPITAL | AREA_FLAG_SLAVE_CAPITAL | AREA_FLAG_SLAVE_CAPITAL2;
        for (uint32 id : { unit->GetAreaId(), unit->GetZoneId() })
            if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(id))
                if (area->flags & CITY_FLAGS)
                    return true;
        return false;
    }

    void EndSoarCharges(Unit* unit)
    {
        unit->RemoveAurasDueToSpell(SPELL_SOARING);
        unit->RemoveAurasDueToSpell(SPELL_SOAR_BURST);
        unit->RemoveAurasDueToSpell(SPELL_SURGE_CHARGES);
        unit->RemoveAurasDueToSpell(SPELL_ASCENT_CHARGES);
    }

    constexpr int32 GLIDE_GRACE_MS = 500;               // the launch takes a moment to leave the ground
    constexpr Milliseconds VISAGE_AFTER_LANDING = 250ms;
    constexpr uint32 FALLING_FLAGS = MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR;

    constexpr uint32 ALTERED_FORM_FLAG2 = 0x00080000;     // UNIT_FLAG2_ALTERED_FORM (the FlashWOW core): the Visage

    bool InVisage(Unit const* unit)
    {
        return unit && unit->HasFlag(UNIT_FIELD_FLAGS_2, ALTERED_FORM_FLAG2);
    }
}

// 901225 - Visage: the party regeneration.
class spell_retail_racials_visage_regeneration : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_visage_regeneration);

    // The party gets it while its Dracthyr is in the Visage (the area aura is checked about once a second).
    bool CheckAreaTarget(Unit* /*target*/)
    {
        return InVisage(GetCaster());
    }

    // Out of combat only; and not on the Dracthyr's own aura while it isn't in the Visage.
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->IsInCombat() || !InVisage(GetCaster()) || target->IsFullHealth())
            PreventDefaultAction();
    }

    void Register() override
    {
        DoCheckAreaTarget += AuraCheckAreaTargetFn(spell_retail_racials_visage_regeneration::CheckAreaTarget);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_visage_regeneration::HandlePeriodic, EFFECT_0,
            SPELL_AURA_OBS_MOD_HEALTH);
    }
};

// 901226 - Glide
class spell_retail_racials_glide : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_glide);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GLIDE_AURA, SPELL_FORWARD_THRUST, SPELL_GLIDING });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (caster->IsMounted())
            return SPELL_FAILED_NOT_MOUNTED;
        if (caster->HasAuraType(SPELL_AURA_FLY) || caster->IsFlying())
            return SPELL_FAILED_NOT_FLYING;
        if (!caster->HasUnitMovementFlag(FALLING_FLAGS))
            return SPELL_FAILED_NOT_ON_GROUND;
        if (caster->HasAura(SPELL_GLIDE_AURA))
            return SPELL_FAILED_DONT_REPORT;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_GLIDE_AURA, true);
        caster->CastSpell(caster, SPELL_GLIDING, true);
        caster->CastSpell(caster, SPELL_FORWARD_THRUST, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_glide::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_glide::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901227 - Glide's aura: ends on landing (or in water); then, with Chosen Identity on, the Visage.
class spell_retail_racials_glide_aura : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_glide_aura);

    void CheckLanded(AuraEffect const* aurEff)
    {
        // The aura doesn't expire, so the grace is counted in ticks (every 250 ms)
        if (aurEff->GetAmplitude() > 0 && int32(aurEff->GetTickNumber()) * aurEff->GetAmplitude() < GLIDE_GRACE_MS)
            return;

        if (!GetTarget()->HasUnitMovementFlag(FALLING_FLAGS))
            Remove();
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_GLIDING);
        EndSoarCharges(GetTarget());
        if (Player* player = GetTarget()->ToPlayer())
            RetailRacialsReturnToAlteredForm(player, VISAGE_AFTER_LANDING);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_glide_aura::CheckLanded, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_glide_aura::AfterRemove, EFFECT_0, SPELL_AURA_FEATHER_FALL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901228 - Soar
class spell_retail_racials_soar : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_soar);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SOAR_LAUNCH, SPELL_GLIDE_AURA, SPELL_FORWARD_THRUST, SPELL_SURGE_CHARGES,
            SPELL_ASCENT_CHARGES, SPELL_SOARING, SPELL_SOAR_BURST });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (caster->IsMounted())
            return SPELL_FAILED_NOT_MOUNTED;
        if (caster->HasAuraType(SPELL_AURA_FLY) || caster->IsFlying() || caster->HasUnitMovementFlag(FALLING_FLAGS))
            return SPELL_FAILED_NOT_FLYING;
        if (caster->IsInWater())
            return SPELL_FAILED_ONLY_ABOVEWATER;
        if (InCapital(caster))
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        player->CastSpell(player, SPELL_SOAR_LAUNCH, true);
        player->CastSpell(player, SPELL_SOARING, true);         // from the throw to the landing
        player->CastSpell(player, SPELL_SOAR_BURST, true);
        player->CastSpell(player, SPELL_SURGE_CHARGES, true);
        player->CastSpell(player, SPELL_ASCENT_CHARGES, true);
        player->JumpTo(0.0f, SOAR_SPEED_Z);

        ObjectGuid const guid = player->GetGUID();

        // The top of the throw: the glide
        player->m_Events.AddEventAtOffset([player, guid]()
        {
            if (player->GetGUID() != guid || !player->IsInWorld() || !player->IsAlive() || !player->HasAura(SPELL_SOAR_LAUNCH))
                return;
            player->RemoveAurasDueToSpell(SPELL_SOAR_LAUNCH, ObjectGuid::Empty, 0, AURA_REMOVE_BY_EXPIRE);
            if (!player->HasUnitMovementFlag(FALLING_FLAGS))
                return;
            player->CastSpell(player, SPELL_GLIDE_AURA, true);
            player->CastSpell(player, SPELL_FORWARD_THRUST, true);
        }, SOAR_RISE);
    }

    // Familiar Skies
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (Player* player = caster->ToPlayer())
            if (uint32 achievement = ExploreAchievement(player->GetMapId()))
                if (player->HasAchieved(achievement))
                    player->GetSpellHistory()->ModifyCooldown(SPELL_SOAR, -FAMILIAR_SKIES_MS);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_soar::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_soar::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_retail_racials_soar::HandleAfterCast);
    }
};

// 901229 - Soar's launch: ends on landing short of the top (a ledge, a roof) with the charges, and then, with Chosen
// Identity on, the Visage.
class spell_retail_racials_soar_launch : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_soar_launch);

    void CheckLanded(AuraEffect const* aurEff)
    {
        if (aurEff->GetAmplitude() > 0 && int32(aurEff->GetTickNumber()) * aurEff->GetAmplitude() < SOAR_LAUNCH_GRACE_MS)
            return;

        if (!GetTarget()->HasUnitMovementFlag(FALLING_FLAGS))
            Remove();
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            return;     // the top of the throw: the glide takes over

        EndSoarCharges(GetTarget());
        if (Player* player = GetTarget()->ToPlayer())
            RetailRacialsReturnToAlteredForm(player, VISAGE_AFTER_LANDING);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_retail_racials_soar_launch::CheckLanded, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_soar_launch::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901230 Surge Forward, 901232 Skyward Ascent: a charge each, only while gliding from a Soar.
class spell_retail_racials_soar_boost : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_soar_boost);

    uint32 Charges() { return GetSpellInfo()->Id == SPELL_SURGE_FORWARD ? SPELL_SURGE_CHARGES : SPELL_ASCENT_CHARGES; }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_GLIDE_AURA) || !caster->HasAura(Charges()))
            return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Aura* charges = caster->GetAura(Charges()))
            charges->DropCharge();

        if (GetSpellInfo()->Id == SPELL_SURGE_FORWARD)
        {
            caster->CastSpell(caster, SPELL_SURGE_AURA, true);
            caster->JumpTo(SURGE_SPEED_XY, SURGE_SPEED_Z);
        }
        else
        {
            caster->CastSpell(caster, SPELL_ASCENT_AURA, true);
            caster->JumpTo(GLIDE_SPEED_XY, ASCENT_SPEED_Z);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_soar_boost::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_soar_boost::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 901231 Surge Forward's, 901233 Skyward Ascent's and 901237 Soar's burst auras: as long as their animations.
class spell_retail_racials_soar_boost_aura : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_soar_boost_aura);

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        int32 duration = ASCENT_MS;
        switch (GetId())
        {
            case SPELL_SURGE_AURA: duration = SURGE_MS; break;
            case SPELL_SOAR_BURST: duration = SOAR_BURST_MS; break;
            default: break;
        }
        SetMaxDuration(duration);
        SetDuration(duration);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_retail_racials_soar_boost_aura::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 901238 - Take Wing: Expert Riding, as for any flying mount, and only where it flies.
class spell_retail_racials_take_wing : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_take_wing);

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->IsGameMaster())                     // GM mode (.gm on) skips it, for testing
            return SPELL_CAST_OK;
        if (player->GetSkillValue(SKILL_RIDING) < EXPERT_RIDING)
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_CANT_USE_THAT_MOUNT);
            return SPELL_FAILED_CUSTOM_ERROR;
        }
        if (!CanTakeWing(player, GetSpellInfo()))
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_retail_racials_take_wing::CheckCast);
    }
};

// 901238 - Take Wing: the Dracthyr is their own flying mount, at their riding speeds.
class spell_retail_racials_take_wing_aura : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_take_wing_aura);

    void HandleMount(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        target->Mount(target->GetNativeDisplayId());
    }

    uint16 Riding() const
    {
        Player* player = GetUnitOwner() ? GetUnitOwner()->ToPlayer() : nullptr;
        return player ? player->GetSkillValue(SKILL_RIDING) : 0;
    }

    void CalcFlightSpeed(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = Riding() >= ARTISAN_RIDING ? 280 : 150;
    }

    void CalcGroundSpeed(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = Riding() >= JOURNEYMAN_RIDING ? 100 : 60;
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_retail_racials_take_wing_aura::HandleMount, EFFECT_0, SPELL_AURA_MOUNTED,
            AURA_EFFECT_HANDLE_SEND_FOR_CLIENT_MASK);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_retail_racials_take_wing_aura::CalcFlightSpeed, EFFECT_1,
            SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_retail_racials_take_wing_aura::CalcGroundSpeed, EFFECT_2,
            SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED);
    }
};

// Take Wing: a Dracthyr carried somewhere it can't fly (a portal, a no-fly zone) lands.
class player_retail_racials_take_wing : public PlayerScript
{
public:
    player_retail_racials_take_wing() : PlayerScript("player_retail_racials_take_wing",
        { PLAYERHOOK_ON_UPDATE_ZONE, PLAYERHOOK_ON_MAP_CHANGED }) { }

    void OnPlayerUpdateZone(Player* player, uint32 /*newZone*/, uint32 /*newArea*/) override { Check(player); }
    void OnPlayerMapChanged(Player* player) override { Check(player); }

private:
    static void Check(Player* player)
    {
        if (!player || !player->HasAura(SPELL_TAKE_WING))
            return;
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_TAKE_WING);
        if (spellInfo && !CanTakeWing(player, spellInfo))
            player->RemoveAurasDueToSpell(SPELL_TAKE_WING);
    }
};

// 901240 - Discerning Eye: gathering nodes seen from farther away while the passive is up.
class spell_retail_racials_discerning_eye : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_discerning_eye);

    void Apply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->SetGatheringNodeSightRange(DISCERNING_EYE_RANGE);
            player->UpdateObjectVisibility();
        }
    }

    void Remove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->SetGatheringNodeSightRange(0.0f);
            player->UpdateObjectVisibility();
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_retail_racials_discerning_eye::Apply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_discerning_eye::Remove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Soaring is flown as on a mount (retail's Soar is skyriding): the player casts nothing while it lasts but the
// Dracthyr's own spells (Surge Forward, Skyward Ascent) and what a mounted player could (ALLOW_WHILE_MOUNTED).
// Triggered spells (procs, the racials' own steps) go on.
class spell_retail_racials_soaring_casts : public AllSpellScript
{
public:
    spell_retail_racials_soaring_casts() : AllSpellScript("spell_retail_racials_soaring_casts", { ALLSPELLHOOK_ON_SPELL_CHECK_CAST }) { }

    void OnSpellCheckCast(Spell* spell, bool /*strict*/, SpellCastResult& res) override
    {
        SpellInfo const* info = spell->GetSpellInfo();
        if (res != SPELL_CAST_OK || !info || spell->IsTriggered() || (info->Id >= 901220 && info->Id <= 901240) ||
            info->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
            return;
        Player* caster = spell->GetCaster() ? spell->GetCaster()->ToPlayer() : nullptr;
        if (caster && caster->HasAura(SPELL_SOARING))
            res = SPELL_FAILED_NOT_FLYING;      // "You are flying."
    }
};

void AddSC_racials_dracthyr()
{
    RegisterSpellScript(spell_retail_racials_visage_regeneration);
    RegisterSpellScript(spell_retail_racials_glide);
    RegisterSpellScript(spell_retail_racials_glide_aura);
    RegisterSpellScript(spell_retail_racials_soar);
    RegisterSpellScript(spell_retail_racials_soar_launch);
    RegisterSpellScript(spell_retail_racials_soar_boost);
    RegisterSpellScript(spell_retail_racials_soar_boost_aura);
    RegisterSpellScript(spell_retail_racials_take_wing);
    RegisterSpellScript(spell_retail_racials_take_wing_aura);
    new player_retail_racials_take_wing();
    RegisterSpellScript(spell_retail_racials_discerning_eye);
    new spell_retail_racials_soaring_casts();
}
