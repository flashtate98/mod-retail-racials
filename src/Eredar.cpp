/*
 * Eredar racials (skill line 806, spells 901160-901162, beside the user's passives 900180-900182).
 *
 * Fel Spike (901160) is a 2 sec cast at a spot within 30 yards. As the cast starts, a spike (creature 901160) appears
 * there as a crack in the ground: the warning. When the cast completes, the spike erupts, and half a second into its
 * rise the Eredar's 901161 goes off there, hitting enemies within 5 yards for 40% of the Eredar's attack power or
 * spell power, whichever is higher, launching them about 20 yards up (the knockback is spell data) and making them
 * bleed (901162) for 10% each second for 6 sec. If the cast is cancelled or interrupted, the crack goes away.
 *
 * The spike's model plays its animations through new Emotes.dbc rows, each a looping emote state that the spike
 * switches to as the one before it ends: Spawn (9160), Closed (9161, the crack), Open (9162, it erupts), Opened
 * (9163) and Custom1 (9164, it crumbles and fades), and then it's gone. 9165 and 9166 (Close and Decay) aren't used.
 */

#include "CreatureAI.h"
#include "CreatureScript.h"
#include "PassiveAI.h"
#include "RetailRacials.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TemporarySummon.h"
#include "Unit.h"

enum EredarSpells
{
    SPELL_FEL_SPIKE       = 901160,
    SPELL_FEL_SPIKE_HIT   = 901161,
    SPELL_FEL_SPIKE_BLEED = 901162,
};

enum EredarCreatures
{
    NPC_FEL_SPIKE = 901160,
};

// Emotes.dbc rows, each a looping state that plays one of the spike model's animations.
enum FelSpikeEmotes : uint32
{
    EMOTE_FEL_SPIKE_SPAWN   = 9160,   // 145 Spawn: the crack fades in
    EMOTE_FEL_SPIKE_CLOSED  = 9161,   // 147 Closed: the crack
    EMOTE_FEL_SPIKE_OPEN    = 9162,   // 148 Open: it erupts
    EMOTE_FEL_SPIKE_OPENED  = 9163,   // 149 Opened: it stands
    EMOTE_FEL_SPIKE_CUSTOM1 = 9164,   // 154 Custom1: it crumbles and fades
};

enum FelSpikeEvents
{
    EVENT_CLOSED = 1,
    EVENT_STRIKE,
    EVENT_OPENED,
    EVENT_CUSTOM1,
    EVENT_GONE,
};

enum FelSpikeActions
{
    ACTION_ERUPT  = 1,
    ACTION_FIZZLE = 2,
};

enum FelSpikeData
{
    DATA_ERUPTED = 1,
};

static constexpr float FEL_SPIKE_HIT_PCT = 0.40f;     // of attack power or spell power
static constexpr float FEL_SPIKE_BLEED_PCT = 0.10f;   // each second, for 6 sec

// Each state changes a little before its animation ends, so no animation starts over before the next one comes.
static constexpr Milliseconds SPIKE_SPAWN_TIME = 300ms;     // Spawn 333
static constexpr Milliseconds SPIKE_STRIKE_TIME = 500ms;    // into Open, when the spike has risen enough to launch
static constexpr Milliseconds SPIKE_OPEN_TIME = 2600ms;     // Open 2667
static constexpr Milliseconds SPIKE_OPENED_TIME = 2000ms;   // Opened loops; how long it stands
static constexpr Milliseconds SPIKE_CUSTOM1_TIME = 5550ms;  // Custom1 5600
static constexpr Milliseconds SPIKE_UNUSED_TIME = 6000ms;   // a crack whose cast never completed or was cancelled

