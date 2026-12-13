-- mod-retail-racials: Vulpera (13). Run on the characters database. Safe to run again.
USE acore_characters;

-- Existing Vulpera lose the Tauren racials they borrowed (War Stomp, Endurance, Nature Resistance, Cultivation)
-- and the Tauren Racial skill line (124).
DELETE `cs` FROM `character_spell` `cs` JOIN `characters` `c` ON `c`.`guid` = `cs`.`guid`
    WHERE `c`.`race` = 13 AND `cs`.`spell` IN (20549, 20550, 20551, 20552);
DELETE `ck` FROM `character_skills` `ck` JOIN `characters` `c` ON `c`.`guid` = `ck`.`guid`
    WHERE `c`.`race` = 13 AND `ck`.`skill` = 124;

-- Where each Vulpera's camp is, for Return to Camp. Kept until they make a new one.
CREATE TABLE IF NOT EXISTS `retail_racials_camp` (
    `guid` INT UNSIGNED NOT NULL,
    `map` SMALLINT UNSIGNED NOT NULL,
    `x` FLOAT NOT NULL,
    `y` FLOAT NOT NULL,
    `z` FLOAT NOT NULL,
    `o` FLOAT NOT NULL,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod-retail-racials: Vulpera camps';
