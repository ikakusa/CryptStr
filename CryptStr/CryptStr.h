#pragma once
#include <type_traits>
#include <cstdint>
#include <cstddef>
#include <string>
#include <utility>
#include <windows.h>

#if defined(_MSC_VER)
#define PROTECTEDSTR_NOINLINE __declspec(noinline)
#define PROTECTEDSTR_FORCEINLINE __forceinline
#else
#define PROTECTEDSTR_NOINLINE __attribute__((noinline))
#define PROTECTEDSTR_FORCEINLINE __attribute__((always_inline))
#endif

namespace ikakusa {
    class time_hash {
    public:
        template <size_t Count>
        static consteval std::uint32_t _time() {
            return ((__TIME__[0] - '0') ^ Count)
                + ((__TIME__[1] - '0') ^ (Count * 2))
                + ((__TIME__[3] - '0') ^ (Count * 3))
                + ((__TIME__[4] - '0') ^ (Count * 4))
                + ((__TIME__[6] - '0') ^ (Count * 5))
                + ((__TIME__[7] - '0') ^ (Count * 6));
        }
    };

    template <typename CharT>
    class secure_string
    {
    public:
        std::basic_string<CharT> data;
        explicit secure_string(std::basic_string<CharT>&& s) : data(std::move(s)) {}
        ~secure_string()
        {
            volatile CharT* p = data.data();
            for (size_t i = 0; i < data.size(); ++i)
            {
                p[i] = 0;
            }
        }

        const CharT* c_str()
        {
            return data.c_str();
        };

        const std::basic_string<CharT>& get()
        {
            return data;
        }
    };

    template <size_t Count>
    inline constexpr std::uint32_t __time = time_hash::_time<Count>();
    template <typename DataType, size_t Len, size_t Count>
    class protected_string {
        using CharType =
            std::remove_cv_t<
            std::remove_extent_t<
            std::remove_cvref_t<DataType>
            >
            >;
    public:
        size_t count;
        CharType data[Len / sizeof(CharType) - 1];
        static PROTECTEDSTR_FORCEINLINE consteval size_t size() {
            return Len / sizeof(CharType) - 1;
        }
        template <size_t i>
        PROTECTEDSTR_NOINLINE constexpr std::uint32_t generate_seed(size_t count) {
            std::uint32_t _1 = (size() - count + (size() * count * count)) ^ ((__time<Count> +0x7a291du + i));
            _1 ^= (_1 << 11) + i + count;
            _1 ^= (_1 >> 13) + i * count;
            _1 ^= (_1 << 7) + i + count;
            return _1;
        }
    public:
        template <size_t... Is>
        consteval explicit protected_string(DataType _data, std::index_sequence<Is...>) {
            count = Count;
            ((data[Is] = static_cast<CharType>(_data[Is] ^ generate_seed<Is>(count))), ...);
        }
        template <size_t... Is>
        PROTECTEDSTR_NOINLINE auto reveal(std::index_sequence<Is...>) {
            using Type = std::basic_string<CharType>;
            Type result{};
            result.resize(size());

            const volatile CharType* vd = data;
            const volatile size_t* vc = &count;

            ((result[Is] = static_cast<CharType>(vd[Is] ^ generate_seed<Is>(*vc))), ...);
            return secure_string<CharType>(std::move(result)).get();
        }
    };

    template <typename DataType, size_t Len, size_t Count>
    class protected_string_lite {
        using CharType =
            std::remove_cv_t<
            std::remove_extent_t<
            std::remove_cvref_t<DataType>
            >
            >;
    public:
        size_t count;
        CharType data[Len / sizeof(CharType) - 1];
        static PROTECTEDSTR_FORCEINLINE consteval size_t size() {
            return Len / sizeof(CharType) - 1;
        }
        [[nodiscard]] PROTECTEDSTR_NOINLINE constexpr std::uint32_t generate_seed(size_t i, size_t count) const
        {
            std::uint32_t _1 = (size() - count + (size() * count * count)) ^ ((__time<Count> +0x7a291du + i));
            _1 ^= (_1 << 11) + i + count;
            _1 ^= (_1 >> 13) + i * count;
            _1 ^= (_1 << 7) + i + count;
            return _1;
        }
    public:
        consteval explicit protected_string_lite(DataType _data) {
            count = Count;
            for (size_t i = 0; i < size(); ++i) {
                data[i] = static_cast<CharType>(_data[i] ^ generate_seed(i, count));
            }
        }
        PROTECTEDSTR_NOINLINE auto reveal() {
            using Type = std::basic_string<CharType>;
            Type result{};
            result.resize(size());

            const volatile CharType* vd = data;
            const volatile size_t* vc = &count;
            for (size_t i = 0; i < size(); ++i) {
                result[i] = static_cast<CharType>(vd[i] ^ generate_seed(i, *vc));
            }

            return secure_string<CharType>(std::move(result)).get();
        }
    };
}

#define _csize(str) (sizeof(str) / sizeof(std::remove_cv_t<std::remove_extent_t<std::remove_cvref_t<decltype(str)>>>) - 1)

#define protect(str) \
ikakusa::protected_string<decltype(str)&, sizeof(str), __COUNTER__>(str, std::make_index_sequence<_csize(str)>{}).reveal(std::make_index_sequence<_csize(str)>{})

#define lprotect(str) \
ikakusa::protected_string_lite<decltype(str)&, sizeof(str), __COUNTER__>(str).reveal()