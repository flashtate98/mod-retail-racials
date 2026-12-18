-- mod-retail-racials: Dracthyr (20 and 21). Run on the world database. Safe to run again.
USE acore_world;

-- Every Dracthyr gets the Dracthyr Racial skill line (810): Wing Buffet (901220), Tail Swipe (901221), Chosen Identity
-- (901222), Awakened (901223) and Visage's regeneration (901225). Its spells come with it, at the next login for
-- existing characters and bots. The Visage toggle (372014) stays mod-retail-customization's (TwoForms.RaceSpells).
DELETE FROM `playercreateinfo_skills` WHERE `skill` = 810;
INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`) VALUES
(1572864, 0, 810, 0, 'Dracthyr - Racial');

-- Dracthyr borrowed the Dwarf racials (20, skill line 101) and the Orc racials (21, skill line 125) until they had their
-- own. The DBCs no longer give them; this clears any server-side grant as well.
UPDATE `playercreateinfo_skills` SET `raceMask` = `raceMask` & ~1572864
    WHERE `skill` IN (101, 125) AND `raceMask` & 1572864 AND (`raceMask` & ~1572864) <> 0;
DELETE FROM `playercreateinfo_skills` WHERE `skill` IN (101, 125) AND `raceMask` <> 0 AND (`raceMask` & ~1572864) = 0;
UPDATE `playercreateinfo_spell_custom` SET `racemask` = `racemask` & ~1572864
    WHERE `Spell` IN (2481, 20594, 20595, 20596, 59224, 20572, 20573, 20574, 20575, 20576, 21563, 33697, 33702, 54562, 65222)
    AND `racemask` & 1572864 AND (`racemask` & ~1572864) <> 0;
DELETE FROM `playercreateinfo_spell_custom`
    WHERE `Spell` IN (2481, 20594, 20595, 20596, 59224, 20572, 20573, 20574, 20575, 20576, 21563, 33697, 33702, 54562, 65222)
    AND `racemask` <> 0 AND (`racemask` & ~1572864) = 0;

-- Calm the Wolf now shares Chosen Identity's script (FormToggles.cpp).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901212, 901222, 901225);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901212, 'spell_retail_racials_form_toggle'),
(901222, 'spell_retail_racials_form_toggle'),
(901225, 'spell_retail_racials_visage_regeneration');

-- Section 2: Glide (Dracthyr.cpp).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901226, 901227);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901226, 'spell_retail_racials_glide'),
(901227, 'spell_retail_racials_glide_aura');

-- The old Drakonid placeholder passives (900200-900203) are gone from Spell.dbc.
DELETE FROM `playercreateinfo_spell_custom` WHERE `Spell` BETWEEN 900200 AND 900203;

-- Section 3: Soar, Surge Forward and Skyward Ascent (Dracthyr.cpp).
DELETE FROM `spell_script_names` WHERE `spell_id` IN (901228, 901229, 901230, 901231, 901232, 901233);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901228, 'spell_retail_racials_soar'),
(901229, 'spell_retail_racials_soar_launch'),
(901230, 'spell_retail_racials_soar_boost'),
(901231, 'spell_retail_racials_soar_boost_aura'),
(901232, 'spell_retail_racials_soar_boost'),
(901233, 'spell_retail_racials_soar_boost_aura');

-- Soar's burst (901237) times itself as Surge Forward's and Skyward Ascent's auras do.
DELETE FROM `spell_script_names` WHERE `spell_id` = 901237;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (901237, 'spell_retail_racials_soar_boost_aura');

-- Section 4: Take Wing, the Dracthyr's flying self-mount (Dracthyr.cpp).
DELETE FROM `spell_script_names` WHERE `spell_id` = 901238;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(901238, 'spell_retail_racials_take_wing'),
(901238, 'spell_retail_racials_take_wing_aura');

-- Take Wing's takeoff aura (901239) is gone: the hover follows the cast's takeoff directly.
DELETE FROM `spell_script_names` WHERE `spell_id` = 901239;

-- Section 5: Discerning Eye (Dracthyr.cpp; needs the FlashWOW core's gathering node sight range).
DELETE FROM `spell_script_names` WHERE `spell_id` = 901240;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (901240, 'spell_retail_racials_discerning_eye');
