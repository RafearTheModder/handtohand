#include "Settings.h"
#include "Events.h"
#include "PickpocketReplace.h"
#include "MiscPatches.h"
#include "CombatHitSpells.h"
#include "FakeFistCheck.h"

#include <stddef.h>

void InitListener(SKSE::MessagingInterface::Message* a_msg) noexcept
{
    switch (a_msg->type)
    {
    case SKSE::MessagingInterface::kDataLoaded:
        Events::Register();
        FakeFistCheck::Run();
        break;
    case SKSE::MessagingInterface::kPostLoadGame:
        break;
    }
}

// CommonLib only compiles logger::init() when AE support is on, so a VR-only build has to open its own log.
static void InitializeLog()
{
#ifdef ENABLE_SKYRIM_AE
    logger::init();
#else
    auto path = logger::log_directory();
    if (!path) {
        return;
    }
    *path /= std::format("{}.log", SKSE::PluginDeclaration::GetSingleton()->GetName());

    auto log = std::make_shared<spdlog::logger>("global", std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true));
    log->set_level(spdlog::level::info);
    log->flush_on(spdlog::level::info);
    spdlog::set_default_logger(std::move(log));
    spdlog::set_pattern("[%T.%e] [%L] %v");
#endif
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    Init(skse);

    const auto plugin{ SKSE::PluginDeclaration::GetSingleton() };
    const auto name{ plugin->GetName() };
    const auto version{ plugin->GetVersion() };

    InitializeLog();
    logger::info("{} {} is loading...", name, version);

    auto messaging = SKSE::GetMessagingInterface();
    if (!messaging->RegisterListener(InitListener)) {
        return false;
    }

    Settings::LoadSettings();
    PickpocketReplace::Install();
    if (!MiscPatches::InstallUnarmedDamagePatch())
    {
        logger::info("Failed to install unarmed damage patch");
        return false;
    }
    else {
        logger::info("Unarmed damage patch installed");
    }

    // SE/AE get this from Perk Entry Point Extender, which has no VR build.
    if (REL::Module::IsVR()) {
        CombatHitSpells::Install();
    }

    logger::info("{} has finished loading.", name);

    return true;
}
