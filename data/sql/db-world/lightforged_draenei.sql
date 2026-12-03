-- mod-retail-racials: Lightforged Draenei. Run on the world database. Safe to run again.
USE acore_world;

-- Every Lightforged Draenei gets the Lightforged Draenei Racial skill line (793); its spells come with it, at the
-- next login for existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 793;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(262144, 0, 793, 0, 'Lightforged Draenei - Racial');

-- Light's Judgment and its strike are scripted in src/LightforgedDraenei.cpp (Light's Reckoning and Demonbane are
-- player scripts there and need no rows).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901044, 901045);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901044, 'spell_retail_racials_lights_judgment_aura'),
(901045, 'spell_retail_racials_lights_judgment_strike');

-- Light's Judgment's strike: 2 x attack power, or 2 x spell power for casters (hybrids get both).
-- Light's Reckoning's damage and heal are 10% of max health, set by the script: no bonus on top.
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901042, 901043, 901045);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901042, 0, 0, 0, 0, 'Lightforged Draenei - Light''s Reckoning damage'),
(901043, 0, 0, 0, 0, 'Lightforged Draenei - Light''s Reckoning heal'),
(901045, 2, 0, 2, 0, 'Lightforged Draenei - Light''s Judgment strike');

-- Forge of Light: an anvil (spell focus 1) shown as Retail's Lightforged anvil (GameObjectDisplayInfo 9626), and an
-- unseen forge (spell focus 3, the invisible trap model) at the same spot, so every Blacksmithing recipe works.
DELETE FROM `gameobject_template` WHERE `entry` IN (901046, 901047);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data1`, `VerifiedBuild`) VALUES
(901046, 8, 9626, 'Forge of Light', 1, 1, 10, 12340),
(901047, 8, 1287, 'Forge of Light', 1, 3, 10, 12340);
