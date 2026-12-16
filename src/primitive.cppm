module;

#include <meta>

#include <array>
#include <string>
#include <type_traits>
#include <vector>
#include <gurumdds/dds.h>

export module gurumdds.reflection;

export namespace dds{
// export template<typename T>
// void visit_fields(const T& sample, auto&& visit){
// 	static constexpr auto fields =
// 	    std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));
//
//     template for (constexpr auto it : fields){
// 		visit(std::meta::identifier_of(it), sample.[:it:]);
// 	}
// }

template <typename T>
concept IDL = std::is_class_v<T> &&
    std::is_aggregate_v<T> &&
    std::is_standard_layout_v<T> &&
    std::is_trivially_copyable_v<T>;
    

template <IDL T>
class TypeSupport {
public:
	dds_TypeSupport* NativeHandle() const {
		static auto* support = [] {
			static auto metadata{MakeMetadata()};
            auto* ts = dds_TypeSupport_early_create2(metadata.data(), metadata.size());
            if(ts && dds_TypeSupport_early_initialize(ts) != dds_RETCODE_OK){
                dds_TypeSupport_delete(ts);
                ts = nullptr;
            }

            return ts;
		}();

        return support;
	}

private:
    static consteval auto MakeMetadata(){
		static constexpr auto members =
		    std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));

        static_assert(members.size() == 1);
        constexpr auto member{members.front()};
        
        using Field = [:std::meta::type_of(member):];
        static_assert(std::is_same_v<Field, int>);
		static_assert(std::is_same_v<Field, dds_Long>);
        static_assert(std::meta::is_public(member));
        static_assert(!std::meta::is_bit_field(member));
        static_assert(std::meta::offset_of(member).bytes == 0);
        static_assert(sizeof(T) == sizeof(dds_Long));
        static_assert(alignof(T) == alignof(dds_Long));

        std::string header = "!a{(type=";
		header += std::meta::identifier_of(^^T);
		header += ",member=1,topic,final)";

        std::string field = "i(name=";
        field += std::meta::identifier_of(member);
        field += ')';

		return std::array{std::define_static_string(header), std::define_static_string(field)};
	}
};
}
