-- mod-retail-racials: retail racials for the original ten races. Run on the world database. Safe to run again.
-- (Their spells come with the races' own racial skill lines, so no playercreateinfo rows are needed.)
USE acore_world;

-- No Place Like Home (on the Hearthstone itself), Touch of Elune and Touch of the Grave are scripted in
-- src/VanillaRaces.cpp.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_retail_racials_no_place_like_home', 'spell_retail_racials_touch_of_elune', 'spell_retail_racials_touch_of_the_grave');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8690, 'spell_retail_racials_no_place_like_home'),
(901063, 'spell_retail_racials_touch_of_elune'),
(901067, 'spell_retail_racials_touch_of_the_grave');

-- Touch of the Grave: 20% on dealing damage (melee, ranged or spells), at most once every 15 sec.
DELETE FROM `spell_proc` WHERE `SpellId` = 901067;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`, `Cooldown`) VALUES
(901067, 0x11154, 1, 2, 20, 15000);

-- Its drain is already Max(attack power x 1.25, spell power) x 0.25 (the script works it out): no bonus on top.
DELETE FROM `spell_bonus_data` WHERE `entry` = 901068;
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901068, 0, 0, 0, 0, 'Forsaken - Touch of the Grave drain');
