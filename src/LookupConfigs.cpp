#include "LookupConfigs.h"
#include "ExclusiveGroups.h"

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

	std::pair<bool, bool> GetConfigs()
	{
		REX::INFO("{:*^50}", "INI");

		std::vector<std::string> configs = distribution::get_configs(R"(Data\KeywordItemDistributor)", "_KID"sv);

		if (configs.empty()) {
			if (ShowOldFolderWarning("Keyword Item Distributor", "KeywordItemDistributor", "_KID")) {
				return { false, false };
			}

			REX::WARN("No .ini files with _KID suffix were found in Data\\KeywordItemDistributor folder, aborting...");
			return { false, false };
		}

		REX::INFO("{} matching inis found", configs.size());

		bool shouldLogErrors{ false };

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
						shouldLogErrors = true;
					}
				}
			}
		}

		return { true, shouldLogErrors };
	}

	bool ShowOldFolderWarning(std::string_view a_mod, std::string_view a_folder, std::string_view a_suffix)
	{
		auto oldConfigs = distribution::get_configs(R"(Data\)", a_suffix);
		if (!oldConfigs.empty()) {
			const auto count = oldConfigs.size();
			REX::WARN("{}: {} {} INI(s) found in Data\\ were not loaded. Move them to Data\\{}:", a_mod, count, a_suffix, a_folder);
			for (const auto& config : oldConfigs) {
				REX::WARN("\t{}", config);
			}
			return true;
		}
		return false;
	}
}
