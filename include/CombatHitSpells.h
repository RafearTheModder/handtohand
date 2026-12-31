#pragma once

// Makes "Apply Combat Hit Spell" perk entries work with truly empty hands.
//
// The engine skips every combat hit spell when the attacking hand has no weapon entry
// (Actor::ApplyAllCombatSpellsFromAttack returns immediately on a null InventoryEntryData).
// Heavy Blows, Spell Strike, Fists of Fury and Knockdown all rely on that entry point.
// Older Hand to Hand versions worked around it by equipping an invisible fist from Papyrus, which
// breaks VR mods that expect empty hands. On SE/AE the job is done by Perk Entry Point Extender's
// ApplyAttackSpellsHook. This is the same hook, for VR only.
namespace CombatHitSpells
{
    struct ApplyAttackSpells
    {
        static void thunk(RE::Actor* a_attacker, RE::InventoryEntryData* a_weapon, bool a_isLeft, RE::Actor* a_target)
        {
            func(a_attacker, a_weapon ? a_weapon : GetUnarmedEntry(), a_isLeft, a_target);
        }

        // Never equipped or added to an inventory; it only tells the perk conditions which weapon hit.
        // Intentionally never freed. Stays null (vanilla behavior) if the form is missing.
        static RE::InventoryEntryData* GetUnarmedEntry()
        {
            static RE::InventoryEntryData* const entry = []() -> RE::InventoryEntryData* {
                const auto unarmed = RE::TESForm::LookupByID<RE::TESObjectWEAP>(0x1F4);
                return unarmed ? new RE::InventoryEntryData(unarmed, 1) : nullptr;
            }();
            return entry;
        }

        static inline REL::Relocation<decltype(thunk)> func;
    };

    inline void Install()
    {
        // Call to 37799 inside Character::HitTarget. PLANCK calls HitTarget directly, so its hits are covered too.
        const REL::Relocation<std::uintptr_t> target{ REL::RelocationID(37673, 38627), REL::VariantOffset(0x185, 0x194, 0x185) };

        if (*reinterpret_cast<const std::uint8_t*>(target.address()) != 0xE8) {
            logger::error("Unexpected code at the combat hit spell call. Unarmed on-hit perks will not work with empty hands");
            return;
        }

        SKSE::AllocTrampoline(14);
        ApplyAttackSpells::func = SKSE::GetTrampoline().write_call<5>(target.address(), ApplyAttackSpells::thunk);
        logger::info("Installed unarmed combat hit spell hook");
    }
}
