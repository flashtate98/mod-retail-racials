# mod-retail-racials

FlashWOW's retail racials, on the server side. Each race's retail racials are translated to 3.3.5 as best as
possible: where retail relies on a system Wrath doesn't have, the racial uses the closest thing Wrath does have,
and the notes say so. Some abilities are planned to be expanded later (more tricks, more destinations, their own
zones); each race's **Planned** line lists them.

**Active** racials are spells you cast; **passive** ones are always on. Helper spells (buff stages, hidden markers,
the pieces a script casts) are listed under each race's extras rather than in its table.

## Installing

1. Put this folder in the server's `modules` folder and rebuild. The folder must be named `mod-retail-racials`:
   the core derives the loader's function name from it.
2. Run each race's file in `data/sql/db-world` on the world database, and each file in `data/sql/db-characters` on
   the characters database.
3. Put the racial DBCs (Spell, SkillLine, SkillLineAbility, SkillRaceClassInfo and any race-specific ones) in both
   the client patch and the server's `dbc` folder. SpellVisual, SpellVisualKit and SpellVisualEffectName rows are
   client only.

The module builds against the FlashWOW core (it uses the core's SpellHistory and its extra hooks); see
[Core and client changes](#core-and-client-changes).

## Races

### Mag'har Orc (race 23, skill line 789)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901000 | Ancestral Call | Active | For 15 sec, raises one of your two strongest ratings (critical strike, haste, armor penetration or defense); grows with level. |
| 901004 | Savage Blood | Passive | Poison, Disease and Curse effects on you last shorter. |
| 901005 | Open Skies | Passive | Mounted speed increased. |
| 901006 | Sympathetic Vigor | Passive | Your pet's health increased. |

- **Extras:** the four clan buffs 901001–901003 and 901008; 901007 the pet's Sympathetic Vigor aura. Ancestral
  Call's cast and clan-spirit effects are visuals 991112–991116.
- **Planned:** the clan-spirit visuals show fully once Morfy's particle work lands.

### Kul Tiran (race 27, skill line 790)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901010 | Haymaker | Active | Wind up and strike for Physical damage based on attack power, stunning and knocking the target back. |
| 901011 | Brush It Off | Passive | Damage and healing done increased; part of the damage you take is healed back over 4 sec. |
| 901013 | Child of the Sea | Passive | Hold your breath longer and swim faster. |
| 901014 | Rime of the Ancient Mariner | Passive | Frost and Nature damage taken reduced. |
| 901015 | Jack of All Trades | Passive | Skill in all professions increased. |

- **Extras:** 901012 Brush It Off's heal; 901016–901018 hidden spells for Jack of All Trades' remaining professions
  (linked in `spell_linked_spell`).

### Highmountain Tauren (race 24, skill line 791)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901020 | Bull Rush | Active | Charge forward for 1 sec, knocking down enemies in your path for 1.5 sec. |
| 901023 | Rugged Tenacity | Passive | Each attack's damage reduced by a small amount, more with higher health. |
| 901024 | Mountaineer | Passive | Damage and healing done increased. |
| 901025 | Pride of Ironhorn | Passive | Mining skill increased, and you mine 25% faster. |
| 901026 | Waste Not, Want Not | Passive | Chance to loot extra meat and fish. |

- **Extras:** 901021 Bull Rush's charge, 901022 its knockdown; 901027 Pride of Ironhorn's mining speed (`CastSpeed.cpp`).

### Nightborne (race 14, skill line 792)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901030 | Arcane Pulse | Active | Arcane damage to nearby enemies, slowing them. |
| 901031 | Cantrips | Active | Conjures an Eldritch Grimoire that gives mail access. |
| 901032 | Ancient History | Passive | Inscription skill increased. |
| 901033 | Magical Affinity | Passive | Magical damage dealt increased. |
| 901034 | Arcane Resistance | Passive | Arcane damage taken reduced. |

- **Extras:** the Eldritch Grimoire is gameobject 901031 (display 9625). Spell data and SQL only.

### Lightforged Draenei (race 19, skill line 793)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901040 | Holy Providence | Passive | Holy damage taken reduced, healing done increased. |
| 901041 | Light's Reckoning | Passive | On death, erupt with Light: Holy damage to enemies within 8 yards and heals allies. |
| 901044 | Light's Judgment | Active | A Holy strike lands on the target area after 3 sec. |
| 901046 | Forge of Light | Active | Summons a forge and anvil for Blacksmithing (and smelting), with +5 Blacksmithing while it stands. |
| 901048 | Demonbane | Passive | Experience from killing Demons increased. |

- **Extras:** 901042–901043 Light's Reckoning's damage and heal; 901045 and 901049 Light's Judgment's strike;
  901047 Forge of Light's skill bonus. The anvil is gameobject 901046 (display 9626), with an unseen forge,
  gameobject 901047.

### Pandaren (races 15 and 17, skill line 795)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901050 | Quaking Palm | Active | Incapacitates the target; damage breaks it. |
| 901051 | Bouncy | Passive | Falling damage reduced. |
| 901052 | Epicurean | Passive | Well Fed bonuses doubled. |
| 901053 | Inner Peace | Passive | Rested experience lasts twice as long. |
| 900100 | Gourmand | Passive | Cooking skill increased. |

- **Extras:** Bouncy, Epicurean and Inner Peace are markers the scripts look for.

### The original ten races (their own racial skill lines)

| Spell | Race | Name | Type | Effect |
| --- | --- | --- | --- | --- |
| 901060 | Human | No Place Like Home | Passive | Hearthstone cooldown 5 min shorter, with an extra charge. |
| 901061 | Dwarf | Might of the Mountain | Passive | Critical strikes deal more damage and healing. |
| 901062 | Tauren | Brawn | Passive | Critical strikes deal more damage and healing. |
| 901063 | Night Elf | Touch of Elune | Passive | 1% haste at night, 1% critical strike during the day (server time). |
| 901066 | Gnome | Nimble Fingers | Passive | Haste increased. |
| 901067 | Forsaken | Touch of the Grave | Passive | Attacks and damaging spells can drain the target, healing you for the damage. |
| 901069 | Blood Elf | Arcane Acuity | Passive | Critical strike chance increased. |

- **Extras:** 901064–901065 Touch of Elune's night and day auras; 901068 Touch of the Grave's drain. No Place Like
  Home's script sits on the Hearthstone (8690).

### Void Elf (race 12, skill line 796)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901070 | Spatial Rift | Active | Tear a rift in space; use it again to teleport through. |
| 901073 | Entropic Embrace | Passive | Abilities can empower you with the Void: 5% more damage and healing for 12 sec. |
| 901075 | Preternatural Calm | Passive | Spell casts aren't delayed by damage. |
| 901076 | Chill of Night | Passive | Shadow damage taken reduced. |
| 901077 | Ethereal Connection | Passive | Transmogrification costs 50% less. |

- **Extras:** 901071–901072 Spatial Rift's rift and teleport; 901074 Entropic Embrace's buff. Ethereal Connection is
  a marker the server's transmog system reads.

### Dark Iron Dwarf (race 28, skill line 797)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901080 | Mole Machine | Active | Outdoors, tunnel to a mole machine you have unlocked. |
| 901081 | Fireblood | Active | Removes harmful effects and raises your primary stat, more for each effect removed. |
| 901085 | Mass Production | Passive | Blacksmithing skill and speed increased. |
| 901086 | Forged in Flames | Passive | Physical damage taken reduced. |
| 901087 | Dungeon Delver | Passive | Move faster while indoors. |

- **Extras:** 901082–901084 Fireblood's pieces; 901088 Dungeon Delver's speed; 901089 Mass Production's speed (`CastSpeed.cpp`). The
  summoned and arrival machine is gameobject 901080 (display 9628). Destinations are dormant machines,
  gameobject 901081 (display 9627), placed with `.gobject add 901081`; a Dark Iron unlocks one by clicking it, and
  unlocks are saved per character (characters database).
- **Planned:** more dormant machines as destinations, likely as new zones are added.

### Goblin (race 9, skill line 798)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901090 | Pack Hobgoblin | Active | Calls Gobber for bank access, 1 min. |
| 901091 | Rocket Barrage | Active | Belt rockets deal Fire damage from spell power and attack power. |
| 901092 | Rocket Jump | Active | Your rocket belt launches you forward. |
| 901093 | Time is Money | Passive | Haste increased by 1%. |
| 901094 | Better Living Through Chemistry | Passive | Alchemy skill increased. |
| 901095 | Best Deals Anywhere | Passive | Always the best vendor discount, whatever your reputation. |

- **Extras:** Gobber is creature 901090.

### Haranir (race 29, skill line 799)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901100 | Lash Out | Passive | Critical strike damage and healing increased by 1%. |
| 901101 | One With Nature | Passive | Herbalism skill increased, with a 10% chance of an extra herb. |
| 901102 | Subterranean Predator | Passive | More experience from and more damage to Beasts and Elementals (Wrath has no Aberrations). |
| 901103 | Thorn Bloom | Active | Thorns damage up to 8 enemies and heal up to 8 allies in the target area. |

- **Extras:** 901104 Thorn Bloom's damage, 901105 its heal.
- **Planned:** Rootwalking, once Harandar exists.

### Mechagnome (race 31, skill line 801)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901110 | Combat Analysis | Passive | In combat, your primary stat grows every 5 sec, up to 10 stacks; decays out of combat. |
| 901114 | Emergency Failsafe | Passive | Below 20% health, heal 15% of maximum health; once every 2.5 min. |
| 901116 | Skeleton Pinkie | Active | Pick locks on chests and doors, up to 5 skill per level. |
| 901117 | Mastercraft | Passive | You count as an anvil, cooking fire and forge, and carry every profession tool. |
| 901118 | Hyper Organic Light Originator | Active | Summons Organic Light duplicates to distract foes for 15 sec. |

- **Extras:** 901111–901113 Combat Analysis's stacks; 901115 Emergency Failsafe's heal; 901119–901120 the summons,
  901121 the duplicates' look; Organic Light is creature 901110. Mastercraft needs the core and client changes.

### Earthen (race 30, skill line 802)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901130 | Titan-Wrought Frame | Passive | Base armor from items increased by 10%. |
| 901131 | Wide-Eyed Wonder | Passive | Triple exploration experience. |
| 901132 | Hyper Productive | Passive | 25% chance of an extra gem when mining or prospecting. |
| 901133 | Azerite Surge | Active | Charge and release: stage I burns enemies in front, II also heals allies, III also hits the healthiest enemy again. |
| 901137 | Quiet Contemplation | Active | Seated, restore all health and mana over 20 sec. |
| 901138 | Ingest Minerals | Active | Earthen can't eat or drink: eat a gem for a Well Fed picked by its color (cut gems give twice as much). |

- **Extras:** 901134–901136 Azerite Surge's stages; 901139 Ingesting; the Well Feds 900210–900217 (uncut) and
  900220–900227 (cut). Retail's empowered spell is a 3.3.5 channel here: SpellDuration 9013 (the charge) and 9014
  (Quiet Contemplation) are server-side rows, and the cast bar's stage marks are the client interface file
  `EmpowerStages.lua`.

### Naga (race 25, skill line 803)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 900170 | Amphibious | Passive | Breathe underwater. |
| 900171 | Serpent's Grace | Passive | Swim speed increased. |
| 900172 | Tidal Resilience | Passive | Less likely to be hit by Nature and Frost spells. |
| 900173 | Spawn of N'Zoth | Passive | Shadow damage taken down 1%, Shadow damage dealt up 1%. |
| 901140 | Tidal Whirl | Active | Knocks back nearby enemies, interrupts them and Drenches them (30% slower movement and casting). |

- **Extras:** 901141 Drenched, 901142 the wave. SpellDurations 9015 and 9016 are server-side rows. Spell data and
  SQL only.

### Broken (race 26, skill line 805)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 900190 | Hardened Survivor | Passive | Stamina increased. |
| 900191 | Fel-Scarred | Passive | Fear and Horror effects 15% shorter. |
| 900192 | Remnant of the Naaru | Passive | Healing received increased. |
| 901150 | Spirit of Nobundo | Active | Heal 24% of maximum health over 6 sec, nearby allies a third as much; all gain Elemental Ward. |

- **Extras:** 901152 the pulse, 901153 Elemental Ward. SpellDuration 9017 is a server-side row.

### Eredar (race 22, skill line 806)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 900180 | Fel Affinity | Passive | Less likely to be hit by Fire and Shadow spells. |
| 900181 | Demonic Insight | Passive | Damage against Demons increased. |
| 900182 | Arcane Acumen | Passive | Intellect increased. |
| 901160 | Fel Spike | Active | A fel spike erupts at the target spot, damaging, launching and bleeding enemies within 5 yards. |

- **Extras:** 901161 the eruption, 901162 the bleed. The spike is creature 901160 (display 60244), animated through
  Emotes.dbc rows 9160–9164.

### Vulpera (race 13, skill line 807)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 900160 | Fire Resistance | Passive | Less likely to be hit by Fire spells. |
| 901170 | Bag of Tricks | Active | Throw your chosen trick: damage and a snare on an enemy, or a heal and a speed boost on an ally. |
| 901176 | Rummage Your Bag | Active | Opens your bag to pick which tricks are on. |
| 901177 | Nose For Trouble | Passive | The first hit from an enemy is reduced by 5% of your maximum health. |
| 901190 | Make Camp | Active | Pitch a camp (tent, campfire and pack) outdoors. |
| 901192 | Return to Camp | Active | Ride a caravan cart back to your camp. |
| 901194 | Alpaca Saddlebags | Passive | 8 extra backpack slots (24 in all). |

- **Extras:**
  - Tricks: 901171 Corrosive Vial and 901172 Healing Vial (everyone starts with them; 901173–901174 mark them off).
    Dungeon tricks 901178 Flames of Fury, 901179 Sinister Shadows and 901180 Holy Relic, learned from items
    901178–901180 via 901187–901189 (known 901184–901186, on 901181–901183). The bag is creature 901170
    (display 60245, npc_text 901170–901172 and 901180–901181).
  - Camp: 901191 Camping, 901193 Camp Dust; campfire, pack and tent are gameobjects 901190–901192
    (GameObjectDisplayInfo 9629–9631, npc_text 901185); the dust helper is creature 901194; the camp is saved in the
    characters table `retail_racials_camp`.
  - The ride: caravan cart creature 901195 (display 60249, Vehicle 775, VehicleSeat 7771) and the client interface
    file `ScreenFade.lua` for the fade.
  - Saddlebags are inventory slots 150–157, which need the core and client changes (and `ContainerFrame.lua`).
  - No longer gets the Tauren racials (skill line 124).
- **Planned:** more tricks (utilities, pranks, buffs, toys, rare ones) and a flavor for each; keep the camera zoom
  during the cart ride; the Caravaneer's pack as the canopy of a Caravan Hyena mount.

### Zandalari Troll (race 18, skill line 808)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901200 | Regeneratin' | Active | Channel to heal 50% of maximum health over 6 sec; direct damage breaks it, damage over time doesn't. |
| 901201 | City of Gold | Passive | 2% more gold from creatures (in a group, 2% of your share). |
| 901202 | Pterrordax Swoop | Active | While falling, a pterrordax catches you and glides you to the ground; steer it as you would on foot. |

- **Extras:** 901203 the glide, 901204 Forward Thrust, 901205 Landing (keeps the slow fall if the glide is knocked
  off). The pterrordax is creature 901200 (display 60250). The steering and its glide animation are the client's.
  No longer gets the Troll racials (skill line 733).
- **Planned:** Embrace of the Loa, once Zandalar exists.

### Worgen (race 16, skill line 809)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 900120 | Viciousness | Passive | Critical strike chance increased by 1%. |
| 900121 | Aberration | Passive | Shadow and Nature damage taken reduced by 1%. |
| 900122 | Flayer | Passive | Skinning skill increased, and you skin 25% faster. |
| 901210 | Darkflight | Active | Movement speed increased by an additional 40% for 10 sec; takes wolf form. |
| 901211 | Running Wild | Active | Drop to all fours and run like a mount. Learned at 40; needs Apprentice Riding (60% faster), 100% with Journeyman Riding. |
| 901212 | Calm the Wolf | Active | Toggle: while on, you take human form as you leave combat. |
| 68996 | Two Forms | Active | Switch between wolf and human form. |

- **Extras:** 901213 Calm the Wolf's aura (`FormToggles.cpp`); 901214 Flayer's skinning speed (`CastSpeed.cpp`). Running Wild mounts the
  Worgen on their own display: the client draws no mount and plays the all-fours animations (618 and up), and its
  visual is SpellVisual 991155. Darkflight's is Sprint's (991156) with the trail moved to the back, as on Retail. Two Forms, and the return to wolf form for Darkflight and Running Wild, are
  mod-retail-customization's (`TwoForms.ToggleSpell`, `TwoForms.NativeFormSpells`).
  No longer gets the Human racials (skill line 754).
- **Planned:** Running Wild's flight and swim speed once there's a way to scale them.

### Dracthyr (races 20 and 21, skill line 810)

| Spell | Name | Type | Effect |
| --- | --- | --- | --- |
| 901220 | Wing Buffet | Active | Knocks away enemies in a 15-yard cone in front and slows them 70% for 4 sec. |
| 901221 | Tail Swipe | Active | Knocks enemies within 8 yards into the air and slows them 70% for 4 sec. |
| 901222 | Chosen Identity | Active | Toggle: while on, Visage is your home form: you take it after a Wing Buffet or Tail Swipe, on landing from a glide, and as you leave combat, in or out of a fight (Dracthyr change form freely in combat). |
| 901223 | Awakened | Passive | Damage and healing done increased by 1% (Retail's 1% mastery). |
| 901225 | Visage | Passive | While in your Visage, your party within 40 yards heals 2% of maximum health every 2 sec out of combat. |
| 901226 | Glide | Active | Jump while falling: glide forward, steering as you go, until you land. Takes the dragon form. |
| 901228 | Soar | Active | 1.5 sec cast, outdoors, out of combat, not in cities: launch about 40 yards up, then glide. 2 min 45 sec cooldown, 1 min 45 sec on a continent whose Explore achievement you have. |
| 901230 | Surge Forward | Active | While gliding from Soar: a 2.4 sec burst at double glide speed. 2 charges per Soar. |
| 901232 | Skyward Ascent | Active | While gliding from Soar: climb about 20 yards. 1 charge per Soar. |
| 901238 | Take Wing | Active | Your own flying mount, Outland and Northrend only (Expert Riding; Cold Weather Flying in Northrend): 150% flight, 280% with Artisan Riding. Takes off as it's cast (1 sec). Takes the dragon form. |
| 901240 | Discerning Eye | Passive | Herbs and mineral veins are seen from 200 yards, double the usual range (needs the FlashWOW core). |
| 372014 | Visage | Active | Switch between the dragon and the Visage (mod-retail-customization). |

- **Extras:** 901224 Chosen Identity's aura (`FormToggles.cpp`, shared with Calm the Wolf); 901227 Glide's aura (slow
  fall, ends on landing; launched by Pterrordax Swoop's Forward Thrust, 901204). The FlashWOW client casts Glide for the
  jump key while falling, steers it and plays the dragon's glide (1694). Landing with Chosen Identity on
  brings the Visage back. Soar's extras: 901229 the launch, 901231 and 901233 Surge Forward's and Skyward Ascent's
  auras, 901234 and 901235 their charges (shown on the buff), 901236 Soaring (the glide after a Soar) and 901237 the
  launch's burst; the client plays Retail's animations for each (1594
  cast, 1712 and 1486 launch, 1680 surge, 1702 and 1726 ascent, 1722 the glide after a Soar) and doubles the glide's speed during a surge. Spell IDs 900200-900203 (the old Drakonid placeholders) are removed. The casts play the model's
  own animations (Wing Buffet 1614, Tail Swipe 1616: SpellVisual 991157 and 991158). No longer gets the Dwarf (race 20)
  or Orc (race 21) racials.
- **Done.** (Take Wing's landing plays the hover; Retail's LandStart and LandFinish weren't needed.) Skipped: Aerial Halt and Empowered Soaring (dragonriding) and Battle Visage (Evoker).

Across all races, playerbots should learn to use these racials.

## Reference

### ID ranges

| What | Range |
| --- | --- |
| Spells | 901000 and up, about ten per race (Vulpera and Zandalari use more); some races keep earlier passives in 900100–900230 |
| Racial skill lines | 789–810, one per race; the original ten races use their own lines |
| Creatures and gameobjects | the same 901xxx numbers as the race's spells |
| Creature displays | 60244 and up |
| Spell visuals (client only) | SpellVisual, SpellVisualKit and SpellVisualEffectName 991xxx |
| Server-only SpellDuration rows | 9013 and up |

### How a race is added

1. A racial skill line: SkillLine, SkillRaceClassInfo and SkillLineAbility rows (in the client patch and the server's
   `dbc` folder).
2. Its spells in Spell.dbc (client and server).
3. A `playercreateinfo_skills` row. The core grants default skills at every login, so existing characters and bots
   get the racials on their next login.
4. Take the race's bit off the racial skill line of the race it borrowed from until then.
5. A `src/<Race>.cpp` only for racials that need a script, with its `AddSC_racials_<race>()` called from
   `src/mod_retail_racials_loader.cpp`, and a `data/sql/db-world/<race>.sql` (plus `db-characters` if something is
   saved per character).

### Core and client changes

Most racials are spell data plus this module. These need more:

| Race | Racial | Core (FlashWOW branch) | Client (xlclient) |
| --- | --- | --- | --- |
| All | — | SpellHistory, which the module builds against | — |
| Mechagnome | Mastercraft | CanIgnoreSpellFocus and CanIgnoreTotem hooks | Skips the tool checks (Mastercraft.h) |
| Earthen | Azerite Surge | — | `EmpowerStages.lua` |
| Vulpera | Alpaca Saddlebags | Inventory slots 150–157 and their update fields | Matching layout, the WarcraftXL SDK's `update_fields.def`, `ContainerFrame.lua` |
| Vulpera | Return to Camp | — | `ScreenFade.lua` |
| Zandalari | Pterrordax Swoop | — | Glide steering and animation (Unit_C.cpp, MovementShared.cpp) |
| Worgen | Two Forms, Darkflight, Running Wild | Two Forms (`acore_two_forms.patch`, with mod-retail-customization) | The two forms, and Running Wild's self-mount |
