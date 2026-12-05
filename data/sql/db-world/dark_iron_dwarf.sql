-- mod-retail-racials: Dark Iron Dwarf (28). Run on the world database. Safe to run again.
USE acore_world;

-- Every Dark Iron Dwarf gets the Dark Iron Dwarf Racial skill line (797); its spells come with it, at the next login
-- for existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 797;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(134217728, 0, 797, 0, 'Dark Iron Dwarf - Racial');

-- Mole Machine, Fireblood and Dungeon Delver are scripted in src/DarkIronDwarf.cpp (Mass Production's speed is an
-- all-spells script there and needs no row).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901080, 901081, 901087);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901080, 'spell_retail_racials_mole_machine'),
(901081, 'spell_retail_racials_fireblood'),
(901087, 'spell_retail_racials_dungeon_delver');

-- Mole Machine: the machine it summons (901080), and the drill sites placed around the world to discover (901081).
-- Both use the Brewfest Dark Iron mole machine (GameObjectDisplayInfo 7510) until Retail's model is in.
-- Place a drill site in game by standing where it should be and typing: .gobject add 901081
-- (you come up 3 yards in front of it, facing the way it faces; .gobject turn and .gobject move adjust it).
DELETE FROM `gameobject_template` WHERE `entry` IN (901080, 901081);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(901080, 10, 7510, 'Mole Machine', 0.6, 'go_retail_racials_mole_machine', 12340),
(901081, 10, 7510, 'Mole Machine Drill Site', 0.6, 'go_retail_racials_mole_machine_drill_site', 12340);

-- What the mole machine says when it asks where to go.
DELETE FROM `npc_text` WHERE `ID` = 901080;
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`) VALUES
(901080, 'The mole machine rumbles, its drill already turning. Where to?', 1);
