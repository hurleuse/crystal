#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iterator>
#include <numbers>
#include <ranges>

namespace crystal {
    using Vector = std::array<float, 3>;

    [[nodiscard]] constexpr Vector vector_at(const float* const components) {
        Vector vector{};
        std::ranges::copy_n(components, std::ssize(vector), vector.begin());

        return vector;
    }

    [[nodiscard]] constexpr Vector combined(const auto& operation, const Vector& left, const auto& right) {
        Vector result{};
        std::ranges::transform(left, right, result.begin(), operation);

        return result;
    }

    [[nodiscard]] constexpr Vector operator+(const Vector& left, const Vector& right) {
        return combined(std::plus{}, left, right);
    }

    [[nodiscard]] constexpr Vector operator-(const Vector& left, const Vector& right) {
        return combined(std::minus{}, left, right);
    }

    [[nodiscard]] constexpr Vector operator*(const Vector& vector, const float scale) {
        return combined(std::multiplies{}, vector, std::views::repeat(scale));
    }

    [[nodiscard]] constexpr Vector operator/(const Vector& vector, const float divisor) {
        return vector * (1.0f / divisor);
    }

    [[nodiscard]] constexpr float dot(const Vector& left, const Vector& right) {
        return std::ranges::fold_left(std::views::zip_transform(std::multiplies{}, left, right), 0.0f, std::plus{});
    }

    [[nodiscard]] constexpr float length_squared(const Vector& vector) {
        return dot(vector, vector);
    }

    [[nodiscard]] constexpr float length(const Vector& vector) {
        return std::sqrt(length_squared(vector));
    }

    [[nodiscard]] constexpr Vector planar(const Vector& vector) {
        return {vector[0], vector[1], 0.0f};
    }

    [[nodiscard]] constexpr float planar_length(const Vector& vector) {
        return std::sqrt(vector[0] * vector[0] + vector[1] * vector[1]);
    }

    [[nodiscard]] constexpr float degrees_between(const Vector& left, const Vector& right) {
        const auto cosine = dot(left, right) / (length(left) * length(right));

        return std::acos(std::clamp(cosine, -1.0f, 1.0f)) * 180.0f / std::numbers::pi_v<float>;
    }
}
