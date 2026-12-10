-- mod-retail-racials: Earthen (30). Run on the world database. Safe to run again.
USE acore_world;

-- Every Earthen gets the Earthen Racial skill line (802); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 802;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(536870912, 0, 802, 0, 'Earthen - Racial');

-- Wide-Eyed Wonder's exploration experience and Hyper Productive's extra gems are a player script in src/Earthen.cpp
-- and need no rows.

-- Earthen borrowed the Dwarf racials (skill line 101: Find Treasure, Stoneform, Gun Specialization, Mace
-- Specialization, Frost Resistance) until they had their own. The DBCs no longer give them to race 30; this clears
-- any server-side grant of them as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~536870912
    WHERE `skill` = 101 AND `raceMask` & 536870912 AND `raceMask` <> 536870912;
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 101 AND `raceMask` = 536870912;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~536870912
    WHERE `Spell` IN (2481, 20594, 20595, 20596, 59224) AND `racemask` & 536870912 AND `racemask` <> 536870912;
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` IN (2481, 20594, 20595, 20596, 59224) AND `racemask` = 536870912;
