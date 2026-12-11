-- mod-retail-racials: Earthen (30). Run on the world database. Safe to run again.
USE acore_world;

-- Every Earthen gets the Earthen Racial skill line (802); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 802;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(536870912, 0, 802, 0, 'Earthen - Racial');

-- Wide-Eyed Wonder's exploration experience and Hyper Productive's extra gems are a player script in src/Earthen.cpp
-- and need no rows.

-- Azerite Surge (901133) charges for up to 2.5 sec. No SpellDuration row lasts that long, so the server gets one here
-- (9013, 2.5 sec); the client only shows durations in tooltips and doesn't need it.
-- Quiet Contemplation (901137) lasts 20 sec, also new (9014).
DELETE FROM `spellduration_dbc` WHERE `ID` IN (9013, 9014);
INSERT INTO `spellduration_dbc` (`ID`, `Duration`, `DurationPerLevel`, `MaxDuration`) VALUES
(9013, 2500, 0, 2500),
(9014, 20000, 0, 20000);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (901133, 901136, 901138, 901139);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901133, 'spell_retail_racials_azerite_surge'),
(901136, 'spell_retail_racials_azerite_surge_iii'),
(901138, 'spell_retail_racials_ingest_minerals'),
(901139, 'spell_retail_racials_ingesting');

-- Its stages, on Retail's attack power coefficients, from spell power or attack power: I burns enemies in front for
-- 200%, II heals allies in front for 100%, III burns the healthiest enemy in front for another 75%.
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901134, 901135, 901136);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901134, 2, 0, 2, 0, 'Earthen - Azerite Surge I'),
(901135, 1, 0, 1, 0, 'Earthen - Azerite Surge II'),
(901136, 0.75, 0, 0.75, 0, 'Earthen - Azerite Surge III');

-- The heal's cone is as wide as the damage's (104 degrees; an ally cone is 60 by default).
DELETE FROM `spell_cone` WHERE `ID` = 901135;
INSERT INTO `spell_cone` (`ID`, `ConeDegrees`) VALUES (901135, 104);

-- Earthen borrowed the Dwarf racials (skill line 101: Find Treasure, Stoneform, Gun Specialization, Mace
-- Specialization, Frost Resistance) until they had their own. The DBCs no longer give them to race 30; this clears
-- any server-side grant of them as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~536870912
    WHERE `skill` = 101 AND `raceMask` & 536870912 AND `raceMask` <> 536870912;
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 101 AND `raceMask` = 536870912;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~536870912
    WHERE `Spell` IN (2481, 20594, 20595, 20596, 59224) AND `racemask` & 536870912 AND `racemask` <> 536870912;
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` IN (2481, 20594, 20595, 20596, 59224) AND `racemask` = 536870912;
