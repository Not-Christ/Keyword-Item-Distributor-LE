#include "LookupConfigs.h"
#include "ExclusiveGroups.h"
#include "Settings.h"
#include "Version.h"

namespace INI
{
	Data::Data(std::string& a_value, std::shared_ptr<const std::string> a_path) :
		path(std::move(a_path)),
		resolvedKeyword(nullptr)
	{
		const auto sections = STR::SPLIT(a_value, "|");
		const auto size = sections.size();

		std::string_view typeStr{};

		if (kType < size) {
			if (typeStr = sections[kType]; !typeStr.empty()) {
				type = DISTRIBUTION::GetType(typeStr);
			}
		}

		if (type == DISTRIBUTION::TYPE::kNone) {
			const auto keywordStr = kFormID < size ? std::string_view{ sections[kFormID] } : std::string_view{};
			if (typeStr.empty()) {
				REX::WARN("\t\t[{}] {} FAIL - missing type", *path, keywordStr);
			} else {
				REX::WARN("\t\t[{}] {} FAIL - invalid type ({})", *path, keywordStr, typeStr);
			}
			return;
		}

		if (kFormID < size) {
			rawForm = RawForm(sections[kFormID]);
		}

		if (kFilters < size) {
			if (const auto& filters = sections[kFilters]; distribution::is_valid_entry(filters)) {
				criteria.filters = ConfigFilterSet(sections[kFilters]);
			}
		}

		if (kTraits < size) {
			if (const auto& traits = sections[kTraits]; distribution::is_valid_entry(traits)) {
				criteria.traits = Traits::Create(type, traits);
			}
		}

		if (INI::kChance < size) {
			if (const auto& chanceStr = sections[kChance]; distribution::is_valid_entry(chanceStr)) {
				criteria.chance.value = STR::TO_NUM<float>(chanceStr);
			}
		}
	}

	bool LookupResult::HasOldConfigs()
	{
		oldConfigs = distribution::get_configs(R"(Data\)", "_KID");
		if (!oldConfigs.empty()) {
			REX::WARN("Keyword Item Distributor: {} _KID INI(s) found in Data\\ were not loaded. Move them to Data\\KeywordItemDistributor:", oldConfigs.size());
			for (const auto& config : oldConfigs) {
				REX::WARN("\t{}", config);
			}
			REX::WARN("Distribution will be skipped");
			return true;
		}
		return false;
	}

	void LookupResult::ShowOldFolderWarning() const
	{
		if (!oldConfigs.empty()) {
			const auto msg = std::format(
				"Keyword Item Distributor\n\n"
				"Found {} _KID.ini config(s) in the Data folder. Keyword Item Distributor {} only loads configs from Data\\KeywordItemDistributor.\n\n"
				"Move them to Data\\KeywordItemDistributor.",
				oldConfigs.size(), Version::NAME);
			if (auto* console = RE::ConsoleLog::GetSingleton()) {
				console->Print("%s", msg.c_str());
			}
		}
	}

	LookupResult GetConfigs()
	{
		REX::INFO("{:*^50}", "INI");

		LookupResult result{};

		std::vector<std::string> configs = distribution::get_configs(R"(Data\KeywordItemDistributor)", "_KID"sv);
		const std::size_t        newFolderCount = configs.size();

		if (Settings::GetSingleton()->ShouldLoadLegacyConfigs()) {
			auto legacyConfigs = distribution::get_configs(R"(Data\)", "_KID"sv);
			if (!legacyConfigs.empty()) {
				IStringSet seenFilenames;
				seenFilenames.reserve(configs.size());
				for (const auto& path : configs) {
					seenFilenames.insert(std::filesystem::path(path).filename().string());
				}

				std::size_t addedLegacy = 0;
				for (auto& legacyPath : legacyConfigs) {
					const auto filename = std::filesystem::path(legacyPath).filename().string();
					if (seenFilenames.contains(filename)) {
						REX::WARN("\tSkipping duplicate legacy config {} (overridden by Data\\KeywordItemDistributor\\{})", legacyPath, filename);
						continue;
					}
					configs.push_back(std::move(legacyPath));
					++addedLegacy;
				}
				std::sort(configs.begin(), configs.end());
				REX::INFO("{} matching inis found ({} in Data\\KeywordItemDistributor\\, {} legacy in Data\\)...", configs.size(), newFolderCount, addedLegacy);
			} else {
				REX::INFO("{} matching inis found...", configs.size());
			}

			if (configs.empty()) {
				REX::WARN("No .ini files with _KID suffix were found in Data\\KeywordItemDistributor or Data\\, aborting...");
				return result;
			}
		} else {
			if (configs.empty()) {
				if (!result.HasOldConfigs()) {
					REX::WARN("No .ini files with _KID suffix were found in Data\\KeywordItemDistributor folder, aborting...");
				}
				return result;
			}

			REX::INFO("{} matching inis found...", configs.size());
		}

		for (auto& path : configs) {
			REX::INFO("\tINI : {}", path);

			CSimpleIniA ini;
			ini.SetUnicode();
			ini.SetMultiKey();

			if (const auto rc = ini.LoadFile(path.c_str()); rc < 0) {
				REX::ERROR("\t\tcouldn't read INI");
				continue;
			}

			STR::REPLACE_FIRST_INSTANCE(path, "Data\\KeywordItemDistributor\\", "");
			const auto sharedPath = std::make_shared<const std::string>(path);

			if (const auto values = ini.GetSection(""); values) {
				for (auto& [key, entry] : *values) {
					try {
						std::string entryStr{ entry };

						if (ExclusiveGroups::INI::TryParse(key.pItem, entryStr, path)) {
							continue;
						}

						Data data(entryStr, sharedPath);
						if (data.type == DISTRIBUTION::TYPE::kNone) {
							continue;
						}

						INIs[data.type].emplace_back(std::move(data));

					} catch (...) {
						REX::ERROR("\t\tFailed to parse entry [Keyword = {}]", entry);
						result.shouldLogErrors = true;
					}
				}
			}
		}

		result.shouldLookupForms = true;
		return result;
	}
}
