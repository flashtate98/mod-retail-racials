-- mod-retail-racials: Zandalari Troll (18). Run on the world database. Safe to run again.
USE acore_world;

-- Every Zandalari gets the Zandalari Racial skill line (808): Regeneratin' (901200), City of Gold (901201) and
-- Pterrordax Swoop (901202). Its spells come with it, at the next login for existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 808;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(131072, 0, 808, 0, 'Zandalari Troll - Racial');

-- Zandalari borrowed the Troll racials (skill line 733: Regeneration, Beast Slaying, Throwing Specialization,
-- Berserking, Da Voodoo Shuffle) until they had their own. The DBCs no longer give them to race 18; this clears any
-- server-side grant of them as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~131072
    WHERE `skill` = 733 AND `raceMask` & 131072 AND `raceMask` <> 131072;
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 733 AND `raceMask` = 131072;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~131072
    WHERE `Spell` IN (20555, 20557, 20558, 26290, 26297, 58943) AND `racemask` & 131072 AND `racemask` <> 131072;
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` IN (20555, 20557, 20558, 26290, 26297, 58943) AND `racemask` = 131072;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (901200, 901202, 901203, 901205);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901200, 'spell_retail_racials_regeneratin'),
(901202, 'spell_retail_racials_pterrordax_swoop'),
(901203, 'spell_retail_racials_swoop_glide'),
(901205, 'spell_retail_racials_swoop_glide');

-- Regeneratin' heals exactly 50% of maximum health: no spell power on top.
DELETE FROM `spell_bonus_data` WHERE `entry` = 901200;
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901200, 0, 0, 0, 0, 'Zandalari Troll - Regeneratin''');

-- The pterrordax Pterrordax Swoop's glide mounts (display 60250, Retail's mount model). Only its look is used.
DELETE FROM `creature_template` WHERE `entry` = 901200;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `unit_class`,
    `unit_flags`, `unit_flags2`, `type`, `AIName`, `MovementType`, `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(901200, 'Pterrordax', '', 1, 1, 35, 0, 1, 0, 0, 1, '', 0, 1, 0, '');
DELETE FROM `creature_template_model` WHERE `CreatureID` = 901200;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(901200, 0, 60250, 1, 1, 0);
DELETE FROM `creature_model_info` WHERE `DisplayID` = 60250;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`) VALUES
(60250, 1.0, 1.5, 2, 0);
