#pragma once

namespace PickpocketReplace
{
	inline static std::array<std::uint8_t, 1> SkillIndexReplace{ 0x0D };

	void static Install()
	{
        logger::info("Installing pickpocket replace hooks");
        static REL::Relocation<std::uintptr_t> hook_LockPick{ REL::RelocationID(51088, 51968), 0x4E };
        static REL::Relocation<std::uintptr_t> hook_LockPickBreak16{ REL::RelocationID(51093, 51975), 0x234 }; // 1.6
        static REL::Relocation<std::uintptr_t> hook_LockPickBreak{ REL::RelocationID(51093, 51975), 0x24B };   // 1.7

        static REL::Relocation<std::uintptr_t> hook_LockPickBreakVR{ REL::RelocationID(51093, 51975), 0x279 }; // VR

        static REL::Relocation<std::uintptr_t> hook_LockpickMenuSkillLevel{ REL::RelocationID(51084, 51963), 0x73 };
        static REL::Relocation<std::uintptr_t> hook_LockpickMenuXPProgress{ REL::RelocationID(51084, 51963), 0xCA };

        REL::safe_write<std::uint8_t>(hook_LockPick.address(), SkillIndexReplace);

        if (REL::Module::IsVR()) {
            REL::safe_write<std::uint8_t>(hook_LockPickBreakVR.address(), SkillIndexReplace);
        }
        else if (REL::Module::IsAtLeast(SKSE::RUNTIME_SSE_1_7_99)) {
            REL::safe_write<std::uint8_t>(hook_LockPickBreak.address(), SkillIndexReplace);
        }
        else {
            REL::safe_write<std::uint8_t>(hook_LockPickBreak16.address(), SkillIndexReplace);
        }

		REL::safe_write<std::uint8_t>(hook_LockpickMenuSkillLevel.address(), SkillIndexReplace);
		REL::safe_write<std::uint8_t>(hook_LockpickMenuXPProgress.address(), SkillIndexReplace);
        logger::info("Installed pickpocket replace hooks");

	}
}
