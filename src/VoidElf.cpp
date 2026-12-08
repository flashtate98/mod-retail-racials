/*
 * Void Elf racials (skill line 796, spells 901070-901077).
 *
 * Entropic Embrace, Preternatural Calm and Chill of Night are spell data (Entropic Embrace's 33% and its 1 min
 * cooldown are in spell_proc). Spatial Rift needs the scripts below. Ethereal Connection (901077) is a marker for the
 * transmog system to read (50% off).
 */

#include "RetailRacials.h"
#include "SpellHistory.h"
#include "ObjectAccessor.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"

enum VoidElfRacialSpells
{
    SPELL_SPATIAL_RIFT        = 901070,
    SPELL_SPATIAL_RIFT_OPEN   = 901071, // on you while the rift is open, 8 sec
    SPELL_SPATIAL_RIFT_VISUAL = 901072, // the rift's look, on the unseen marker that carries it
};

static constexpr uint32 SPATIAL_RIFT_TELEPORT_KIT = 991130; // SpellVisualKit: SpellCastOmni (54) as the player comes out of the rift
static constexpr Milliseconds SPATIAL_RIFT_TELEPORT_ANIM_DELAY = 100ms;
static constexpr float SPATIAL_RIFT_RANGE = 30.0f;
static constexpr float SPATIAL_RIFT_SPEED_RATE = 3.0f;      // the marker flies at 3x run speed (about 21 yd/s)
static constexpr uint32 SPATIAL_RIFT_MARKER_MS = 9000;      // outlives the 8 sec rift

// Kept on the player: the open rift's marker, and whether its closing came from going through it.
struct SpatialRiftState : public DataMap::Base
{
    ObjectGuid marker;
    bool wentThrough = false;
};

static SpatialRiftState* RiftState(Unit* unit)
{
    return unit->CustomData.GetDefault<SpatialRiftState>("RetailRacialsSpatialRift");
}

static void CloseRift(Unit* caster)
{
    SpatialRiftState* state = RiftState(caster);
    if (Creature* marker = ObjectAccessor::GetCreature(*caster, state->marker))
        marker->DespawnOrUnsummon();
    state->marker.Clear();
}

// 901070 - Spatial Rift: open a rift that flies ahead, or, while one is open, go through it. Opening it doesn't start
// the cooldown, so the second press works; going through it does (the spell's own 3 min).
class spell_retail_racials_spatial_rift : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_spatial_rift);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SPATIAL_RIFT_OPEN, SPELL_SPATIAL_RIFT_VISUAL });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        SpatialRiftState* state = RiftState(caster);
        if (caster->HasAura(SPELL_SPATIAL_RIFT_OPEN))
        {
            if (Creature* marker = ObjectAccessor::GetCreature(*caster, state->marker))
            {
                caster->NearTeleportTo(marker->GetPositionX(), marker->GetPositionY(), marker->GetPositionZ(), caster->GetOrientation());
                // Sent a moment later: played in the same tick, the teleport resets the player's animation and drops it.
                caster->m_Events.AddEventAtOffset([caster] { caster->SendPlaySpellVisual(SPATIAL_RIFT_TELEPORT_KIT); },
                    SPATIAL_RIFT_TELEPORT_ANIM_DELAY);
            }
            state->wentThrough = true;
            caster->RemoveAurasDueToSpell(SPELL_SPATIAL_RIFT_OPEN);
            return;
        }

        Position dest = caster->GetFirstCollisionPosition(SPATIAL_RIFT_RANGE, 0.0f);
        Creature* marker = caster->SummonCreature(WORLD_TRIGGER, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ(),
            caster->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, SPATIAL_RIFT_MARKER_MS);
        if (!marker)
            return;

        marker->SetSpeed(MOVE_RUN, SPATIAL_RIFT_SPEED_RATE);
        marker->CastSpell(marker, SPELL_SPATIAL_RIFT_VISUAL, true);
        marker->GetMotionMaster()->MovePoint(0, dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());

        CloseRift(caster);
        state->marker = marker->GetGUID();
        state->wentThrough = false;
        caster->CastSpell(caster, SPELL_SPATIAL_RIFT_OPEN, true);
        _opened = true;
    }

    void HandleAfterCast()
    {
        if (_opened)
            if (Player* player = GetCaster()->ToPlayer())
                player->GetSpellHistory()->ResetCooldown(SPELL_SPATIAL_RIFT, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_retail_racials_spatial_rift::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_retail_racials_spatial_rift::HandleAfterCast);
    }

private:
    bool _opened = false;
};

// 901071 - Spatial Rift (open): when the rift closes, its marker goes. If you didn't go through it (it ran out, you
// died, you cancelled it), the 3 min cooldown starts now.
class spell_retail_racials_spatial_rift_open : public AuraScript
{
    PrepareAuraScript(spell_retail_racials_spatial_rift_open);

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        SpatialRiftState* state = RiftState(target);
        CloseRift(target);

        if (state->wentThrough)
        {
            state->wentThrough = false;
            return;
        }

        Player* player = target->ToPlayer();
        SpellInfo const* rift = sSpellMgr->GetSpellInfo(SPELL_SPATIAL_RIFT);
        if (!player || !rift)
            return;

        player->GetSpellHistory()->AddCooldown(SPELL_SPATIAL_RIFT, 0, Milliseconds(rift->RecoveryTime));
        WorldPacket data;
        player->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_NONE, SPELL_SPATIAL_RIFT, rift->RecoveryTime);
        player->SendDirectMessage(&data);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_retail_racials_spatial_rift_open::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_racials_void_elf()
{
    RegisterSpellScript(spell_retail_racials_spatial_rift);
    RegisterSpellScript(spell_retail_racials_spatial_rift_open);
}
