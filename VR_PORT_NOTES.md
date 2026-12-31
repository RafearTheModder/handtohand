# VR Port Notes

Branch `vr`: colinswrath/handtohand `b535798` (DLL 2.0.0, shipped with mod release 2.1.1) for Skyrim VR 1.4.15.
RafearTheModder's VR port (based on 1.5.8) was used only as a cross-check; its one address change is confirmed below.

## Build

Run `build_vr.bat`, or from a VS 2022 x64 prompt:

```
cmake --preset build-release-msvc-vr
cmake --build --preset release-msvc-vr
```

The SE/AE presets still build SE/AE only.

## Patch sites (checked against a Steamless-decrypted SkyrimVR.exe 1.4.15)

| Patch | SE ID | VR address | Check |
|-------|-------|------------|-------|
| Lockpick success XP | 51088 +0x4E | 0x1408C5AB0 | `mov edx, 0Eh` operand |
| Lockpick break XP | 51093 +0x279 (SE/AE 0x234, 1.7 0x24B) | 0x1408C6080 | `mov edx, 0Eh` operand |
| Lockpick menu skill level | 51084 +0x73 | 0x1408C4E40 | `mov edx, 0Eh` operand |
| Lockpick menu XP progress | 51084 +0xCA | 0x1408C4E40 | `lea edx, [rbx+0Eh]` displacement |
| Unarmed damage scaling | 25854 | 0x1403CDE00 (raw offset) | Whole function replaced: `(ActorValueOwner*, float*)`, reads AV 0x23. 64 bytes long, patch is 12 |
| Combat hit spells with empty hands (VR only) | 37673 +0x185 | 0x140631AF0 | `E8` to 37799 `Actor::ApplyAllCombatSpellsFromAttack` |

ID 25854 is not in any released VR Address Library checked (0.168, 0.328), hence the raw offset.

The XP event reads `HighProcessData::attackData`; VR keeps it at +0x258 like SE (0x140664670 writes it).
PLANCK fills it in before calling HitTarget, so its hits give XP.

## Dependencies that SE needs and VR does not

**Perk Entry Point Extender**: the ESP uses no PEPE perk data (no `GROUP__` perks, only vanilla
entry point functions). It needs one thing: 37799 starts with `test rdx, rdx / je exit`, so with empty hands no
"Apply Combat Hit Spell" perk ever runs (Heavy Blows, Spell Strike, Fists of Fury, Knockdown). PEPE hooks the call
and passes the unarmed weapon instead of null. `include/CombatHitSpells.h` does the same on VR.

**Comprehensive Attack Rate Patch**: only matters for Rapid Strikes, which adds 0.1 to WeaponSpeedMult (base 0, so
a naive reader sees 10% speed).
- The animation speed getters (41694/41695) pass a null weapon for empty hands, and 25851 then returns 1.0.
- The game's own VR melee code (41354) does read it, but caps the unarmed swing cooldown at 0.5 s.
- PLANCK uses its own swing cooldown and does not read weapon speed.

So without CARP, Rapid Strikes does nothing useful in VR, but it does not slow punches past the normal cap.
Most CARP hook sites do line up in VR; a port is possible but would need its Actor padding use checked.

**Multiple on-hit perks**: vanilla applies only one combat hit spell per hit. Use Poached Bugs VR with
`perkEntryMultipleSpellsApplication = true` (the VR counterpart of the Scrambled Bugs setting).

## The "requires weapons to be grabbed" / fake fist report

Cause: a Papyrus effect that equips the Unarmed weapon (0x1F4) whenever both hands are empty.
- Hand to Hand 1.5.8: `MAG_ControllerHandtoHandWeapon` used Adamant's `MAG_UnarmedController` script.
- Hand to Hand 2.1.1: no record attaches such a script. `MAG_UnarmedWeapon_Script` is still in the BSA, unused.
- **Adamant 5.9.2** does the same itself (`MAG_AdamantControllerAbility`, 06DF1F36, effect 06A80F88), and Hand to
  Hand 2.1.1 does not override it. The plugin logs a warning when it finds this effect.

**Adamant 6.0.9** removes both records, and no record uses the script any more. Every record and
script Hand to Hand 2.1.1 refers to exists in Adamant 6.0.9 + Mysticism 2.5.0. The plugins use header version 1.71, so VR needs
Skyrim VR ESL Support or similar. Patches made for Adamant 5 / Mysticism 2.4 / Hand to Hand 1.5 can carry old data over the new versions.

## Versions

Hand to Hand 2.1.1 refers to records that Adamant 5.9.2 + Mysticism 2.4.2 do not have: keywords 01ADA189, 01ADA194,
01ADA211, 01ADA213 and the script `MAG_PerkBerserker_Script` (Fists of Fury).

## In-game test checklist

1. `HandToHand.log` (My Games/Skyrim VR/SKSE): three "installed" lines, no errors, no Adamant warning.
2. Punch an enemy with nothing equipped: Hand to Hand XP rises. Lockpicking raises Security, not Hand to Hand.
3. Damage grows with skill: `player.setav lockpicking 100` adds 35 unarmed damage.
4. With Heavy Blows, empty-handed punches drain enemy Magicka and Stamina. Repeat with and without PLANCK.
5. `player.showinventory` / favorites: no Unarmed weapon gets equipped when hands are empty.
6. HIGGS: grab weapons and objects with empty hands; try Immersive Smithing and Fake Edge VR.

## Headless test (2026-12-30, SkyrimVR + OpenXR simulator, fresh character)

Bare-handed NPCs were used as attackers: they go through the same `Character::HitTarget` call as the player.

- Log: a VR-only build never wrote `HandToHand.log` (CommonLib compiles `logger::init()` only with AE support). Fixed in
  `src/main.cpp`; all hooks report as installed.
- Heavy Blows with nothing equipped drains Magicka on 11 of 11 hits; no drain in the control without the perk. Power attacks
  double it, as the perk defines.
- Spell Strike: 2.5-5 damage per hit without a flesh spell, up to 40 with one. Knockdown triggered alongside Heavy Blows. Fists of
  Fury triggered on a kill.
- Same punch: 5 damage at skill 0, 25 at skill 100.
- **Another fake fist source: Know Your Enemy 2.** `kye2_player_sneak_perk` (81A) grants `kye2_unarmed_fix_ab` (831), whose script
  equips 0x1F4 whenever both hands are empty. With the perk it is back within a second; with the perk removed, hands stay empty.
- Player punches through PLANCK, XP and HIGGS were not covered here; see the headset results below.

## Follow-up (2026-12-30, headset session + headless)

- Headset: PLANCK punches give Hand to Hand XP (none in Security); lockpicking and pickpocketing give Security XP; HIGGS grabs,
  Immersive Smithing and Twin Secrets work. No crashes.
- Unarmed damage is exactly 4 + 0.35 x skill (39 at skill 100) against an unmodified target.
- Know Your Enemy 2 does not need its fist: empty hands still count as Unarmed in its damage checks. Overriding
  `kye2_unarmed_fix_script.pex` with a do-nothing script keeps hands empty, on existing saves too.
