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

-- Step 2: tricks found in dungeons. Each drops as a Vulpera-only item (20%, only for a Vulpera who doesn't know it
-- yet) that teaches the trick: its item casts 901187-901189, which teaches the hidden 901184-901186.
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901178, 901179, 901180);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901178, 0, 0, 0, 0, 'Vulpera - Flames of Fury'),
(901179, 0, 0, 0, 0, 'Vulpera - Sinister Shadows'),
(901180, 0, 0, 0, 0, 'Vulpera - Holy Relic');

DELETE FROM `item_template` WHERE `entry` IN (901178, 901179, 901180);
INSERT INTO `item_template` (`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`,
    `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `maxcount`, `stackable`,
    `spellid_1`, `spelltrigger_1`, `spellcharges_1`, `bonding`, `description`, `Material`) VALUES
(901178, 15, 4, -1, 'Flames of Fury', 68774, 3, 0, -1, 4096, 1, 1, 1, 901187, 0, -1, 1, 'A trick for your Bag of Tricks.', 4),
(901179, 15, 4, -1, 'Sinister Shadows', 68775, 3, 0, -1, 4096, 1, 1, 1, 901188, 0, -1, 1, 'A trick for your Bag of Tricks.', 4),
(901180, 15, 4, -1, 'Holy Relic', 68776, 3, 0, -1, 4096, 1, 1, 1, 901189, 0, -1, 1, 'A trick for your Bag of Tricks.', 4);

-- Emperor Dagran Thaurissan (9019), Archmage Arugal (4275), High Inquisitor Whitemane (3977).
DELETE FROM `creature_loot_template` WHERE `Item` IN (901178, 901179, 901180);
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`,
    `MinCount`, `MaxCount`, `Comment`) VALUES
(9019, 901178, 0, 20, 0, 1, 0, 1, 1, 'Emperor Dagran Thaurissan - Flames of Fury (Vulpera trick)'),
(4275, 901179, 0, 20, 0, 1, 0, 1, 1, 'Archmage Arugal - Sinister Shadows (Vulpera trick)'),
(3977, 901180, 0, 20, 0, 1, 0, 1, 1, 'High Inquisitor Whitemane - Holy Relic (Vulpera trick)');

-- Only a Vulpera who doesn't know the trick yet can loot it.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 1 AND `SourceEntry` IN (901178, 901179, 901180);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(1, 9019, 901178, 0, 0, 16, 0, 4096, 0, 0, 0, 0, 0, '', 'Flames of Fury: Vulpera only'),
(1, 9019, 901178, 0, 0, 25, 0, 901184, 0, 0, 1, 0, 0, '', 'Flames of Fury: not known yet'),
(1, 4275, 901179, 0, 0, 16, 0, 4096, 0, 0, 0, 0, 0, '', 'Sinister Shadows: Vulpera only'),
(1, 4275, 901179, 0, 0, 25, 0, 901185, 0, 0, 1, 0, 0, '', 'Sinister Shadows: not known yet'),
(1, 3977, 901180, 0, 0, 16, 0, 4096, 0, 0, 0, 0, 0, '', 'Holy Relic: Vulpera only'),
(1, 3977, 901180, 0, 0, 25, 0, 901186, 0, 0, 1, 0, 0, '', 'Holy Relic: not known yet');

