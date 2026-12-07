-- mod-retail-racials: Mechagnome (31). Run on the characters database. Safe to run again.
USE acore_characters;

-- Existing Mechagnomes lose the Gnome racials they borrowed (Escape Artist, Expansive Mind, Engineering
-- Specialization, Arcane Resistance) and the Racial - Gnome skill line (753).
DELETE `cs` FROM `character_spell` `cs` JOIN `characters` `c` ON `c`.`guid` = `cs`.`guid`
    WHERE `c`.`race` = 31 AND `cs`.`spell` IN (20589, 20591, 20592, 20593);
DELETE `ck` FROM `character_skills` `ck` JOIN `characters` `c` ON `c`.`guid` = `ck`.`guid`
    WHERE `c`.`race` = 31 AND `ck`.`skill` = 753;
