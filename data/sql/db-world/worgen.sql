-- mod-retail-racials: Worgen (16). Run on the world database. Safe to run again.
USE acore_world;

-- Every Worgen gets the Worgen Racial skill line (809): Viciousness (900120), Aberration (900121), Flayer (900122),
-- Darkflight (901210), Running Wild (901211), Calm the Wolf (901212) and Two Forms (68996). Its spells come with it, at
-- the next login for existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 809;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(32768, 0, 809, 0, 'Worgen - Racial');

-- Worgen borrowed the Human racials (skill line 754: Diplomacy, Sword and Mace Specialization, The Human Spirit,
-- Perception, Every Man for Himself) until they had their own. The DBCs no longer give them to race 16; this clears
-- any server-side grant of them as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~32768
    WHERE `skill` = 754 AND `raceMask` & 32768 AND `raceMask` <> 32768;
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 754 AND `raceMask` = 32768;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~32768
    WHERE `Spell` IN (20597, 20598, 20599, 20864, 58985, 59752) AND `racemask` & 32768 AND `racemask` <> 32768;
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` IN (20597, 20598, 20599, 20864, 58985, 59752) AND `racemask` = 32768;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (901211, 901212);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901211, 'spell_retail_racials_running_wild'),
(901212, 'spell_retail_racials_calm_the_wolf');