struct npc_retail_racials_fel_spike : public NullCreatureAI
{
    npc_retail_racials_fel_spike(Creature* creature) : NullCreatureAI(creature) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetState(EMOTE_FEL_SPIKE_SPAWN);
        _events.Reset();
        _events.ScheduleEvent(EVENT_CLOSED, SPIKE_SPAWN_TIME);
        _events.ScheduleEvent(EVENT_GONE, SPIKE_UNUSED_TIME);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_ERUPTED ? uint32(_erupted) : 0;
    }

    void DoAction(int32 action) override
    {
        if (_erupted)
            return;

        if (action == ACTION_FIZZLE)
        {
            _erupted = true;   // nothing more for it to do
            me->DespawnOrUnsummon();
            return;
        }

        if (action != ACTION_ERUPT)
            return;

        _erupted = true;
        _events.Reset();
        SetState(EMOTE_FEL_SPIKE_OPEN);

        _events.ScheduleEvent(EVENT_STRIKE, SPIKE_STRIKE_TIME);
        Milliseconds at = SPIKE_OPEN_TIME;
        _events.ScheduleEvent(EVENT_OPENED, at);
        _events.ScheduleEvent(EVENT_CUSTOM1, at += SPIKE_OPENED_TIME);
        _events.ScheduleEvent(EVENT_GONE, at += SPIKE_CUSTOM1_TIME);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CLOSED:  SetState(EMOTE_FEL_SPIKE_CLOSED);  break;
                case EVENT_OPENED:  SetState(EMOTE_FEL_SPIKE_OPENED);  break;
                case EVENT_CUSTOM1: SetState(EMOTE_FEL_SPIKE_CUSTOM1); break;
                case EVENT_STRIKE:
                    if (TempSummon* summon = me->ToTempSummon())
                        if (Unit* eredar = summon->GetSummonerUnit())
                            if (eredar->IsInWorld() && eredar->IsAlive() && eredar->GetMap() == me->GetMap())
                                eredar->CastSpell(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), SPELL_FEL_SPIKE_HIT, true);
                    break;
                case EVENT_GONE:
                    _erupted = true;
                    me->DespawnOrUnsummon();
                    return;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _erupted = false;

    void SetState(uint32 emote) { me->SetUInt32Value(UNIT_NPC_EMOTESTATE, emote); }
};

// The caster's crack that hasn't erupted yet, if there is one.
static Creature* FindWaitingFelSpike(Unit* caster)
{
    std::list<Creature*> spikes;
    caster->GetCreatureListWithEntryInGrid(spikes, NPC_FEL_SPIKE, 50.0f);

    for (Creature* spike : spikes)
    {
        TempSummon* summon = spike->ToTempSummon();
        if (summon && summon->GetSummonerGUID() == caster->GetGUID() && spike->AI() && !spike->AI()->GetData(DATA_ERUPTED))
            return spike;
    }

    return nullptr;
}

// The crack appears as the cast starts and goes away if the cast doesn't complete.
class spell_retail_racials_fel_spike_crack : public AllSpellScript
{
public:
    spell_retail_racials_fel_spike_crack() : AllSpellScript("spell_retail_racials_fel_spike_crack",
        { ALLSPELLHOOK_ON_PREPARE, ALLSPELLHOOK_ON_CAST_CANCEL }) { }

    void OnSpellPrepare(Spell* spell, Unit* caster, SpellInfo const* spellInfo) override
    {
        if (!caster || spellInfo->Id != SPELL_FEL_SPIKE || !spell->m_targets.HasDst())
            return;

        // A crack left from a cast that didn't get to erupt makes way for this one.
        if (Creature* old = FindWaitingFelSpike(caster))
            old->AI()->DoAction(ACTION_FIZZLE);

        WorldLocation const* dest = spell->m_targets.GetDstPos();
        caster->SummonCreature(NPC_FEL_SPIKE, dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ(),
            caster->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 30000);
    }

    void OnSpellCastCancel(Spell* /*spell*/, Unit* caster, SpellInfo const* spellInfo, bool /*bySelf*/) override
    {
        if (!caster || spellInfo->Id != SPELL_FEL_SPIKE)
            return;

        if (Creature* spike = FindWaitingFelSpike(caster))
            spike->AI()->DoAction(ACTION_FIZZLE);
    }
};

// 901160 - Fel Spike: the cast completes and the spike erupts.
class spell_retail_racials_fel_spike : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_fel_spike);

    void Erupt()
    {
        if (Unit* caster = GetCaster())
            if (Creature* spike = FindWaitingFelSpike(caster))
                spike->AI()->DoAction(ACTION_ERUPT);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_retail_racials_fel_spike::Erupt);
    }
};

// 901161 - Fel Spike: its hit and bleed.
class spell_retail_racials_fel_spike_hit : public SpellScript
{
    PrepareSpellScript(spell_retail_racials_fel_spike_hit);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FEL_SPIKE_BLEED });
    }

    static float Power(Unit* caster)
    {
        float ap = std::max(caster->GetTotalAttackPowerValue(BASE_ATTACK), caster->GetTotalAttackPowerValue(RANGED_ATTACK));
        float sp = float(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE));
        return std::max(ap, sp);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        float power = Power(caster);
        SetEffectValue(std::max<int32>(1, int32(power * FEL_SPIKE_HIT_PCT)));

        int32 bleed = std::max<int32>(1, int32(power * FEL_SPIKE_BLEED_PCT));
        caster->CastCustomSpell(target, SPELL_FEL_SPIKE_BLEED, &bleed, nullptr, nullptr, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_retail_racials_fel_spike_hit::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

void AddSC_racials_eredar()
{
    RegisterCreatureAI(npc_retail_racials_fel_spike);
    new spell_retail_racials_fel_spike_crack();
    RegisterSpellScript(spell_retail_racials_fel_spike);
    RegisterSpellScript(spell_retail_racials_fel_spike_hit);
}
