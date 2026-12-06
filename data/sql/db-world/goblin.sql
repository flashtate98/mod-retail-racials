-- mod-retail-racials: Goblin (9). Run on the world database. Safe to run again.
USE acore_world;

-- Every Goblin gets the Goblin Racial skill line (798); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 798;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(256, 0, 798, 0, 'Goblin - Racial');

-- Pack Hobgoblin, Rocket Jump and Best Deals Anywhere are scripted in src/Goblin.cpp (Best Deals is a player
-- script and needs no row).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901090, 901092);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901090, 'spell_retail_racials_pack_hobgoblin'),
(901092, 'spell_retail_racials_rocket_jump');

-- Rocket Barrage: 42.9% of spell power and 50% of attack power on top of its 1 + 2 per level.
DELETE FROM `spell_bonus_data` WHERE `entry` = 901091;
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901091, 0.429, 0, 0.5, 0, 'Goblin - Rocket Barrage');

-- Gobber (901090): Booty Bay's banker Viznik Goldgrubber (2625), renamed, friendly to everyone, can't be attacked,
-- and nothing but a banker: clicking him opens your bank. Retail's hobgoblin: display 60243 (creature\hobgoblin2,
-- red, in his pants and bracers).
DELETE FROM `creature_template` WHERE `entry` = 901090;
DROP TEMPORARY TABLE IF EXISTS `tmp_retail_racials_gobber`;
CREATE TEMPORARY TABLE `tmp_retail_racials_gobber` SELECT * FROM `creature_template` WHERE `entry` = 2625;
UPDATE `tmp_retail_racials_gobber` SET `entry` = 901090, `name` = 'Gobber', `subname` = 'Pack Hobgoblin', `gossip_menu_id` = 0,
    `faction` = 35, `npcflag` = 131072, `unit_flags` = 0x302, `AIName` = '', `ScriptName` = '';
INSERT INTO `creature_template` SELECT * FROM `tmp_retail_racials_gobber`;
DROP TEMPORARY TABLE `tmp_retail_racials_gobber`;

DELETE FROM `creature_template_model` WHERE `CreatureID` = 901090;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(901090, 0, 60243, 1, 1, 12340);

-- The server needs every display's size: without this row it refuses to load Gobber at all. A big hobgoblin, so a
-- wider reach than the goblin banker's.
DELETE FROM `creature_model_info` WHERE `DisplayID` = 60243;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`, `VerifiedBuild`) VALUES
(60243, 0.6, 1.5, 0, 0, 12340);
