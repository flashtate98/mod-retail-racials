-- mod-retail-racials: Haranir (29). Run on the world database. Safe to run again.
USE acore_world;

-- Every Haranir gets the Haranir Racial skill line (799); its spells come with it, at the next login for existing
-- characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 799;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(268435456, 0, 799, 0, 'Haranir - Racial');

-- One With Nature's Finesse and Subterranean Predator's experience bonus are a player script in src/Haranir.cpp
-- and need no rows.

-- Thorn Bloom (901103) sets off two halves at the spot: 901104 hits up to 8 enemies, 901105 heals up to 8 allies,
-- within 10 yards. Retail's attack power coefficients, on spell power or attack power: enemies take 50% at once and
-- 150% over 12 sec (4 ticks), allies are healed 65% at once and 180% over 12 sec.
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901104, 901105);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901104, 0.5, 0.375, 0.5, 0.375, 'Haranir - Thorn Bloom (enemies)'),
(901105, 0.65, 0.45, 0.65, 0.45, 'Haranir - Thorn Bloom (allies)');
