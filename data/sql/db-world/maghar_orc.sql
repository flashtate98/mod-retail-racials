-- mod-retail-racials: Mag'har Orc. Run on the world database. Safe to run again.
USE acore_world;

-- Every Mag'har Orc gets the Mag'har Orc Racial skill line (789); its spells come with it. The core grants default
-- skills at every login, so existing characters and bots get it the next time they log in.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 789;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(4194304, 0, 789, 0, 'Mag''har Orc - Racial');

-- Sympathetic Vigor: the owner's passive (901006) gives every pet the health aura (901007).
DELETE FROM `spell_pet_auras` WHERE `spell` = 901006;
INSERT INTO `spell_pet_auras` (`spell`, `effectId`, `pet`, `aura`) VALUES
(901006, 0, 0, 901007);

-- Ancestral Call picks its buff in mod-retail-racials (src/MagharOrc.cpp).
DELETE FROM `spell_script_names` WHERE `spell_id` = 901000;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901000, 'spell_flashwow_ancestral_call');
