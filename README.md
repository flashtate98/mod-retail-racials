# mod-retail-racials

The server side of FlashWOW's retail-style racials. Translated to 3.3.5.

Most racials are spell data only: the spells in Spell.dbc, a racial skill line per race in SkillLine.dbc, and its
SkillLineAbility and SkillRaceClassInfo rows (the same DBCs go in the client's patch and the server's dbc folder).
A `playercreateinfo_skills` row gives each race its skill line; the core grants default skills at every login, so
existing characters and bots pick up new racials on their next login. This module holds the scripts for the racials
that data alone can't express: one `.cpp` per race in `src/` (only for races that need a script), each with its own
`AddSC_racials_<race>()` called from `src/mod_retail_racials_loader.cpp`, and one SQL file per race in
`data/sql/db-world` (plus `data/sql/db-characters` for a race that keeps something per character).

## Spell IDs

Racials use 901000 and up, ten IDs per race.

| Race | Skill line | Spells |
| --- | --- | --- |
| Mag'har Orc (23) | 789 | 901000 Ancestral Call, 901001–901003 and 901008 its buffs, 901004 Savage Blood, 901005 Open Skies, 901006–901007 Sympathetic Vigor |
| Kul Tiran (27) | 790 | 901010 Haymaker, 901011–901012 Brush It Off, 901013 Child of the Sea, 901014 Rime of the Ancient Mariner, 901015–901018 Jack of All Trades |
| Highmountain Tauren (24) | 791 | 901020–901022 Bull Rush, 901023 Rugged Tenacity, 901024 Mountaineer, 901025 Pride of Ironhorn, 901026 Waste Not, Want Not |
| Nightborne (14) | 792 | 901030 Arcane Pulse, 901031 Cantrips (Eldritch Grimoire: gameobject 901031, display 9625), 901032 Ancient History, 901033 Magical Affinity, 901034 Arcane Resistance |
| Lightforged Draenei (19) | 793 | 901040 Holy Providence, 901041–901043 Light's Reckoning, 901044–901045 and 901049 Light's Judgment, 901046–901047 Forge of Light (anvil: gameobject 901046, display 9626; unseen forge: gameobject 901047), 901048 Demonbane |
| Pandaren (15, 17) | 795 | 901050 Quaking Palm, 901051 Bouncy, 901052 Epicurean, 901053 Inner Peace, 900100 Gourmand |
| The original ten races | their own racial lines | 901060 No Place Like Home (Human), 901061 Might of the Mountain (Dwarf), 901062 Brawn (Tauren), 901063–901065 Touch of Elune (Night Elf), 901066 Nimble Fingers (Gnome), 901067–901068 Touch of the Grave (Forsaken), 901069 Arcane Acuity (Blood Elf) |
| Void Elf (12) | 796 | 901070–901072 Spatial Rift, 901073–901074 Entropic Embrace, 901075 Preternatural Calm, 901076 Chill of Night, 901077 Ethereal Connection |
| Dark Iron Dwarf (28) | 797 | 901080 Mole Machine (summoned and arrival machine: gameobject 901080, display 9628; dormant machines to unlock: gameobject 901081, display 9627, placed with `.gobject add 901081`), 901081–901084 Fireblood, 901085 and 901089 Mass Production, 901086 Forged in Flames, 901087–901088 Dungeon Delver |
| Goblin (9) | 798 | 901090 Pack Hobgoblin (Gobber: creature 901090), 901091 Rocket Barrage, 901092 Rocket Jump, 901093 Time is Money, 901094 Better Living Through Chemistry, 901095 Best Deals Anywhere |
| Haranir (29) | 799 | 901100 Lash Out, 901101 One With Nature, 901102 Subterranean Predator, 901103 Thorn Bloom (901104 its damage, 901105 its heal) |
| Mechagnome (31) | 801 | 901110 Combat Analysis (901111-901113 its stacks), 901114 Emergency Failsafe (901115 its heal), 901116 Skeleton Pinkie, 901117 Mastercraft (needs the FlashWOW core's spell focus and tool hooks, and the xlclient change), 901118 Hyper Organic Light Originator (901119/901120 its summons, 901121 the duplicates' look; creature 901110 Organic Light) |
| Earthen (30) | 802 | 901130 Titan-Wrought Frame, 901131 Wide-Eyed Wonder, 901132 Hyper Productive, 901133 Azerite Surge (901134-901136 its stages; the charge lasts SpellDuration 9013, a server row; the cast bar stage marks are the client interface file EmpowerStages.lua), 901137 Quiet Contemplation (SpellDuration 9014, also a server row), 901138 Ingest Minerals (901139 eating; its Well Feds 900210-900217 uncut, 900220-900227 cut) |
| Naga (25) | 803 | The user's 900170 Amphibious, 900171 Serpent's Grace and 900172 Tidal Resilience; 900173 Spawn of N'Zoth, 901140 Tidal Whirl (901141 Drenched, 901142 its wave; SpellDurations 9015 and 9016 are server rows). Spell data and SQL only |
| Broken (26) | 805 | The user's 900190 Hardened Survivor, 900191 Fel-Scarred and 900192 Remnant of the Naaru; 901150 Spirit of Nobundo (901152 its pulse, 901153 Elemental Ward; SpellDuration 9017 is a server row) |
| Eredar (22) | 806 | The user's 900180 Fel Affinity, 900181 Demonic Insight and 900182 Arcane Acumen; 901160 Fel Spike (901161 its hit, 901162 its bleed; creature 901160, display 60244 and Emotes 9160-9164 for the spike) |
| Vulpera (13) | 807 | The user's 900160 Fire Resistance; 901170 Bag of Tricks (901171 Corrosive Vial, 901172 Healing Vial; 901173 and 901174 mark the starting tricks turned off), 901176 Rummage Your Bag (creature 901170, display 60245, npc_text 901170-901172, 901180-901181), 901177 Nose For Trouble. Dungeon tricks: 901178 Flames of Fury, 901179 Sinister Shadows, 901180 Holy Relic (markers 901181-901183, known 901184-901186, learned from items 901178-901180 via 901187-901189). 901190 Make Camp, 901191 Camping, 901192 Return to Camp, 901193 Camp Dust (campfire, pack and tent gameobjects 901190-901192, GameObjectDisplayInfo 9629-9631, npc_text 901185; characters table retail_racials_camp; dust helper creature 901194; the ride in: caravan cart creature 901195, display 60249, Vehicle 775, VehicleSeat 7771; client ScreenFade.lua for the fade to black and hidden UI). 901194 Alpaca Saddlebags, the spellbook entry for the 8 extra backpack slots (inventory slots 150-157, which are the FlashWOW core's and the xlclient's). No longer gets the Tauren racials (skill line 124) |
| Zandalari Troll (18) | 808 | 901200 Regeneratin', 901201 City of Gold, 901202 Pterrordax Swoop (901203 its glide, 901204 Forward Thrust, 901205 Landing; creature 901200, display 60250; the steering and the glide animation are the xlclient's). Embrace of the Loa waits for Zandalar. No longer gets the Troll racials (skill line 733) |

## Installing

1. Put this folder in the server's `modules` folder and rebuild.
2. Run each race's file in `data/sql/db-world` on the world database, and each file in `data/sql/db-characters` on the
   characters database.

The folder must be named `mod-retail-racials`: the core derives the loader's function name from it.
