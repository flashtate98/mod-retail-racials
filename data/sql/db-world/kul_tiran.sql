-- mod-retail-racials: Kul Tiran. Run on the world database. Safe to run again.
USE acore_world;

-- Every Kul Tiran gets the Kul Tiran Racial skill line (790); its spells come with it, at the next login for
-- existing characters and bots.
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 790;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(67108864, 0, 790, 0, 'Kul Tiran - Racial');

-- Haymaker deals 75% of attack power; Brush It Off's heal gets no bonus from spell power.
DELETE FROM `spell_bonus_data` WHERE `entry` IN (901010, 901012);
INSERT INTO `spell_bonus_data` (`entry`, `direct_bonus`, `dot_bonus`, `ap_bonus`, `ap_dot_bonus`, `comments`) VALUES
(901010, 0, 0, 0.75, 0, 'Kul Tiran - Haymaker'),
(901012, 0, 0, 0, 0, 'Kul Tiran - Brush It Off heal');

-- Jack of All Trades: its last eight professions ride on three hidden spells.
DELETE FROM `spell_linked_spell` WHERE `spell_trigger` = 901015;
INSERT INTO `spell_linked_spell` (`spell_trigger`, `spell_effect`, `type`, `comment`) VALUES
(901015, 901016, 2, 'Kul Tiran - Jack of All Trades (Blacksmithing, Herbalism, Jewelcrafting)'),
(901015, 901017, 2, 'Kul Tiran - Jack of All Trades (Leatherworking, Mining, Skinning)'),
(901015, 901018, 2, 'Kul Tiran - Jack of All Trades (Enchanting, Inscription)');

-- Brush It Off's heal is scripted in src/KulTiran.cpp.
DELETE FROM `spell_script_names` WHERE `spell_id` = 901011;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901011, 'spell_retail_racials_brush_it_off');
