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

-- Mole Machine: the machine it summons and the one you come out of (901080, display 9628: Retail's travel machine),
-- and the dormant machines placed around the world to unlock (901081, display 9627: Retail's dormant machine).
-- Place a dormant machine in game by standing where it should be, facing the way it should face, and typing:
--   .gobject add 901081
-- You come up 4 yards in front of it. .gobject move, .gobject turn and .gobject delete adjust it.
DELETE FROM `gameobject_template` WHERE `entry` IN (901080, 901081);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `ScriptName`, `VerifiedBuild`) VALUES
(901080, 10, 9628, 'Mole Machine', 0.4, 'go_retail_racials_mole_machine', 12340),
(901081, 10, 9627, 'Dormant Mole Machine', 0.4, 'go_retail_racials_mole_machine_dormant', 12340);

-- What the mole machine says when it asks where to go.
DELETE FROM `npc_text` WHERE `ID` = 901080;
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`) VALUES
(901080, 'This console stands before steaming rubble.  The sounds of an engine can be heard below.', 1);
