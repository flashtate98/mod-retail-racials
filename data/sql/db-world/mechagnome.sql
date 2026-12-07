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
