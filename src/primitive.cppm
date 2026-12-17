module;

#include <meta>

#include <concepts>
#include <array>
#include <string>
#include <type_traits>
#include <vector>
#include <gurumdds/dds.h>

export module gurumdds.reflection;

namespace dds::detail {
template <std::meta::info member>
consteval char GetTypeCode() {
	using T = [:std::meta::type_of(member):];

	if constexpr(std::same_as<T, bool>)
		return 'z';
	else if constexpr(std::same_as<T, dds_Char>)
		return 'c';
	else if constexpr(std::same_as<T, dds_Float>)
		return 'f';
	else if constexpr(std::same_as<T, dds_Double>)
		return 'd';
	else if constexpr(std::unsigned_integral<T> && sizeof(T) == 1)
		return 'B'; // octet
	else if constexpr(std::signed_integral<T> && sizeof(T) == 2)
		return 's';
	else if constexpr(std::unsigned_integral<T> && sizeof(T) == 2)
		return 'S';
	else if constexpr(std::signed_integral<T> && sizeof(T) == 4)
		return 'i';
	else if constexpr(std::unsigned_integral<T> && sizeof(T) == 4)
		return 'I';
	else if constexpr(std::signed_integral<T> && sizeof(T) == 8)
		return 'l';
	else if constexpr(std::unsigned_integral<T> && sizeof(T) == 8)
		return 'L';
	else
		static_assert(sizeof(T) == 0, "unsupported primitive type");
}
} // namespace dds::detail

export namespace dds {
template <typename T>
concept IDL =
    std::is_class_v<T> && std::is_aggregate_v<T> && std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T>;

template <IDL T>
class TypeSupport {
public:
	dds_TypeSupport* NativeHandle() const {
		static auto* support = [] {
			static auto metadata{MakeMetadata()};
			auto* ts = dds_TypeSupport_early_create2(metadata.data(), metadata.size());
			if(ts && dds_TypeSupport_early_initialize(ts) != dds_RETCODE_OK) {
				dds_TypeSupport_delete(ts);
				ts = nullptr;
			}

			return ts;
		}();

		return support;
	}

private:
	static consteval auto MakeMetadata() {
		static constexpr auto members =
		    std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));

		static_assert(members.size() == 1);
		constexpr auto member{members.front()};

		using Field = [:std::meta::type_of(member):];
		static_assert(std::meta::is_public(member));
		static_assert(!std::meta::is_bit_field(member));
		static_assert(std::meta::offset_of(member).bytes == 0);

		std::string header = "!a{(type=";
		header += std::meta::identifier_of(^^T);
		header += ",member=1,topic)";

		std::string field;
		field += detail::GetTypeCode<member>();
		field += "(name=";
		field += std::meta::identifier_of(member);
		field += ')';

		return std::array{std::define_static_string(header), std::define_static_string(field)};
	}
};
} // namespace dds
