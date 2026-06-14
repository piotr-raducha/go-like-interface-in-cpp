// just use g++-15 -std=c++26 -O2 main.cpp -o main && ./main

#include <print>
#include <format>
#include <vector>
#include <memory>
#include <string_view>
#include <algorithm>

// struct + formatter

struct Vec3 {
    float x{}, y{}, z{};

    auto operator+=(const Vec3& o) -> Vec3& { x += o.x; y += o.y; z += o.z; return *this; }
    auto operator*(float s) const -> Vec3 { return {x * s, y * s, z * s}; }
};

template <>
struct std::formatter<Vec3> {
    constexpr auto parse(std::format_parse_context& ctx) { return ctx.begin(); }
    auto format(const Vec3& v, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "({:.1f}, {:.1f}, {:.1f})", v.x, v.y, v.z);
    }
};

// go-like interface

template<typename T>
concept Positionable = requires(const T t) {
    { t.get_position() } -> std::convertible_to<Vec3>;
};

template<typename T>
concept Updatable = requires(T& t, float dt) {
    { t.update(dt) } -> std::same_as<void>;
};

template<typename T>
concept Alive = requires(const T t) {
    { t.is_alive() } -> std::convertible_to<bool>;
};

template<typename T>
concept EntityLike = Positionable<T> && Alive<T> && Updatable<T>;

auto print_entity(const EntityLike auto& e) -> void {
    std::println("  [{:>8}] pos={}, {}",
        e.get_name(), e.get_position(),
        e.is_alive() ? "ALIVE" : "DEAD");
}

// classes

class Entity {
    Vec3  pos{};
    float hp;

protected:
    explicit Entity(float initial_hp = 100.0f) : hp(initial_hp) {}

public:
    virtual ~Entity() = default;

    [[nodiscard]] auto get_position() const noexcept -> Vec3 { return pos; }
    auto set_position(const Vec3& p) noexcept -> void { pos = p; }

    [[nodiscard]] auto is_alive() const noexcept -> bool { return hp > 0.0f; }

    virtual auto take_damage(float amount) -> void {
        hp = std::max(0.0f, hp - amount);
    }

    virtual auto update(float dt) -> void = 0;
    virtual auto get_name() const -> std::string_view = 0;
};

class Player final : public Entity {
    static constexpr float             speed = 10.0f;
    static constexpr std::string_view  name  = "Player";

public:
    auto update(float dt) -> void override {
        auto p = get_position();
        p.z += speed * dt;
        set_position(p);
    }

    auto get_name() const -> std::string_view override { return name; }
};


class Enemy final : public Entity {
    static constexpr float             patrol_speed = 3.0f;
    static constexpr std::string_view  name         = "Enemy";
    bool moving_right = true;

public:
    Enemy() { set_position({.x = 8.0f, .y = 0.0f, .z = 5.0f}); }

    auto update(float dt) -> void override {
        auto p = get_position();
        p.x += (moving_right ? 1.0f : -1.0f) * patrol_speed * dt;
        if (p.x > 12.0f) moving_right = false;
        if (p.x < 4.0f)  moving_right = true;
        set_position(p);
    }

    auto get_name() const -> std::string_view override { return name; }
};

class Bullet final : public Entity {
    static constexpr float             bullet_speed = 30.0f;
    static constexpr std::string_view  name         = "Bullet";
    float lifetime  = 3.0f;
    Vec3  velocity;

public:
    explicit Bullet(Vec3 start, Vec3 dir)
        : Entity(1.0f), velocity(dir * bullet_speed) {
        set_position(start);
    }

    auto update(float dt) -> void override {
        auto p = get_position();
        p += velocity * dt;
        set_position(p);

        lifetime -= dt;
        if (lifetime <= 0.0f) take_damage(999.0f);   // autodestrukcja
    }

    auto get_name() const -> std::string_view override { return name; }
};


class GameWorld {
    std::vector<std::unique_ptr<Entity>> entities;
    float elapsed = 0.0f;

public:
    auto spawn(std::unique_ptr<Entity> e) -> void {
        std::println("  + Spawned {}", e->get_name());
        entities.push_back(std::move(e));
    }

    auto tick(float dt) -> void {
        elapsed += dt;
        std::println("\n--- Tick {:.1f}s ({} entities) ---", elapsed, entities.size());

        for (auto& e : entities) e->update(dt);

        // Użycie generycznej funkcji na koncepcie (GO-STYLE!)
        for (const auto& e : entities) print_entity(*e);

        // Sprzątanie martwych encji (C++20 std::erase_if)
        std::erase_if(entities, [](const auto& e) { return !e->is_alive(); });
    }
};

// main

auto main() -> int {
    auto world = GameWorld{};

    std::println("=== Go-style Interfaces in Modern C++ ===\n");

    world.spawn(std::make_unique<Player>());
    world.spawn(std::make_unique<Enemy>());

    world.tick(0.5f);
    world.tick(0.5f);

    std::println("\n  >> Player fires!");
    world.spawn(std::make_unique<Bullet>(
        Vec3{.x = 0.0f, .y = 0.0f, .z = 0.0f},
        Vec3{.x = 0.0f, .y = 0.0f, .z = 1.0f}
    ));

    world.tick(0.5f);
    world.tick(0.5f);
    world.tick(0.5f);

    std::println("\nDone\n\n");
}
