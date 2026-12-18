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
template <typename T>
concept IDL =
    std::is_class_v<T> && std::is_aggregate_v<T> && std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T>;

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
template <detail::IDL T>
class TypeSupport;

template<typename T>
struct Writer {
public:
	dds_ReturnCode_t operator()(const T* data, dds_InstanceHandle_t handle = dds_HANDLE_NIL) const {
		return dds_DataWriter_write(m_self, (const void*)data, handle);
	}

	dds_ReturnCode_t operator()(
	    const T* data, dds_InstanceHandle_t handle = dds_HANDLE_NIL, const dds_Time_t* timestamp = nullptr) const {
		return dds_DataWriter_write_w_timestamp(m_self, (const void*)data, handle, timestamp);
	}

private:
	explicit Writer(dds_DataWriter* writer)
	    : m_self(writer) {
	}

	dds_DataWriter* m_self;

	friend class TypeSupport<T>;
};

template <detail::IDL T>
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

	Writer<T> GetWriter(dds_DataWriter* writer) const {
		return Writer<T>(writer);
	}

private:
    //나중에 build 헬퍼 함수들 전부 따로 빌더 클래스로 뺄 것.

    static consteval std::string Header(){
		std::string header = "!a{(type=";
        header += std::meta::identifier_of(^^T);
		header += ",member=";

        constexpr std::size_t count = MemberCount();
	    std::size_t div = 1;
        
        while(div <= count / 10){
            div *= 10;
        }

        for(std::size_t d = div; d; d/=10){
			header += char('0' + (count / d) % 10);
		}

        header += ",topic)";

		return header;
	}

	// 필드 개수를 상수식으로 변환
	// vector<info>를 정적 배열로 바꾸고 extent로 조회
	static consteval std::size_t MemberCount() {
		constexpr auto arr = std::meta::reflect_constant_array(
		    std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));

		return std::meta::extent(std::meta::type_of(arr), 0);
	}

    // 이해할 수 없지만 for 문 순회는 컴파일 타임 평가가 안됨
    // 어쩔 수 없이 템플릿 상수 인자로 돌려야함
    template <std::size_t I>
    static consteval std::string FieldAt(){
		static constexpr auto members = std::define_static_array(
		    std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current())));

		constexpr auto member = members[I];
        static_assert(std::meta::is_public(member);
        static_assert(!std::meta::is_bit_field(member));

        std::string field;
        field += detail::GetTypeCode<member>();
        field += "(name=";
        field += std::meta::identifier_of(member);
        field += ')';

        return field;
	}

    template <std::size_t... I>
    static consteval auto Build(std::index_sequnece<I...>){
		return std::array<const char*, sizeof...(I) + 1>{
		    std::define_static_string(Header()), std::define_static_string(FieldAt<I>())...};
	}

	static consteval auto MakeMetadata() {

	}
};



} // namespace dds