-- The pages for the new tricks in the bag.
DELETE FROM `npc_text` WHERE `ID` IN (901182, 901183, 901184);
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`) VALUES
(901182, 'Flames of Fury$B$BBlast your enemy with the FLAMES, dealing Fire damage and slowing them.', 1),
(901183, 'Sinister Shadows$B$BTorment the enemy with sinister power, dealing Shadow damage and slowing them.', 1),
(901184, 'Holy Relic$B$BHeals a friend with Holy magic and quickens their step. Share the wealth!', 1);

-- Make Camp and Return to Camp (src/Vulpera.cpp). Camping (901191) lasts 10 minutes (SpellDuration 9018); Camp
-- Dust (901193) 2.5 sec (9013, added with the Earthen racials and again here in case).
DELETE FROM `spellduration_dbc` WHERE `ID` IN (9013, 9018);
INSERT INTO `spellduration_dbc` (`ID`, `Duration`, `DurationPerLevel`, `MaxDuration`) VALUES
(9013, 2500, 0, 2500),
(9018, 600000, 0, 600000);
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901190, 901191, 901192);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901190, 'spell_retail_racials_make_camp'),
(901191, 'spell_retail_racials_camping'),
(901192, 'spell_retail_racials_return_to_camp');

-- The camp is all gameobjects, so the campfire and pack highlight under the mouse like any campfire and the tent can
-- be solid. (Creatures 901191-901193 were the first try at it.)
DELETE FROM `creature_template` WHERE `entry` IN (901191, 901192, 901193);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (901191, 901192, 901193);
DELETE FROM `creature_model_info` WHERE `DisplayID` IN (60246, 60247, 60248);

-- The campfire: a cooking fire (campfire spell focus 4, within 10 yards) like Basic Campfire, showing the campfire
-- model (GameObjectDisplayInfo 9629). The Caravaneer's Pack: right-click for its menu (9630). The tent: at 75%, and
-- it can't be selected (9631).
DELETE FROM `gameobject_template` WHERE `entry` IN (901190, 901191, 901192);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data0`, `Data1`, `ScriptName`) VALUES
(901190, 8, 9629, 'Campfire', 1, 4, 10, ''),
(901191, 2, 9630, 'Caravaneer''s Pack', 1, 0, 0, 'go_retail_racials_caravaneers_pack'),
(901192, 5, 9631, 'Tent', 0.75, 0, 0, '');
DELETE FROM `gameobject_template_addon` WHERE `entry` = 901192;
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES (901192, 0, 16);
-- The dust as each piece appears needs attachment points the doodads don't have, so an invisible helper (the
-- Invisible Stalker's display 11686) carries it for a few seconds.
DELETE FROM `creature_template` WHERE `entry` = 901194;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `unit_class`,
    `unit_flags`, `unit_flags2`, `type`, `AIName`, `MovementType`, `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(901194, 'Camp Dust', '', 1, 1, 35, 0, 1, 33555202, 32768, 10, '', 0, 0, 0, '');
DELETE FROM `creature_template_model` WHERE `CreatureID` = 901194;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(901194, 0, 11686, 1, 1, 0);

-- Return to Camp's ride in: the caravan cart (display 60249), a vehicle (Vehicle 775) with one seat on its back
-- (VehicleSeat 7771). It can't be selected or attacked; its script drives it past the camp.
DELETE FROM `creature_template` WHERE `entry` = 901195;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `unit_class`,
    `unit_flags`, `unit_flags2`, `type`, `VehicleId`, `AIName`, `MovementType`, `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(901195, 'Caravan Cart', '', 1, 1, 35, 0, 1, 33555202, 0, 10, 775, '', 0, 0, 0, 'npc_retail_racials_caravan_cart');
DELETE FROM `creature_template_model` WHERE `CreatureID` = 901195;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(901195, 0, 60249, 1, 1, 0);
DELETE FROM `creature_model_info` WHERE `DisplayID` = 60249;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`) VALUES
(60249, 2.5, 2.0, 2, 0);

-- Hopping off the cart's back: a yard and a half behind it (seat 7771). AzerothCore only takes exit points from here.
DELETE FROM `vehicle_seat_addon` WHERE `SeatEntry` = 7771;
INSERT INTO `vehicle_seat_addon` (`SeatEntry`, `SeatOrientation`, `ExitParamX`, `ExitParamY`, `ExitParamZ`, `ExitParamO`, `ExitParamValue`) VALUES
(7771, 0, -5.7, 0, 0.5, 0, 1);

DELETE FROM `npc_text` WHERE `ID` = 901185;
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`) VALUES
(901185, 'Your caravan gear is packed away in here, ready for the road.', 1);
