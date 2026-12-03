-- mod-retail-racials: Nightborne. Run on the world database. Safe to run again.
USE acore_world;

-- Every Nightborne gets the Nightborne Racial skill line (792); its spells come with it, at the next login for
-- existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 792;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(8192, 0, 792, 0, 'Nightborne - Racial');

-- Arcane Pulse: 1.5 x attack power, or 1.5 x spell power for casters (hybrids get both).
DELETE FROM `spell_bonus_data` WHERE `entry` = 901030;
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901030, 1.5, 0, 1.5, 0, 'Nightborne - Arcane Pulse');

-- Cantrips' Eldritch Grimoire: a mailbox, copied from MOLL-E's (191605), shown as Retail's Cantrips book
-- (GameObjectDisplayInfo 9625: spells\nightborne_eldritchgrimoire, turned and raised to waist height).
DELETE FROM `gameobject_template` WHERE `entry` = 901031;
CREATE TEMPORARY TABLE `retail_racials_grimoire` SELECT * FROM `gameobject_template` WHERE `entry` = 191605;
UPDATE `retail_racials_grimoire` SET `entry` = 901031, `name` = 'Eldritch Grimoire', `displayId` = 9625;
INSERT INTO `gameobject_template` SELECT * FROM `retail_racials_grimoire`;
DROP TEMPORARY TABLE `retail_racials_grimoire`;
