-- mod-retail-racials: Highmountain Tauren. Run on the world database. Safe to run again.
USE acore_world;

-- Every Highmountain Tauren gets the Highmountain Tauren Racial skill line (791); its spells come with it, at the
-- next login for existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 791;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(8388608, 0, 791, 0, 'Highmountain Tauren - Racial');

-- Bull Rush, its rush and Rugged Tenacity are scripted in src/HighmountainTauren.cpp
-- (Waste Not, Want Not is a player script there and needs no row).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901020, 901021, 901023);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901020, 'spell_retail_racials_bull_rush'),
(901021, 'spell_retail_racials_bull_rush_rush'),
(901023, 'spell_retail_racials_rugged_tenacity');
