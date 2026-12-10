-- mod-retail-racials: Earthen (30). Run on the characters database. Safe to run again.
USE acore_characters;

-- Existing Earthen lose the Dwarf racials they borrowed (Find Treasure, Stoneform, Gun Specialization, Mace
-- Specialization, Frost Resistance) and the Dwarf Racial skill line (101).
DELETE `cs` FROM `character_spell` `cs` JOIN `characters` `c` ON `c`.`guid` = `cs`.`guid`
    WHERE `c`.`race` = 30 AND `cs`.`spell` IN (2481, 20594, 20595, 20596, 59224);
DELETE `ck` FROM `character_skills` `ck` JOIN `characters` `c` ON `c`.`guid` = `ck`.`guid`
    WHERE `c`.`race` = 30 AND `ck`.`skill` = 101;
