-- mod-retail-racials: Haranir (29). Run on the world database. Safe to run again.
USE acore_world;

-- Every Haranir gets the Haranir Racial skill line (799); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 799;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(268435456, 0, 799, 0, 'Haranir - Racial');

-- One With Nature's Finesse and Subterranean Predator's experience bonus are a player script in src/Haranir.cpp
-- and need no rows.
