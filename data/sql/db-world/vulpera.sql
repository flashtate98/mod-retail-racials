-- mod-retail-racials: Vulpera (13). Run on the world database. Safe to run again.
USE acore_world;

-- Every Vulpera gets the Vulpera Racial skill line (807): Fire Resistance (900160), Bag of Tricks (901170), Rummage
-- Your Bag (901176) and Nose For Trouble (901177). Its spells come with it, at the next login for existing characters
-- and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 807;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(4096, 0, 807, 0, 'Vulpera - Racial');

-- Vulpera borrowed the Tauren racials (skill line 124: War Stomp, Endurance, Nature Resistance, Cultivation) until
-- they had their own. The DBCs no longer give them to race 13; this clears any server-side grant of them as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~4096
    WHERE `skill` = 124 AND `raceMask` & 4096 AND `raceMask` <> 4096;
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 124 AND `raceMask` = 4096;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~4096
    WHERE `Spell` IN (20549, 20550, 20551, 20552) AND `racemask` & 4096 AND `racemask` <> 4096;
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` IN (20549, 20550, 20551, 20552) AND `racemask` = 4096;

-- Rummage Your Bag's bag (src/Vulpera.cpp): display 60245, the gnoll bag model. Its owner clicks it to choose tricks;
-- nobody can attack it, and it goes away after a minute. It can't turn (unit_flags2 0x8000), so it stays put instead
-- of following its owner around while the menu is open.
DELETE FROM `creature_template` WHERE `entry` = 901170;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `unit_class`,
    `unit_flags`, `unit_flags2`, `type`, `AIName`, `MovementType`, `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(901170, 'Bag of Tricks', '', 1, 1, 35, 1, 1, 770, 32768, 10, '', 0, 0, 0, 'npc_retail_racials_bag_of_tricks');
DELETE FROM `creature_template_model` WHERE `CreatureID` = 901170;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(901170, 0, 60245, 1, 1, 0);
DELETE FROM `creature_model_info` WHERE `DisplayID` = 60245;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`) VALUES
(60245, 0.5, 1.0, 2, 0);
-- The bag's pages: the first, the harmful and helpful lists, and one per trick.
DELETE FROM `npc_text` WHERE `ID` IN (901170, 901171, 901172, 901180, 901181);
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`) VALUES
(901170, 'Select which of your tricks you want to use when you reach into your Bag of Tricks. You can always make different choices later, and once you''ve discovered a Trick you cannot permanently lose it.', 1),
(901171, 'Here you can pick from the Tricks you''ve collected that harm your foes. Only one can be enabled at a time; enabling another disables it.', 1),
(901172, 'Here you can pick from the Tricks you''ve collected that help you and your allies. Only one can be enabled at a time; enabling another disables it.', 1),
(901180, 'Corrosive Vial$B$BSplash your enemy with corrosive fluid, dealing Nature damage and slowing them. A good reason not to drop your bag!', 1),
(901181, 'Healing Vial$B$BHeals a friend with Nature magic and quickens their step. Share the wealth!', 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (901170, 901176, 901177);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901170, 'spell_retail_racials_bag_of_tricks'),
(901176, 'spell_retail_racials_rummage_your_bag'),
(901177, 'spell_retail_racials_nose_for_trouble');

-- The tricks hit and heal from attack power or spell power (src/Vulpera.cpp), so neither adds to them again.
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901171, 901172);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901171, 0, 0, 0, 0, 'Vulpera - Corrosive Vial'),
(901172, 0, 0, 0, 0, 'Vulpera - Healing Vial');
