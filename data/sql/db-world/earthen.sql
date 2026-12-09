-- mod-retail-racials: Earthen (30). Run on the world database. Safe to run again.
USE acore_world;

-- Every Earthen gets the Earthen Racial skill line (802); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 802;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(536870912, 0, 802, 0, 'Earthen - Racial');

-- Wide-Eyed Wonder's exploration experience and Hyper Productive's extra gems are a player script in src/Earthen.cpp
-- and need no rows.
