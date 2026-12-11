-- mod-retail-racials: Naga (25). Run on the world database. Safe to run again.
USE acore_world;

-- Every Naga gets the Naga Racial skill line (803): Amphibious, Serpent's Grace and Tidal Resilience (900170-900172),
-- Spawn of N'Zoth (900173) and Tidal Whirl (901140). Its spells come with it, at the next login for existing
-- characters and bots. Wherever the first three were granted before can stay.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 803;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(16777216, 0, 803, 0, 'Naga - Racial');

-- Drenched (901141) lasts 8 sec and Tidal Whirl's wave (901142) 2.133 sec, its model's Stand. No SpellDuration rows
-- last that long, so the server gets them here; the client only shows durations in tooltips.
DELETE FROM `spellduration_dbc` WHERE `ID` IN (9015, 9016);
INSERT INTO `spellduration_dbc` (`ID`, `Duration`, `DurationPerLevel`, `MaxDuration`) VALUES
(9015, 8000, 0, 8000),
(9016, 2133, 0, 2133);

-- Tidal Whirl's three effects are its knockback, interrupt and Drenched, so its wave comes from here: a hidden aura on
-- the Naga, whose model plays Stand and ends with its Decay as the aura ends.
DELETE FROM `spell_linked_spell` WHERE `spell_trigger` = 901140;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(901140, 901142, 0, 'Naga - Tidal Whirl: its wave');
