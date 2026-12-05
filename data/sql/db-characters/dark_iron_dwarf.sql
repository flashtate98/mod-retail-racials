-- mod-retail-racials: Dark Iron Dwarf. Run on the characters database. Safe to run again.
USE acore_characters;

-- The Mole Machine drill sites each character has discovered (gameobject spawn ids of gameobject 901081).
CREATE TABLE IF NOT EXISTS `character_retail_racials_mole_machine` (
  `guid` INT UNSIGNED NOT NULL COMMENT 'characters.guid',
  `spawn_id` INT UNSIGNED NOT NULL COMMENT 'world gameobject.guid of a drill site',
  PRIMARY KEY (`guid`, `spawn_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='mod-retail-racials: discovered Mole Machine destinations';
