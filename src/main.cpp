#include "Distribute.h"
#include "ExclusiveGroups.h"
#include "Hooks.h"
#include "LookupConfigs.h"
#include "LookupForms.h"
#include "Settings.h"

namespace MessageHandler
{
	INI::LookupResult lookupResult{};

	void OnSKSEMessage(SKSEMessagingInterface::Message* a_message)
	{
		if (!a_message) {
			return;
		}
		switch (a_message->type) {
		case SKSEMessagingInterface::kMessage_PostLoad:
			{
				Settings::GetSingleton()->LoadSettings();
				lookupResult = INI::GetConfigs();
				if (lookupResult.shouldLookupForms) {
					Hooks::Install();
				}
			}
			break;
		case SKSEMessagingInterface::kMessage_PostPostLoad:
			{
				if (lookupResult.shouldLookupForms) {
					REX::INFO("{:*^50}", "MERGES");
					MergeMapperPluginAPI::GetMergeMapperInterface001();
					REX::INFO("INFO - MergeMapper not applicable on Skyrim LE");
				}
			}
			break;
		case SKSEMessagingInterface::kMessage_DataLoaded:
			{
				lookupResult.ShowOldFolderWarning();

				if (lookupResult.shouldLookupForms) {
					REX::FTimer timer;
					timer.Start();
					if (Forms::LookupForms()) {
						Forms::LogFormLookup();
						timer.Stop();
						REX::INFO("Form lookup took {}/{}", timer.GetDurationString_us(), timer.GetDurationString_ms());

						ExclusiveGroups::Manager::GetSingleton()->LookupExclusiveGroups();
						ExclusiveGroups::Manager::GetSingleton()->LogExclusiveGroupsLookup();

						RE::ClearFileCache();

						timer.Start();
						Distribute::AddKeywords();
						timer.Stop();

						REX::INFO("{:*^50}", "STATS");
						REX::INFO("Distribution took {}/{}", timer.GetDurationString_us(), timer.GetDurationString_ms());
					} else {
						REX::ERROR("No valid keywords found in configs. Distribution will be skipped.");
					}
				} else {
					REX::WARN("No configs or valid keyword entries found. Distribution will be skipped.");
				}

				buffered_logger::clear();

				SKSE::SendModCallbackEvent("KID_KeywordDistributionDone");

				if (lookupResult.shouldLogErrors) {
					const auto logDir = SKSE::log::log_directory();
					const auto error = logDir ?
					                       std::format("[KID] Errors found when reading configs. Check {}.log in {} for more info", Version::PROJECT, logDir->string()) :
					                       std::format("[KID] Errors found when reading configs. Check {}.log for more info", Version::PROJECT);
					REX::ERROR("{}", error);
					if (auto* console = RE::ConsoleLog::GetSingleton()) {
						console->Print("%s", error.c_str());
					}
				}
			}
			break;
		default:
			break;
		}
	}
}

extern "C" {

bool SKSEPlugin_Query(const SKSEInterface* a_skse, PluginInfo* a_info)
{
	a_info->infoVersion = PluginInfo::kInfoVersion;
	a_info->name = "Keyword Item Distributor";
	a_info->version = Version::MAJOR;

	if (!a_skse || a_skse->isEditor) {
		return false;
	}

	// Hard rule: Skyrim LE 1.9.32.0 packed runtimeVersion is 0x09200000
	if (a_skse->runtimeVersion != SKSE::RUNTIME_LE_1_9_32_0) {
		return false;
	}

	return true;
}

bool SKSEPlugin_Load(const SKSEInterface* a_skse)
{
	if (!SKSE::Init(a_skse, Version::PROJECT.data())) {
		return false;
	}

	REX::INFO("{} v{} loaded (Skyrim LE 1.9.32.0, runtime=0x{:08X})", Version::PROJECT, Version::NAME, a_skse->runtimeVersion);

	if (!SKSE::RegisterMessagingListener(MessageHandler::OnSKSEMessage)) {
		REX::CRITICAL("Failed to register SKSE messaging listener");
		return false;
	}

	return true;
}

}
