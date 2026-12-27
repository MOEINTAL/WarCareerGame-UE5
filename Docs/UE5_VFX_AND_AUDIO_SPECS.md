# Unreal Engine 5 — Part 2 Graphics, Niagara VFX & MetaSounds Production Spec

Use this production checklist inside Unreal Engine 5 to wire AAA visuals and audio into the C++ classes (`UWarWeaponComponent`, `AWarProjectile`, `AWarCareerGameMode`, `AInfantryCharacter`).

---

## 1. Niagara VFX Systems (`Content/VFX/`)

### `NS_VolumetricFireColumn` (Burning Wrecks & Oil Barrels)
- **Emitter 1 — Fire Core (Sprite Renderer, Additive)**
  - SubUV 8x8 animated flame flipbook, lifetime `0.6–1.0s`, upward velocity `180–280 cm/s`, curl noise strength `45`, warm emissive gradient (`#FFF4D2` → `#FF7A1A` → `#B82204`, emissive boost `14.0`).
- **Emitter 2 — Real Fire Light (Light Renderer)**
  - Radius `1800 cm`, Color `(1.0, 0.42, 0.10)`, Intensity driven by sine flicker (`18000` ± `35%`).
- **Emitter 3 — Wind-Driven Smoke Plume (Sprite Renderer, Translucent, Lit)**
  - Spawn rate `18/s`, lifetime `3.5–5.5s`, initial size `120 cm` → end size `520 cm`, wind force `(140, 60, 220) cm/s`, dark charcoal albedo `(0.08, 0.07, 0.06)`.
- **Emitter 4 — Floating Embers (GPU Sim, Additive)**
  - Spawn rate `65/s`, lifetime `1.8–3.2s`, drag `0.4`, curl noise `120`, bright orange sparks drifting across street.
- **Emitter 5 — Heat Distortion (Refraction Translucent)**
  - Normal-map scrolling ripple with Refraction `1.04` fading out by `Z + 260 cm`.

### `NS_Explosion_Heavy` (Assigned to `AWarProjectile::ExplosionNiagara` & `AWarCareerGameMode::ArtilleryExplosionNiagara`)
- **Burst 1 — Core Flash & Fireball**: 24 sprites, explosive radial velocity `600–1200 cm/s`, rapid drag `3.5`, Light Renderer flash (`220,000` decaying in `0.35s`).
- **Burst 2 — Shockwave Ring**: Mesh/Ribbon ring expanding from `50 cm` to `1100 cm` in `0.38s` with refraction + warm edge glow.
- **Burst 3 — Flying Debris Chunks**: Mesh Renderer (concrete rubble static mesh), gravity `-980`, physics collision bounce enabled (`Restitution = 0.3`).
- **Burst 4 — Persistent Blast Crater**: Handled automatically by `AWarProjectile::CraterDecalMaterial` (DBuffer Decal enabled in `DefaultEngine.ini`).

### `NS_MuzzleFlash` & `NS_TracerRound`
- Assign to `UWarWeaponComponent::MuzzleFlashNiagara` and `TracerBeamNiagara`.
- Muzzle flash includes a `0.05s` Light Renderer burst (`12,000` intensity) that dynamically illuminates nearby ruined walls via Lumen.

---

## 2. MetaSounds Audio Graph (`Content/Audio/`)

### `MS_Gunshot_Layered`
1. **Layer 1 (Close Mechanical Crack)**: High-passed punch wave (`0.08s`) with slight pitch randomization (`0.94–1.06`).
2. **Layer 2 (Low Body Thump)**: Sub-oscillator sweep (`160 Hz → 35 Hz`).
3. **Layer 3 (Distance Urban Echo)**: Delay (`85ms` + `190ms`) routed through a Distance-driven LowPass Filter (`18,000 Hz` at `0m` → `700 Hz` at `65m`).

### `MS_Shellshock_Mix` (Triggered from `AInfantryCharacter::OnShellshockTriggered`)
- On near explosion (`Intensity > 0.35`):
  1. Push a `SoundSubmixEffectFilterPreset` (LowPass at `340 Hz`) onto the Master Combat Submix and interpolate back to `18,000 Hz` over `3.2s`.
  2. Play a `3950 Hz` sine ear-ringing tone (`Gain = 0.12 * Intensity`) decaying exponentially over `3.0s`.
  3. Trigger `ClientStartCameraShake` + `PostProcess` Chromatic Aberration pulse (`3.5` → `0.0` in `0.25s`).

---

## 3. Weather / Time-of-Day Presets (Part 2)
Duplicate `Sun_DuskInferno` / `VolumetricFog_Smoke` values in a `DataTable` for:
- **Dusk (Default)**: Sun pitch `-24°`, warm orange `(1.0, 0.58, 0.28)`, Fog density `0.032`.
- **Night Raid**: Moon pitch `-48°`, cool blue `(0.35, 0.48, 0.78)`, fire lights boosted `1.5x`.
- **Ash Storm & Rain**: Overcast grey sky, Niagara GPU rain streaks + wet asphalt roughness `0.08` for Lumen reflections.
- **Scorched Noon**: Sun pitch `-68°`, bright dusty ochre `(1.0, 0.88, 0.72)`, high god-ray scattering.
