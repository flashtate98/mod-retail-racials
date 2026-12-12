-- mod-retail-racials: Eredar (22). Run on the world database. Safe to run again.
USE acore_world;

-- Every Eredar gets the Eredar Racial skill line (806): Fel Affinity, Demonic Insight and Arcane Acumen
-- (900180-900182) and Fel Spike (901160). Its spells come with it, at the next login for existing characters and
-- bots. Wherever the first three were granted before can stay.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 806;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(2097152, 0, 806, 0, 'Eredar - Racial');

-- Fel Spike's spike (src/Eredar.cpp): display 60244, the fel spike model at half size. Players can't select, attack
-- or hit it; it only plays its animations and goes away.
DELETE FROM `creature_template` WHERE `entry` = 901160;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `unit_class`,
    `unit_flags`, `type`, `AIName`, `MovementType`, `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(901160, 'Fel Spike', '', 1, 1, 35, 1, 33555202, 10, '', 0, 0, 0, 'npc_retail_racials_fel_spike');
DELETE FROM `creature_template_model` WHERE `CreatureID` = 901160;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(901160, 0, 60244, 1, 1, 0);
-- The server won't create a creature whose display has no model info, whatever creature_template_model says.
DELETE FROM `creature_model_info` WHERE `DisplayID` = 60244;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`) VALUES
(60244, 0.5, 1.5, 2, 0);

-- Fel Spike hits and bleeds from attack power or spell power (src/Eredar.cpp), so neither adds to it again. Its
-- bleed (901162) lasts 6 sec: SpellDuration 9017, added with the Broken racials and added again here in case.
DELETE FROM `spellduration_dbc` WHERE `ID` = 9017;
INSERT INTO `spellduration_dbc` (`ID`, `Duration`, `DurationPerLevel`, `MaxDuration`) VALUES (9017, 6000, 0, 6000);
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901160, 901161);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901160, 'spell_retail_racials_fel_spike'),
(901161, 'spell_retail_racials_fel_spike_hit');
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901160, 901161, 901162);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901161, 0, 0, 0, 0, 'Eredar - Fel Spike hit'),
(901162, 0, 0, 0, 0, 'Eredar - Fel Spike bleed');
