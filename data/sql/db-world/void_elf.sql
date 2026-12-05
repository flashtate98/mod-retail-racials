-- mod-retail-racials: Void Elf (12). Run on the world database. Safe to run again.
USE acore_world;

-- Every Void Elf gets the Void Elf Racial skill line (796); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 796;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(2048, 0, 796, 0, 'Void Elf - Racial');

-- Spatial Rift is scripted in src/VoidElf.cpp.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901070, 901071);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901070, 'spell_retail_racials_spatial_rift'),
(901071, 'spell_retail_racials_spatial_rift_open');

-- Entropic Embrace: 33% when your abilities deal damage or heal, at most once a minute.
DELETE FROM `spell_proc` WHERE `SpellId` = 901073;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`, `Cooldown`) VALUES
(901073, 0x15510, 3, 2, 33, 60000);
