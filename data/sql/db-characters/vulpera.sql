-- mod-retail-racials: Vulpera (13). Run on the characters database. Safe to run again.
USE acore_characters;

-- Existing Vulpera lose the Tauren racials they borrowed (War Stomp, Endurance, Nature Resistance, Cultivation)
-- and the Tauren Racial skill line (124).
DELETE `cs` FROM `character_spell` `cs` JOIN `characters` `c` ON `c`.`guid` = `cs`.`guid`
    WHERE `c`.`race` = 13 AND `cs`.`spell` IN (20549, 20550, 20551, 20552);
DELETE `ck` FROM `character_skills` `ck` JOIN `characters` `c` ON `c`.`guid` = `ck`.`guid`
    WHERE `c`.`race` = 13 AND `ck`.`skill` = 124;
