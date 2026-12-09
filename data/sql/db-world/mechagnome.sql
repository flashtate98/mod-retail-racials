-- mod-retail-racials: Mechagnome (31). Run on the world database. Safe to run again.
USE acore_world;

-- Every Mechagnome gets the Mechagnome Racial skill line (801); its spells come with it, at the next login for
-- existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 801;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(1073741824, 0, 801, 0, 'Mechagnome - Racial');

DELETE FROM `spell_script_names` WHERE `spell_id` = 901110;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901110, 'spell_retail_racials_combat_analysis');

-- Mechagnomes borrowed the Gnome racials (skill line 753: Escape Artist, Expansive Mind, Engineering Specialization,
-- Arcane Resistance) until they had their own. The DBCs no longer give them to race 31; this clears any server-side
-- grant of them as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~1073741824
    WHERE `skill` = 753 AND `raceMask` & 1073741824 AND `raceMask` <> 1073741824;
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 753 AND `raceMask` = 1073741824;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~1073741824
    WHERE `Spell` IN (20589, 20591, 20592, 20593) AND `racemask` & 1073741824 AND `racemask` <> 1073741824;
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` IN (20589, 20591, 20592, 20593) AND `racemask` = 1073741824;

-- Hyper Organic Light Originator (901118) summons two Organic Light duplicates (creature 901110) for 15 sec, through
-- 901119 and 901120 (Mirror Image's summons). Each is Mirror Image (31216) under another name and script: it takes on
-- the Mechagnome's look, glows blue, takes over their threat and attacks their target.
DELETE FROM `creature_template` WHERE `entry` = 901110;
DROP TEMPORARY TABLE IF EXISTS `tmp_retail_racials_organic_light`;
CREATE TEMPORARY TABLE `tmp_retail_racials_organic_light` SELECT * FROM `creature_template` WHERE `entry` = 31216;
UPDATE `tmp_retail_racials_organic_light` SET `entry` = 901110, `name` = 'Organic Light', `subname` = '',
    `AIName` = '', `ScriptName` = 'npc_retail_racials_organic_light';
INSERT INTO `creature_template` SELECT * FROM `tmp_retail_racials_organic_light`;
DROP TEMPORARY TABLE `tmp_retail_racials_organic_light`;

DELETE FROM `creature_template_model` WHERE `CreatureID` = 901110;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
SELECT 901110, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild` FROM `creature_template_model` WHERE `CreatureID` = 31216;
