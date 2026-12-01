/*
 * mod-retail-racials: shared by every race's file.
 *
 * Most racials are spell data only (Spell.dbc, a racial skill line per race, and its SkillLineAbility and
 * SkillRaceClassInfo rows). A race gets a .cpp here only when some of its racials need a script; each file holds
 * one race's scripts and its own AddSC_racials_<race>() register function, called from the loader.
 *
 * Spell IDs: 901000 and up, ten per race (see the README).
 */

#ifndef MOD_RETAIL_RACIALS_H
#define MOD_RETAIL_RACIALS_H

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"

#endif
