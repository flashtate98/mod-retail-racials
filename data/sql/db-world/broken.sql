-- mod-retail-racials: Broken (26). Run on the world database. Safe to run again.
USE acore_world;

-- Every Broken gets the Broken Racial skill line (805): Hardened Survivor, Fel-Scarred and Remnant of the Naaru
-- (900190-900192) and Spirit of Nobundo (901150). Its spells come with it, at the next login for existing characters
-- and bots. Wherever the first three were granted before can stay.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 805;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(33554432, 0, 805, 0, 'Broken - Racial');

-- Spirit of Nobundo channels for 6 sec. No SpellDuration row lasts that long, so the server gets one here; the client
-- only shows durations in tooltips.
DELETE FROM `spellduration_dbc` WHERE `ID` = 9017;
INSERT INTO `spellduration_dbc` (`ID`, `Duration`, `DurationPerLevel`, `MaxDuration`) VALUES (9017, 6000, 0, 6000);

-- Its pulse heals from her maximum health (src/Broken.cpp), not spell power.
DELETE FROM `spell_script_names` WHERE `spell_id` = 901152;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (901152, 'spell_retail_racials_spirit_of_nobundo_pulse');
DELETE FROM `spell_bonus_data` WHERE `entry` = 901152;
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901152, 0, 0, 0, 0, 'Broken - Spirit of Nobundo');
