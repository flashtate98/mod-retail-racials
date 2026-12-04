-- mod-retail-racials: Pandaren (Horde 15, Alliance 17). Run on the world database. Safe to run again.
USE acore_world;

-- Every Pandaren gets the Pandaren Racial skill line (795); its spells come with it, at the next login for existing
-- characters and bots. Bouncy, Epicurean and Inner Peace are scripted in src/Pandaren.cpp and need no other rows.
-- (The first version used 794, which is Archaeology's skill ID: its row is removed here too.)
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 795 OR (`skill` = 794 AND `comment` = 'Pandaren - Racial');
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(81920, 0, 795, 0, 'Pandaren - Racial');
