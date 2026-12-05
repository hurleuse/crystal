namespace crystal {
    namespace {
        enum class Indexed {
            zero,
            one,
        };

        enum class Sparse {
            two = 2,
            one = 1,
        };

        struct Leaf {};

        struct Tree {
            Leaf leaf;
            std::optional<int> count;
            std::vector<double> scattered;
            double loose;
        };

        enum class Surface : std::uint32_t {
            solid = 1u,
            wet = 4u,
        };

        struct SurfaceFlags {
            bool solid;
            bool wet;
        };

        constexpr int pointed{};
        constexpr std::array<const int*, 3> pointers{&pointed, nullptr, &pointed};
        constexpr std::array counted{3, 2, 0, 9};
        constexpr std::array<float, 4> components{1.0f, 2.0f, 3.0f, 4.0f};

        constexpr reflect::EnumArray<Indexed, int> indexed_array{{4, 5}};

        static_assert(indexed_array[Indexed::one] == 5 and indexed_array.entries().size() == 2uz);
        static_assert(reflect::indexed<Indexed> and not reflect::indexed<Sparse> and reflect::slots<Sparse> == 3uz);
        static_assert(reflect::enum_name(Sparse::one) == "one" and not reflect::enum_name(Sparse{3}));
        static_assert(reflect::enum_value<Sparse>("two") == Sparse::two and not reflect::enum_value<Sparse>("three"));
        static_assert(reflect::PartOf<Leaf, Tree> and reflect::PartOf<std::optional<int>, Tree>);
        static_assert(not reflect::PartOf<int, Tree> and not reflect::PartOf<double, Tree>);

        static_assert(titled("load_on_spawn") == "Load on Spawn" and titled("of__view") == "Of View");
        static_assert(titled("ads_zoom_fov_", std::array<std::string_view, 2>{"ads", "fov"}) == "ADS Zoom FOV");
        static_assert(trimmed("  cg_fov 90 \n") == "cg_fov 90" and trimmed("   ").empty());
        static_assert(leading_words("knife_iw6_x", 2uz) == "knife_iw6" and leading_words("a_b", 3uz) == "a_b");
        static_assert(from_decimal<int>("42") == 42 and not from_decimal<int>("4x") and begins_decimal<int>("-"));

        static_assert(reflect::flags_set_in<Surface>(SurfaceFlags{true, true}) == Surface{5u});
        static_assert(reflect::flags_set_in<Surface>(SurfaceFlags{false, true}) == Surface::wet);

        static_assert(mentions("frag grenade", "smoke grenade") and not mentions("frag", "smoke flash"));
        static_assert(elided("abcdef", 3uz) == "abc..." and elided("abc", 3uz) == "abc");
        static_assert(iequals("FoV", "fov") and istarts_with("Give all", "give") and icontains("cg_FOV", "fov"));
        static_assert(decimal(-42) == "-42" and (std::array<std::string_view, 2>{"a", "b"} | joined(", ")) == "a, b");

        static_assert([] {
            std::array<char, 4> buffer{'x', 'x', 'x', 'x'};
            copy_terminated(buffer, "abcdef");

            return std::string_view{buffer.data()} == "abc";
        }());

        static_assert(one_of(2, 1, 2) and not one_of(3, 1, 2) and between(2, 1, 3) and not between(4, 1, 3));
        static_assert((counted | find(2)) == 2 and not (counted | find(7)) and (counted | index_of(9)) == 3uz);
        static_assert(std::ranges::distance(pointers | non_null) == 2);
        static_assert(std::ranges::equal(until_zero(counted.data()), std::array{3, 2}));

        static_assert(with_bits(0b1111'1111u, BitField{4uz, 3uz}, 0b010u) == 0b1010'1111u);
        static_assert(bits_at(0b1010'1111u, BitField{4uz, 3uz}) == 0b010u and has_bit(0b100u, 2uz) and not has_bit(0b100u, 1uz));
        static_assert(any_set<Surface::wet>(Surface{5u}) and not any_set<Surface::wet>(Surface::solid));
        static_assert(with_flag(Surface::solid, Surface::wet) == Surface{5u} and with_flag(Surface{5u}, Surface::wet, false) == Surface::solid);

        static_assert(vector_at(components.data()) == Vector{1.0f, 2.0f, 3.0f});
        static_assert(Vector{1.0f, 2.0f, 3.0f} + Vector{1.0f, 1.0f, 1.0f} == Vector{2.0f, 3.0f, 4.0f});
        static_assert(Vector{1.0f, 2.0f, 3.0f} - Vector{1.0f, 1.0f, 1.0f} == Vector{0.0f, 1.0f, 2.0f});
        static_assert(Vector{1.0f, 2.0f, 3.0f} * 2.0f == Vector{2.0f, 4.0f, 6.0f} and Vector{2.0f, 4.0f, 6.0f} / 2.0f == Vector{1.0f, 2.0f, 3.0f});
        static_assert(dot(Vector{1.0f, 2.0f, 3.0f}, Vector{4.0f, 5.0f, 6.0f}) == 32.0f);
        static_assert(length(Vector{3.0f, 4.0f, 0.0f}) == 5.0f and planar_length(Vector{3.0f, 4.0f, 12.0f}) == 5.0f);
        static_assert(planar(Vector{1.0f, 2.0f, 3.0f}) == Vector{1.0f, 2.0f, 0.0f});
        static_assert(between(degrees_between(Vector{1.0f, 0.0f, 0.0f}, Vector{0.0f, 2.0f, 0.0f}), 89.999f, 90.001f));

        template<typename Queue>
        concept PostsUnderATemporary = requires(Queue& queue) {
            queue.once(scheduler::Task{}, scheduler::Duration{}, scheduler::Scope{});
        };

        static_assert(not PostsUnderATemporary<scheduler::Queue>);
    }
}
