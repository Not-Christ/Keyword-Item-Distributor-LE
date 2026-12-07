#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <execution>
#include <filesystem>
#include <format>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <regex>
#include <shared_mutex>
#include <source_location>
#include <span>
#include <sstream>
#include <stack>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include <ankerl/unordered_dense.h>
#include <spdlog/spdlog.h>
#include <SimpleIni.h>

#include "RE_LE_Compat.h"

#undef ERROR
#undef MAX_PATH

namespace distribution = clib_util::distribution;
namespace STR = REX::STR;
namespace EDID = clib_util::editorID;

using namespace std::literals;
using namespace STR::literals;

template <class... Ts>
struct overload : Ts...
{
	using Ts::operator()...;
};
template <class... Ts>
overload(Ts...) -> overload<Ts...>;

template <class K, class D, class H = ankerl::unordered_dense::hash<K>, class KEqual = std::equal_to<K>>
using Map = ankerl::unordered_dense::map<K, D, H, KEqual>;

template <class K, class H = ankerl::unordered_dense::hash<K>, class KEqual = std::equal_to<K>>
using Set = ankerl::unordered_dense::set<K, H, KEqual>;

// Thread-safe map matching boost::concurrent_flat_map's visit / cvisit / try_emplace / reserve / clear API
template <class K, class D>
class ConcurrentMap
{
public:
	void reserve(std::size_t a_count)
	{
		std::unique_lock lk(_mtx);
		_map.reserve(a_count);
	}

	void clear()
	{
		std::unique_lock lk(_mtx);
		_map.clear();
	}

	template <class... Args>
	bool try_emplace(const K& a_key, Args&&... a_args)
	{
		std::unique_lock lk(_mtx);
		return _map.try_emplace(a_key, std::forward<Args>(a_args)...).second;
	}

	template <class Fn>
	bool visit(const K& a_key, Fn&& a_fn)
	{
		std::unique_lock lk(_mtx);
		if (auto it = _map.find(a_key); it != _map.end()) {
			a_fn(*it);
			return true;
		}
		return false;
	}

	template <class Fn>
	bool cvisit(const K& a_key, Fn&& a_fn) const
	{
		std::shared_lock lk(_mtx);
		if (auto it = _map.find(a_key); it != _map.end()) {
			a_fn(*it);
			return true;
		}
		return false;
	}

private:
	mutable std::shared_mutex _mtx;
	Map<K, D>                 _map;
};

struct string_hash
{
	using is_transparent = void;
	using is_avalanching = void;

	std::size_t operator()(std::string_view str) const noexcept
	{
		return ankerl::unordered_dense::hash<std::string_view>{}(str);
	}
};

struct istring_hash
{
	using is_transparent = void;
	using is_avalanching = void;

	std::size_t operator()(std::string_view str) const noexcept
	{
		std::uint64_t hash = 14695981039346656037ull;
		for (unsigned char c : str) {
			hash ^= static_cast<unsigned char>(std::tolower(c));
			hash *= 1099511628211ull;
		}
		return static_cast<std::size_t>(hash);
	}
};

struct istring_cmp
{
	using is_transparent = void;

	bool operator()(std::string_view str1, std::string_view str2) const noexcept
	{
		return STR::IEQUALS(str1, str2);
	}
};

template <class D>
using StringMap = Map<std::string, D, string_hash, std::equal_to<>>;
using StringSet = Set<std::string, string_hash, std::equal_to<>>;
template <class D>
using IStringMap = Map<std::string, D, istring_hash, istring_cmp>;
using IStringSet = Set<std::string, istring_hash, istring_cmp>;

template <typename Value>
std::string describe(Value value)
{
	std::ostringstream os;
	os << value;
	return os.str();
}

inline std::ostream& operator<<(std::ostream& os, const RE::TESFile* file)
{
	os << (file ? file->fileName : "<null>");
	return os;
}

inline std::ostream& operator<<(std::ostream& os, const RE::TESForm* form)
{
	if (!form) {
		os << "<null>";
		return os;
	}
	if (const auto edid = EDID::get_editorID(form); !edid.empty()) {
		os << edid << " ";
	}
	os << "["
	   << std::to_string(form->GetFormType())
	   << ":"
	   << std::setfill('0')
	   << std::setw(sizeof(RE::FormID) * 2)
	   << std::uppercase
	   << std::hex
	   << form->GetFormID()
	   << "]";
	return os;
}

inline bool icontains_fast(std::string_view a_str, std::string_view a_substr)
{
	constexpr auto ascii_lower = [](unsigned char c) {
		return (c >= 'A' && c <= 'Z') ? static_cast<unsigned char>(c - 'A' + 'a') : c;
	};
	return std::ranges::search(a_str, a_substr, {}, ascii_lower, ascii_lower).begin() != a_str.end();
}

template <typename Container>
inline void free_container(Container& container)
{
	Container().swap(container);
}

#include "LogBuffer.h"
namespace buffered_logger = LogBuffer;

#include "Cache.h"
#include "Defs.h"
#include "RE.h"
#include "Version.h"
