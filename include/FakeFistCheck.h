#pragma once

// Adamant 5.x has its own Papyrus effect that equips the unarmed weapon (0x1F4) whenever both hands
// are empty. Hand to Hand 2.x no longer needs it, and in VR it breaks mods that expect empty hands.
// Only report it: removing effects from an ability that is active in a save is not safe.
namespace FakeFistCheck
{
    inline void Run()
    {
        if (!REL::Module::IsVR()) {
            return;
        }

        const auto dataHandler = RE::TESDataHandler::GetSingleton();
        const auto ability = dataHandler ? dataHandler->LookupForm<RE::SpellItem>(0xDF1F36, "Adamant.esp") : nullptr;
        if (!ability) {
            return;
        }

        for (const auto effect : ability->effects) {
            const auto base = effect ? effect->baseEffect : nullptr;
            if (base && (base->GetFormID() & 0xFFFFFF) == 0xA80F88) {
                logger::warn("This version of Adamant equips an invisible unarmed weapon when both hands are empty. "
                             "Mods that need empty hands (HIGGS add-ons, Immersive Smithing, etc.) may misbehave. Hand to Hand 2.x is made for a newer Adamant");
                return;
            }
        }
    }
}
