#pragma once

#include "DependencyResolver.h"
#include "KeywordData.h"

namespace Keyword
{
	inline IStringMap<RE::BGSKeyword*> allKeywords{};

	namespace Dependencies
	{
		using Keyword = RE::BGSKeyword*;

		struct keyword_less
		{
			using RelativeOrderMap = Map<Keyword, std::int32_t>;

			const RelativeOrderMap relativeOrder;

			bool operator()(const Keyword& a, const Keyword& b) const
			{
				const auto aIdx = getIndex(a);
				const auto bIdx = getIndex(b);

				const bool aOrdered = aIdx >= 0;
				const bool bOrdered = bIdx >= 0;
				if (aOrdered != bOrdered) {
					return aOrdered;
				}
				if (aOrdered) {
					return aIdx < bIdx;
				}

				return std::string_view{ a->formEditorID } < std::string_view{ b->formEditorID };
			}

			[[nodiscard]] std::int32_t getIndex(const Keyword& kwd) const
			{
				if (auto it = relativeOrder.find(kwd); it != relativeOrder.end()) {
					return it->second;
				}
				return -1;
			}
		};

		using Resolver = DependencyResolver<Keyword, keyword_less>;

		inline void InitGlobalKeywordMap()
		{
			const auto dataHandler = RE::TESDataHandler::GetSingleton();
			for (const auto& kywd : dataHandler->GetFormArray<RE::BGSKeyword>()) {
				if (kywd) {
					if (const auto edid = kywd->GetFormEditorID(); edid && edid[0] != '\0') {
						allKeywords[STR::TO_LOWER(edid)] = kywd;
					} else if (const auto file = kywd->GetFile(0)) {
						REX::ERROR("\tWARN : [0x{:X}~{}] keyword has an empty editorID!", kywd->GetLocalFormID(), file->GetFilename());
					}
				}
			}
		}

		template <class T>
		void ResolveKeywords(Distributable<T>& keywords)
		{
			if (!keywords) {
				return;
			}

			auto& keywordForms = keywords.GetKeywords();

			keyword_less::RelativeOrderMap orderMap;
			for (std::int32_t index = 0; index < static_cast<std::int32_t>(keywordForms.size()); ++index) {
				orderMap.emplace(keywordForms[index].keyword, index);
			}

			Resolver resolver{ keyword_less{ orderMap } };

			Map<RE::BGSKeyword*, KeywordData> dataKeywords;

			REX::INFO("\t\tSorting keywords...");

			const auto findKeyword = [&](const std::string& name) -> RE::BGSKeyword* {
				auto it = allKeywords.find(name);
				return it != allKeywords.end() ? it->second : nullptr;
			};

			StringMap<RE::BGSKeyword*> containsKeywordCache{};
			const auto                 containsKeyword = [&](const std::string& name) -> RE::BGSKeyword* {
                if (const auto it = containsKeywordCache.find(name); it != containsKeywordCache.end()) {
                    return it->second;
                }
                RE::BGSKeyword* match{};
                for (const auto& [keywordName, keyword] : allKeywords) {
                    if (keywordName.find(name) != std::string::npos) {
                        match = keyword;
                        break;
                    }
                }
                containsKeywordCache.emplace(name, match);
                return match;
			};

			const auto addDependencies = [&](RE::BGSKeyword* a_source, const FilterGroup<ResolvedFilter>& a_group, bool a_exactPass) {
				for (const auto& rule : a_group) {
					if (rule.stringType.get() == StringType::kModel) {
						continue;
					}
					std::visit(overload{
								   [&](const ResolvedFilter& a_resolvedFilter) {
									   if (!a_exactPass) {
										   return;
									   }
									   if (const auto form = a_resolvedFilter.GetForm()) {
										   if (const auto kywd = form->As<RE::BGSKeyword>()) {
											   resolver.AddDependency(a_source, kywd);
										   }
									   } else if (auto stringPtr = std::get_if<ExactString>(&a_resolvedFilter.filter)) {
										   if (const auto kywd = findKeyword(*stringPtr)) {
											   resolver.AddDependency(a_source, kywd);
										   }
									   }
								   },
								   [&](const PartialString& a_str) {
									   if (a_exactPass) {
										   return;
									   }
									   if (const auto kywd = containsKeyword(a_str)) {
										   resolver.AddDependency(a_source, kywd);
									   }
								   } },
						rule.value);
				}
			};

			const auto collectAll = [&](const KeywordData& a_keywordData, bool a_exactPass) {
				for (const auto& criteria : a_keywordData.filters) {
					for (const auto& group : criteria.filters.ALL) {
						addDependencies(a_keywordData.keyword, group, a_exactPass);
					}
				}
			};

			const auto collectAny = [&](const KeywordData& a_keywordData, bool a_exactPass) {
				for (const auto& criteria : a_keywordData.filters) {
					addDependencies(a_keywordData.keyword, criteria.filters.ANY, a_exactPass);
				}
			};

			for (const auto& keywordData : keywordForms) {
				dataKeywords.emplace(keywordData.keyword, keywordData);
				resolver.AddIsolated(keywordData.keyword);
				collectAll(keywordData, true);
			}
			for (const auto& keywordData : keywordForms) {
				collectAny(keywordData, true);
			}
			for (const auto& keywordData : keywordForms) {
				collectAll(keywordData, false);
			}
			for (const auto& keywordData : keywordForms) {
				collectAny(keywordData, false);
			}

			const auto result = resolver.Resolve();

			keywordForms.clear();
			keywordForms.reserve(result.size());

			REX::INFO("\t\tSorted keywords: ");
			for (const auto& keyword : result) {
				if (auto it = dataKeywords.find(keyword); it != dataKeywords.end()) {
					REX::INFO("\t\t\t{}", describe(it->second.keyword));
					keywordForms.push_back(it->second);
				}
			}
		}
	}
}
