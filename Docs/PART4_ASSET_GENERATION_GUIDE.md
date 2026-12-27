# Part 4: Character, Vehicle & Weapon Asset Generation Guide

Prepend the **Master Style Line** to every prompt below so all characters, squadmates, enemies, vehicles, and weapons share one unified photorealistic AAA aesthetic.

## Master Style Line
> `photorealistic AAA game character, 3D, highly detailed skin and fabric, battle-worn, dirt, soot and sweat, dramatic orange firelight with smoke in the background, cinematic lighting, full body, neutral A-pose, front view, 8K textures, PBR materials`

For every generated asset, also request:
1. A **turnaround sheet** (front, side, back)
2. A **rigged skeleton** version (UE5 Manny/Quinn humanoid retargeting compatible)
3. **Three damage/dirt material instances** (`Clean`, `BattleWorn`, `Burning/Charred`)
4. A **matching 512×512 menu icon**

---

## Player Characters (`Content/Characters/Player/`)
1. **Infantry Soldier (Male & Female variants):** combat uniform with armor plates, helmet, gloves, knee pads, rifle sling, dust and scratches, tired but determined face.
2. **Anti-Aircraft Gunner:** heavy headset, ear protection, goggles pushed up on helmet, thick gloves, ammo belt over the shoulder, sweaty and focused.
3. **Artillery Gunner:** helmet, ear protection, rolled sleeves, leather gloves, artillery shell in arms, soot on face, chest radio.
4. **Fighter Pilot:** flight suit, G-suit, oxygen mask hanging, helmet with visor, gloves, harness straps, squadron shoulder patches.

## Squad & Support Characters (`Content/Characters/Squad/`)
5. **Squad Leader Sergeant (`SGT. VANCE`):** older, scarred, calm commanding expression, tactical radio handset.
6. **Medic (`DOC MILLER`):** red cross armband, heavy trauma backpack, medical pouches.
7. **Radio Operator:** large field radio backpack with whip antenna and handset.
8. **Spotter:** binoculars, ghillie hood, camouflage wrap.
9. **Wingman Pilot:** young and confident, flight helmet tucked under arm.
10. **Base Commander:** officer uniform, tactical map case, peaked cap.

## Enemy Characters (`Content/Characters/Enemy/`)
11. **Enemy Infantry (3 variants):** Rifleman, Heavy Gunner (armored rig + LMG), Officer (`COMMANDANT KRAUSS`, trench coat + visor cap).
12. **Enemy Pilot:** distinct dark flight helmet and opposing-faction aircraft markings.
13. **Enemy Sniper:** full-body urban/brush camouflage cloak.

## Vehicles & Weapons (`Content/Vehicles/` & `Content/Weapons/`)
14. **Anti-Aircraft Gun Emplacement:** twin barrel autocannon, sandbags, ammo crates, rotating gunner seat.
15. **Heavy Howitzer:** artillery cannon with camouflage netting and stacked shell racks.
16. **Mortar Team Set:** mortar tube, baseplate, bipod, ammo boxes.
17. **Fighter Jet:** detailed interactive cockpit + 3 damage states (`Clean`, `Damaged`, `Burning`).
18. **Enemy Bomber & Attack Helicopter**
19. **Ground Vehicles:** Tank, Armored Truck, Jeep, plus charred **Burning Wreck** static mesh variants.
20. **Infantry Weapon Set:** M41 Assault Rifle, MP-9 SMG, M870 Shotgun, MK-14 Marksman Rifle, M9 Pistol, Frag/Smoke Grenades, C4 Satchel, Shoulder-Fired Missile Launcher.
