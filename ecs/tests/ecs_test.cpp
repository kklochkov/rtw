#include "ecs/ecs.h"

#include <gtest/gtest.h>

#include <cmath>

namespace
{

// NOLINTNEXTLINE(performance-enum-size): Just to illustrate that ECS supports up to 64 components.
enum class ComponentType : std::uint64_t
{
  NONE = 0U,
  TRANSFORM = 1U << 0U,
  RIGID_BODY = 1U << 1U,
  COLLIDER = 1U << 2U,
  SPRITE = 1U << 3U,
  MESH = 1U << 4U,
  DEBUG = 1U << 5U,
  HEALTH = 1U << 6U,
  DAMAGE = 1U << 7U,
};
struct Transform : rtw::ecs::Component<ComponentType, ComponentType::TRANSFORM>
{
  explicit Transform(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Rigidbody : rtw::ecs::Component<ComponentType, ComponentType::RIGID_BODY>
{
  explicit Rigidbody(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Collider : rtw::ecs::Component<ComponentType, ComponentType::COLLIDER>
{
  explicit Collider(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Sprite : rtw::ecs::Component<ComponentType, ComponentType::SPRITE>
{
  explicit Sprite(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Mesh : rtw::ecs::Component<ComponentType, ComponentType::MESH>
{
  explicit Mesh(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Debug : rtw::ecs::Component<ComponentType, ComponentType::DEBUG>
{
  explicit Debug(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Health : rtw::ecs::Component<ComponentType, ComponentType::HEALTH>
{
  explicit Health(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

struct Damage : rtw::ecs::Component<ComponentType, ComponentType::DAMAGE>
{
  explicit Damage(const std::uint32_t data) : data{data} {}
  std::uint32_t data;
};

constexpr std::size_t MAX_NUMBER_OF_ENTITIES = 1'000U;
constexpr std::size_t MAX_NUMBER_OF_ENTITIES_PER_GROUP = 100U;
constexpr std::size_t MAX_NUMBER_OF_ENTITIES_PER_SYSTEM = 100U;
constexpr std::size_t MAX_NUMBER_OF_SYSTEMS = 10U;

using ComponentManager =
    rtw::ecs::ComponentManager<ComponentType, Transform, Rigidbody, Collider, Sprite, Mesh, Debug, Health, Damage>;
using EntityManager = rtw::ecs::EntityManager<ComponentType, MAX_NUMBER_OF_ENTITIES_PER_GROUP>;
using SystemManager = rtw::ecs::SystemManager<ComponentType>;
using System = rtw::ecs::System<ComponentType>;
using Entity = rtw::ecs::Entity<ComponentType>;

constexpr inline rtw::ecs::EntitySignature<ComponentType> DEFAULT_ENTITY_SIGNATURE{
    ComponentType::TRANSFORM | ComponentType::RIGID_BODY | ComponentType::COLLIDER | ComponentType::SPRITE
    | ComponentType::MESH | ComponentType::DEBUG | ComponentType::HEALTH | ComponentType::DAMAGE,
};
constexpr inline rtw::ecs::SystemSignature<ComponentType> DEFAULT_SYSTEM_SIGNATURE{
    ComponentType::TRANSFORM | ComponentType::RIGID_BODY | ComponentType::COLLIDER | ComponentType::SPRITE
    | ComponentType::MESH | ComponentType::DEBUG | ComponentType::HEALTH | ComponentType::DAMAGE,
};

static_assert(ComponentManager::NUMBER_OF_REGISTERED_COMPONENTS == 8U,
              "ComponentManager must have 8 registered components.");
static_assert(std::is_same_v<ComponentManager::ComponentType, ComponentType>,
              "ComponentManager's ComponentType must match the enum type.");
static_assert(std::is_same_v<EntityManager::ComponentType, ComponentType>,
              "EntityManager's ComponentType must match the enum type.");
static_assert(std::is_same_v<ComponentManager::ComponentType, EntityManager::ComponentType>,
              "ComponentManager's ComponentType must match EntityManager's ComponentType.");
static_assert(std::is_same_v<SystemManager ::ComponentType, EntityManager::ComponentType>,
              "SystemManager's ComponentType must match EntityManager's ComponentType.");

using ECSManager = rtw::ecs::ECSManager<ComponentType, MAX_NUMBER_OF_ENTITIES_PER_GROUP, Transform, Rigidbody, Collider,
                                        Sprite, Mesh, Debug, Health, Damage>;

struct DefaultSystem : public System
{
  DefaultSystem() noexcept : System{DEFAULT_SYSTEM_SIGNATURE, MAX_NUMBER_OF_ENTITIES_PER_SYSTEM} {}

  void update(ECSManager& ecs_manager)
  {
    for (const auto& entity : get_entities())
    {
      auto& transform = ecs_manager.get_component<Transform>(entity);
      auto& rigidbody = ecs_manager.get_component<Rigidbody>(entity);

      transform.data = 42U;
      rigidbody.data = 24U;
    }
  }
};

void expect_components_present(const ComponentManager& component_manager, const Entity& entity, const bool present)
{
  EXPECT_EQ(component_manager.has<Transform>(entity), present);
  EXPECT_EQ(component_manager.has<Rigidbody>(entity), present);
  EXPECT_EQ(component_manager.has<Collider>(entity), present);
  EXPECT_EQ(component_manager.has<Sprite>(entity), present);
  EXPECT_EQ(component_manager.has<Mesh>(entity), present);
  EXPECT_EQ(component_manager.has<Debug>(entity), present);
  EXPECT_EQ(component_manager.has<Health>(entity), present);
  EXPECT_EQ(component_manager.has<Damage>(entity), present);
}

void add_components(ComponentManager& component_manager, const Entity& entity, const std::uint32_t base)
{
  component_manager.emplace<Transform>(entity, base);
  component_manager.emplace<Rigidbody>(entity, base + 1U);
  component_manager.emplace<Collider>(entity, base + 2U);
  component_manager.emplace<Sprite>(entity, base + 3U);
  component_manager.emplace<Mesh>(entity, base + 4U);
  component_manager.emplace<Debug>(entity, base + 5U);
  component_manager.emplace<Health>(entity, base + 6U);
  component_manager.emplace<Damage>(entity, base + 7U);
}

void expect_component_values(ComponentManager& component_manager, const Entity& entity, const std::uint32_t base)
{
  EXPECT_EQ(component_manager.get<Transform>(entity).data, base);
  EXPECT_EQ(component_manager.get<Rigidbody>(entity).data, base + 1U);
  EXPECT_EQ(component_manager.get<Collider>(entity).data, base + 2U);
  EXPECT_EQ(component_manager.get<Sprite>(entity).data, base + 3U);
  EXPECT_EQ(component_manager.get<Mesh>(entity).data, base + 4U);
  EXPECT_EQ(component_manager.get<Debug>(entity).data, base + 5U);
  EXPECT_EQ(component_manager.get<Health>(entity).data, base + 6U);
  EXPECT_EQ(component_manager.get<Damage>(entity).data, base + 7U);
}

void expect_component_counts(const ComponentManager& component_manager, const std::size_t count)
{
  EXPECT_EQ(component_manager.size<Transform>(), count);
  EXPECT_EQ(component_manager.size<Rigidbody>(), count);
  EXPECT_EQ(component_manager.size<Collider>(), count);
  EXPECT_EQ(component_manager.size<Sprite>(), count);
  EXPECT_EQ(component_manager.size<Mesh>(), count);
  EXPECT_EQ(component_manager.size<Debug>(), count);
  EXPECT_EQ(component_manager.size<Health>(), count);
  EXPECT_EQ(component_manager.size<Damage>(), count);
}

void expect_population(const EntityManager& entity_manager, const ComponentManager& component_manager,
                       const std::size_t count)
{
  EXPECT_EQ(entity_manager.size(), count);
  expect_component_counts(component_manager, count);
  EXPECT_EQ(component_manager.total_size(), 8U * count);
}

void add_ecs_components(ECSManager& ecs_manager, const Entity& entity, const std::uint32_t base)
{
  ecs_manager.emplace_component<Transform>(entity, base);
  ecs_manager.emplace_component<Rigidbody>(entity, base + 1U);
  ecs_manager.emplace_component<Collider>(entity, base + 2U);
  ecs_manager.emplace_component<Sprite>(entity, base + 3U);
  ecs_manager.emplace_component<Mesh>(entity, base + 4U);
  ecs_manager.emplace_component<Debug>(entity, base + 5U);
  ecs_manager.emplace_component<Health>(entity, base + 6U);
  ecs_manager.emplace_component<Damage>(entity, base + 7U);
}

void expect_ecs_component_values(ECSManager& ecs_manager, const Entity& entity, const std::uint32_t base)
{
  EXPECT_EQ(ecs_manager.get_component<Transform>(entity).data, base);
  EXPECT_EQ(ecs_manager.get_component<Rigidbody>(entity).data, base + 1U);
  EXPECT_EQ(ecs_manager.get_component<Collider>(entity).data, base + 2U);
  EXPECT_EQ(ecs_manager.get_component<Sprite>(entity).data, base + 3U);
  EXPECT_EQ(ecs_manager.get_component<Mesh>(entity).data, base + 4U);
  EXPECT_EQ(ecs_manager.get_component<Debug>(entity).data, base + 5U);
  EXPECT_EQ(ecs_manager.get_component<Health>(entity).data, base + 6U);
  EXPECT_EQ(ecs_manager.get_component<Damage>(entity).data, base + 7U);
}

void expect_ecs_component_counts(const ECSManager& ecs_manager, const std::size_t count)
{
  EXPECT_EQ(ecs_manager.get_number_of_components<Transform>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Rigidbody>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Collider>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Sprite>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Mesh>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Debug>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Health>(), count);
  EXPECT_EQ(ecs_manager.get_number_of_components<Damage>(), count);
}

void expect_population(ECSManager& ecs_manager, const std::size_t count)
{
  EXPECT_EQ(ecs_manager.get_number_of_entities(), count);
  expect_ecs_component_counts(ecs_manager, count);
  EXPECT_EQ(ecs_manager.get_total_number_of_components(), 8U * count);
  EXPECT_EQ(ecs_manager.get_system<DefaultSystem>().size(), count);
}

} // namespace

TEST(EcsTest, log2)
{
  for (std::uint8_t i = 0U; i < 64U; ++i)
  {
    const auto value = std::uint64_t{1} << i;
    EXPECT_DOUBLE_EQ(rtw::ecs::details::log2(value), std::log2(value));
  }
}

TEST(EcsTest, component_basic)
{
  static_assert(std::is_standard_layout_v<Transform>);
  static_assert(std::is_trivially_copyable_v<Transform>);
  static_assert(std::is_trivially_destructible_v<Transform>);

  EXPECT_EQ(Transform::TYPE, ComponentType::TRANSFORM);
  EXPECT_EQ(Transform::COMPONENT_ID, 0U);

  EXPECT_EQ(Rigidbody::TYPE, ComponentType::RIGID_BODY);
  EXPECT_EQ(Rigidbody::COMPONENT_ID, 1U);

  EXPECT_EQ(Collider::TYPE, ComponentType::COLLIDER);
  EXPECT_EQ(Collider::COMPONENT_ID, 2U);

  EXPECT_EQ(Sprite::TYPE, ComponentType::SPRITE);
  EXPECT_EQ(Sprite::COMPONENT_ID, 3U);

  EXPECT_EQ(Mesh::TYPE, ComponentType::MESH);
  EXPECT_EQ(Mesh::COMPONENT_ID, 4U);

  EXPECT_EQ(Debug::TYPE, ComponentType::DEBUG);
  EXPECT_EQ(Debug::COMPONENT_ID, 5U);

  EXPECT_EQ(Health::TYPE, ComponentType::HEALTH);
  EXPECT_EQ(Health::COMPONENT_ID, 6U);

  EXPECT_EQ(Damage::TYPE, ComponentType::DAMAGE);
  EXPECT_EQ(Damage::COMPONENT_ID, 7U);
}

TEST(EcsTest, component_manager_add_component)
{
  ComponentManager component_manager{MAX_NUMBER_OF_ENTITIES};
  EntityManager entity_manager{MAX_NUMBER_OF_ENTITIES};

  for (std::uint32_t i = 0U; i < 10U; ++i)
  {
    const auto entity = entity_manager.create(DEFAULT_ENTITY_SIGNATURE);
    EXPECT_EQ(entity.signature, DEFAULT_ENTITY_SIGNATURE);

    expect_components_present(component_manager, entity, false);

    add_components(component_manager, entity, 42U + i);

    expect_components_present(component_manager, entity, true);

    expect_component_values(component_manager, entity, 42U + i);
  }

  EXPECT_EQ(entity_manager.size(), 10U);
  expect_component_counts(component_manager, 10U);
}

TEST(EcsTest, component_manager_destroy_component)
{
  ComponentManager component_manager{MAX_NUMBER_OF_ENTITIES};
  EntityManager entity_manager{MAX_NUMBER_OF_ENTITIES};

  std::vector<Entity> entities;
  for (std::uint32_t i = 0U; i < 10U; ++i)
  {
    const auto entity = entity_manager.create(DEFAULT_ENTITY_SIGNATURE);
    entities.push_back(entity);

    EXPECT_EQ(entity.signature, DEFAULT_ENTITY_SIGNATURE);

    expect_components_present(component_manager, entity, false);

    add_components(component_manager, entity, 42U + i);

    expect_components_present(component_manager, entity, true);

    expect_component_values(component_manager, entity, 42U + i);
  }

  expect_population(entity_manager, component_manager, 10U);

  for (const auto entity : entities)
  {
    component_manager.remove(entity);

    expect_components_present(component_manager, entity, false);

    entity_manager.destroy(entity);
  }
  entities.clear();

  expect_population(entity_manager, component_manager, 0U);

  for (std::uint32_t i = 0U; i < 10U; ++i)
  {
    const auto entity = entity_manager.create(DEFAULT_ENTITY_SIGNATURE);
    entities.push_back(entity);

    EXPECT_EQ(entity.signature, DEFAULT_ENTITY_SIGNATURE);

    expect_components_present(component_manager, entity, false);

    add_components(component_manager, entity, 442U + i);

    expect_components_present(component_manager, entity, true);

    expect_component_values(component_manager, entity, 442U + i);
  }

  expect_population(entity_manager, component_manager, 10U);
}

TEST(EcsTest, system_basic)
{
  ComponentManager component_manager{MAX_NUMBER_OF_ENTITIES};
  EntityManager entity_manager{MAX_NUMBER_OF_ENTITIES};
  SystemManager system_manager{MAX_NUMBER_OF_SYSTEMS};

  auto& system = system_manager.create<DefaultSystem>();
  EXPECT_EQ(system.get_signature(), DEFAULT_SYSTEM_SIGNATURE);

  const auto entity = entity_manager.create(DEFAULT_ENTITY_SIGNATURE);
  system.add_entity(entity);
  EXPECT_EQ(system.size(), 1U);

  component_manager.emplace<Transform>(entity, 42U);
  component_manager.emplace<Rigidbody>(entity, 43U);
  component_manager.emplace<Collider>(entity, 44U);
  component_manager.emplace<Sprite>(entity, 45U);
  component_manager.emplace<Mesh>(entity, 46U);
  component_manager.emplace<Debug>(entity, 47U);
  component_manager.emplace<Health>(entity, 48U);
  component_manager.emplace<Damage>(entity, 49U);
}

TEST(EcsTest, ecs_basic)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};
  ecs_manager.create_system<DefaultSystem>();

  std::vector<Entity> entities;
  for (std::uint32_t i = 0U; i < 10U; ++i)
  {
    const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
    entities.push_back(entity);

    EXPECT_EQ(entity.signature, DEFAULT_ENTITY_SIGNATURE);

    add_ecs_components(ecs_manager, entity, 42U + i);

    expect_ecs_component_values(ecs_manager, entity, 42U + i);
  }

  expect_population(ecs_manager, 10U);

  for (const auto entity : entities)
  {
    ecs_manager.destroy_entity(entity);
  }
  entities.clear();

  expect_population(ecs_manager, 0U);

  for (std::uint32_t i = 0U; i < 10U; ++i)
  {
    const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
    entities.push_back(entity);

    EXPECT_EQ(entity.signature, DEFAULT_ENTITY_SIGNATURE);

    add_ecs_components(ecs_manager, entity, 442U + i);

    expect_ecs_component_values(ecs_manager, entity, 442U + i);
  }

  expect_population(ecs_manager, 10U);

  auto& default_system = ecs_manager.get_system<DefaultSystem>();
  default_system.update(ecs_manager);

  for (const auto entity : default_system.get_entities())
  {
    const auto& transform = ecs_manager.get_component<Transform>(entity);
    const auto& rigidbody = ecs_manager.get_component<Rigidbody>(entity);

    EXPECT_EQ(transform.data, 42U);
    EXPECT_EQ(rigidbody.data, 24U);
  }
}

TEST(EcsTest, tagging_and_groupping)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);

  ecs_manager.tag_entity(entity, "Player");
  EXPECT_TRUE(ecs_manager.is_entity_tagged(entity, "Player"));

  ecs_manager.add_entity_to_group(entity, "Group1");
  EXPECT_TRUE(ecs_manager.is_entity_in_group(entity, "Group1"));

  ecs_manager.add_entity_to_group(entity, "Group2");
  EXPECT_TRUE(ecs_manager.is_entity_in_group(entity, "Group2"));
  EXPECT_FALSE(ecs_manager.is_entity_in_group(entity, "Group1"));

  ecs_manager.remove_entity_from_group(entity);
  EXPECT_FALSE(ecs_manager.is_entity_in_group(entity, "Group1"));
  EXPECT_FALSE(ecs_manager.is_entity_in_group(entity, "Group2"));

  ecs_manager.untag_entity(entity);
  EXPECT_FALSE(ecs_manager.is_entity_tagged(entity, "Player"));
}

TEST(EcsTest, generation_counter_validity)
{
  // Use a small entity pool to ensure index reuse
  constexpr std::size_t SMALL_POOL = 2U;
  rtw::ecs::ECSManager<ComponentType, MAX_NUMBER_OF_ENTITIES_PER_GROUP, Transform, Rigidbody, Collider, Sprite, Mesh,
                       Debug, Health, Damage>
      ecs_manager{SMALL_POOL, MAX_NUMBER_OF_SYSTEMS};

  // Create first entity (uses index 0 from free list)
  const auto entity1 = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.emplace_component<Transform>(entity1, 100U);
  EXPECT_TRUE(ecs_manager.is_entity_valid(entity1));
  EXPECT_EQ(entity1.id.index, 0U);
  EXPECT_EQ(entity1.id.generation, 0U);

  // Create second entity (uses index 1 from free list, exhausting the pool)
  const auto entity2 = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  EXPECT_EQ(entity2.id.index, 1U);
  EXPECT_EQ(entity2.id.generation, 0U);

  // Destroy first entity - its index goes to back of free list with incremented generation
  ecs_manager.destroy_entity(entity1);
  EXPECT_FALSE(ecs_manager.is_entity_valid(entity1));

  // Create third entity with DIFFERENT signature - should reuse index 0 with generation 1
  constexpr rtw::ecs::EntitySignature<ComponentType> MINIMAL_SIGNATURE{ComponentType::TRANSFORM | ComponentType::NONE};
  const auto entity3 = ecs_manager.create_entity(MINIMAL_SIGNATURE);
  EXPECT_EQ(entity3.id.index, 0U);
  EXPECT_EQ(entity3.id.generation, 1U);

  // Original entity1 handle should still be invalid (different generation)
  EXPECT_FALSE(ecs_manager.is_entity_valid(entity1));
  EXPECT_TRUE(ecs_manager.is_entity_valid(entity3));

  // They have the same index but different generations
  EXPECT_EQ(entity1.id.index, entity3.id.index);
  EXPECT_NE(entity1.id.generation, entity3.id.generation);

  // Verify signature was properly reset - entity3 should have minimal signature, not entity1's old signature
  EXPECT_EQ(entity3.signature, MINIMAL_SIGNATURE);
  EXPECT_NE(entity3.signature, DEFAULT_ENTITY_SIGNATURE);
}

TEST(EcsTest, edge_cases_double_destroy_and_double_add)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  // Create entity with a component
  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.emplace_component<Transform>(entity, 42U);
  EXPECT_EQ(ecs_manager.get_component<Transform>(entity).data, 42U);

  // Double add should preserve original value (silent no-op)
  ecs_manager.emplace_component<Transform>(entity, 999U);
  EXPECT_EQ(ecs_manager.get_component<Transform>(entity).data, 42U);

  // Destroy the entity
  ecs_manager.destroy_entity(entity);
  EXPECT_FALSE(ecs_manager.is_entity_valid(entity));
  EXPECT_EQ(ecs_manager.get_number_of_entities(), 0U);

  // Double destroy should be safe (no-op, no crash)
  ecs_manager.destroy_entity(entity);
  EXPECT_FALSE(ecs_manager.is_entity_valid(entity));
  EXPECT_EQ(ecs_manager.get_number_of_entities(), 0U);
}

TEST(EcsTest, remove_component)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.emplace_component<Transform>(entity, 42U);
  ecs_manager.emplace_component<Rigidbody>(entity, 43U);

  EXPECT_TRUE(ecs_manager.has_component<Transform>(entity));
  EXPECT_TRUE(ecs_manager.has_component<Rigidbody>(entity));
  EXPECT_EQ(ecs_manager.get_number_of_components<Transform>(), 1U);
  EXPECT_EQ(ecs_manager.get_number_of_components<Rigidbody>(), 1U);

  // Remove one component
  ecs_manager.remove_component<Transform>(entity);
  EXPECT_FALSE(ecs_manager.has_component<Transform>(entity));
  EXPECT_TRUE(ecs_manager.has_component<Rigidbody>(entity));
  EXPECT_EQ(ecs_manager.get_number_of_components<Transform>(), 0U);
  EXPECT_EQ(ecs_manager.get_number_of_components<Rigidbody>(), 1U);

  // Remove should be idempotent (removing again shouldn't crash)
  ecs_manager.remove_component<Transform>(entity);
  EXPECT_FALSE(ecs_manager.has_component<Transform>(entity));
}

TEST(EcsTest, has_component)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);

  // Initially no components
  EXPECT_FALSE(ecs_manager.has_component<Transform>(entity));
  EXPECT_FALSE(ecs_manager.has_component<Rigidbody>(entity));

  // Add one component
  ecs_manager.emplace_component<Transform>(entity, 42U);
  EXPECT_TRUE(ecs_manager.has_component<Transform>(entity));
  EXPECT_FALSE(ecs_manager.has_component<Rigidbody>(entity));

  // Add another component
  ecs_manager.emplace_component<Rigidbody>(entity, 43U);
  EXPECT_TRUE(ecs_manager.has_component<Transform>(entity));
  EXPECT_TRUE(ecs_manager.has_component<Rigidbody>(entity));
}

TEST(EcsTest, create_system_returns_reference)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  // create_system should return a reference to the created system
  auto& system = ecs_manager.create_system<DefaultSystem>();
  EXPECT_EQ(system.get_signature(), DEFAULT_SYSTEM_SIGNATURE);
  EXPECT_EQ(system.size(), 0U);

  // Add an entity and verify through the returned reference
  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.emplace_component<Transform>(entity, 42U);
  ecs_manager.emplace_component<Rigidbody>(entity, 43U);
  ecs_manager.emplace_component<Collider>(entity, 44U);
  ecs_manager.emplace_component<Sprite>(entity, 45U);
  ecs_manager.emplace_component<Mesh>(entity, 46U);
  ecs_manager.emplace_component<Debug>(entity, 47U);
  ecs_manager.emplace_component<Health>(entity, 48U);
  ecs_manager.emplace_component<Damage>(entity, 49U);

  EXPECT_EQ(system.size(), 1U);

  // Verify it's the same system as get_system returns
  auto& retrieved_system = ecs_manager.get_system<DefaultSystem>();
  EXPECT_EQ(&system, &retrieved_system);
}

TEST(EcsTest, destroy_cleans_up_tags_and_groups)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);

  // Tag and group the entity
  ecs_manager.tag_entity(entity, "Player");
  ecs_manager.add_entity_to_group(entity, "Enemies");

  EXPECT_TRUE(ecs_manager.is_entity_tagged(entity, "Player"));
  EXPECT_TRUE(ecs_manager.is_entity_in_group(entity, "Enemies"));

  // Destroy should clean up both tag and group
  ecs_manager.destroy_entity(entity);

  // Verify the entity is no longer tagged or in a group
  // (we can't directly check after destroy, but we can verify no crash occurs
  // and that creating a new entity with the same tag/group works)
  const auto new_entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.tag_entity(new_entity, "Player");
  ecs_manager.add_entity_to_group(new_entity, "Enemies");

  EXPECT_TRUE(ecs_manager.is_entity_tagged(new_entity, "Player"));
  EXPECT_TRUE(ecs_manager.is_entity_in_group(new_entity, "Enemies"));
}

TEST(EcsTest, for_each_entity_in_group)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  // Create entities and add to groups
  const auto entity1 = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  const auto entity2 = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  const auto entity3 = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);

  ecs_manager.emplace_component<Transform>(entity1, 1U);
  ecs_manager.emplace_component<Transform>(entity2, 2U);
  ecs_manager.emplace_component<Transform>(entity3, 3U);

  ecs_manager.add_entity_to_group(entity1, "GroupA");
  ecs_manager.add_entity_to_group(entity2, "GroupA");
  ecs_manager.add_entity_to_group(entity3, "GroupB");

  // Count entities in GroupA
  std::size_t count_a = 0U;
  std::uint32_t sum_a = 0U;
  struct GroupVisitor
  {
    ECSManager* manager;
    std::size_t* count;
    std::uint32_t* sum;

    void operator()(const Entity& entity) const& noexcept
    {
      ++*count;
      *sum += manager->get_component<Transform>(entity).data;
    }

    void operator()(const Entity& /*entity*/) && noexcept { ADD_FAILURE() << "Group visitors must be reused as lvalues"; }
  };
  ecs_manager.for_each_entity_in_group("GroupA", GroupVisitor{&ecs_manager, &count_a, &sum_a});

  EXPECT_EQ(count_a, 2U);
  EXPECT_EQ(sum_a, 3U); // 1 + 2

  // Count entities in GroupB
  std::size_t count_b = 0U;
  ecs_manager.for_each_entity_in_group("GroupB",
                                       [&](const Entity& entity)
                                       {
                                         ++count_b;
                                         (void)entity;
                                       });

  EXPECT_EQ(count_b, 1U);

  // Non-existent group should iterate zero times
  std::size_t count_none = 0U;
  ecs_manager.for_each_entity_in_group("NonExistent",
                                       [&](const Entity& entity)
                                       {
                                         ++count_none;
                                         (void)entity;
                                       });

  EXPECT_EQ(count_none, 0U);
}

TEST(EcsTest, get_entity_by_tag)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  // Initially no entity with tag
  EXPECT_FALSE(ecs_manager.get_entity_by_tag("Player").has_value());

  // Create and tag an entity
  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.emplace_component<Transform>(entity, 42U);
  ecs_manager.tag_entity(entity, "Player");

  // Should find the entity
  auto found = ecs_manager.get_entity_by_tag("Player");
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->id, entity.id);
  EXPECT_EQ(ecs_manager.get_component<Transform>(*found).data, 42U);

  // Different tag should not find it
  EXPECT_FALSE(ecs_manager.get_entity_by_tag("Enemy").has_value());

  // After untagging, should not find it
  ecs_manager.untag_entity(entity);
  EXPECT_FALSE(ecs_manager.get_entity_by_tag("Player").has_value());
}

TEST(EcsTest, for_each_entity_with_tag)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  ecs_manager.emplace_component<Transform>(entity, 100U);
  ecs_manager.tag_entity(entity, "Player");

  // Should iterate exactly once for the tagged entity
  std::size_t count = 0U;
  std::uint32_t data = 0U;
  ecs_manager.for_each_entity_with_tag("Player",
                                       [&](const Entity& e)
                                       {
                                         ++count;
                                         data = ecs_manager.get_component<Transform>(e).data;
                                       });

  EXPECT_EQ(count, 1U);
  EXPECT_EQ(data, 100U);

  // Non-existent tag should iterate zero times
  std::size_t count_none = 0U;
  ecs_manager.for_each_entity_with_tag("NonExistent", [&](const Entity&) { ++count_none; });
  EXPECT_EQ(count_none, 0U);
}

// --- Death tests ---

TEST(EcsTest, create_entity_when_pool_exhausted_death)
{
  constexpr std::size_t TINY_POOL = 1U;
  rtw::ecs::ECSManager<ComponentType, MAX_NUMBER_OF_ENTITIES_PER_GROUP, Transform, Rigidbody, Collider, Sprite, Mesh,
                       Debug, Health, Damage>
      ecs_manager{TINY_POOL, MAX_NUMBER_OF_SYSTEMS};

  // Exhaust the pool
  ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  EXPECT_EQ(ecs_manager.get_number_of_entities(), 1U);

  // Creating another should trigger assert
  EXPECT_DEATH(ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE), "");
}

TEST(EcsTest, get_component_missing_entity_death)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};

  const auto entity = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  // Do NOT emplace any component -- get should assert
  EXPECT_DEATH(ecs_manager.get_component<Transform>(entity), "");
}

TEST(EcsTest, system_double_create_death)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};
  ecs_manager.create_system<DefaultSystem>();

  // Creating the same system type twice should trigger assert
  EXPECT_DEATH(ecs_manager.create_system<DefaultSystem>(), "");
}

// --- Partial signature matching ---

namespace
{
constexpr inline rtw::ecs::SystemSignature<ComponentType> PARTIAL_SYSTEM_SIGNATURE{
    ComponentType::TRANSFORM | ComponentType::RIGID_BODY,
};

struct PartialSystem : public System
{
  PartialSystem() noexcept : System{PARTIAL_SYSTEM_SIGNATURE, MAX_NUMBER_OF_ENTITIES_PER_SYSTEM} {}
};

constexpr inline rtw::ecs::SystemSignature<ComponentType> PHYSICS_SYSTEM_SIGNATURE{
    ComponentType::TRANSFORM | ComponentType::RIGID_BODY,
};
constexpr inline rtw::ecs::SystemSignature<ComponentType> RENDER_SYSTEM_SIGNATURE{
    ComponentType::TRANSFORM | ComponentType::SPRITE,
};
constexpr inline rtw::ecs::SystemSignature<ComponentType> COMBAT_SYSTEM_SIGNATURE{
    ComponentType::HEALTH | ComponentType::DAMAGE,
};

struct PhysicsSystem : public System
{
  PhysicsSystem() noexcept : System{PHYSICS_SYSTEM_SIGNATURE, MAX_NUMBER_OF_ENTITIES_PER_SYSTEM} {}
};
struct RenderSystem : public System
{
  RenderSystem() noexcept : System{RENDER_SYSTEM_SIGNATURE, MAX_NUMBER_OF_ENTITIES_PER_SYSTEM} {}
};
struct CombatSystem : public System
{
  CombatSystem() noexcept : System{COMBAT_SYSTEM_SIGNATURE, MAX_NUMBER_OF_ENTITIES_PER_SYSTEM} {}
};
} // namespace

TEST(EcsTest, system_partial_signature_matching)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};
  auto& system = ecs_manager.create_system<PartialSystem>();

  // Entity with superset signature (all components) should MATCH the system
  const auto entity_full = ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  EXPECT_EQ(system.size(), 1U);

  // Entity with exact match (only TRANSFORM | RIGID_BODY) should also match
  const rtw::ecs::EntitySignature<ComponentType> exact_signature{ComponentType::TRANSFORM | ComponentType::RIGID_BODY};
  const auto entity_exact = ecs_manager.create_entity(exact_signature);
  EXPECT_EQ(system.size(), 2U);

  // Entity with subset (only TRANSFORM) should NOT match -- needs both TRANSFORM & RIGID_BODY
  const rtw::ecs::EntitySignature<ComponentType> subset_signature{ComponentType::TRANSFORM | ComponentType::TRANSFORM};
  const auto entity_subset = ecs_manager.create_entity(subset_signature);
  EXPECT_EQ(system.size(), 2U); // still 2, not 3

  // Entity with disjoint signature should NOT match
  const rtw::ecs::EntitySignature<ComponentType> disjoint_signature{ComponentType::SPRITE | ComponentType::MESH};
  const auto entity_disjoint = ecs_manager.create_entity(disjoint_signature);
  EXPECT_EQ(system.size(), 2U); // still 2

  (void)entity_full;
  (void)entity_exact;
  (void)entity_subset;
  (void)entity_disjoint;
}

// --- Multiple systems with different signatures ---

TEST(EcsTest, multiple_systems_different_signatures)
{
  ECSManager ecs_manager{MAX_NUMBER_OF_ENTITIES, MAX_NUMBER_OF_SYSTEMS};
  auto& physics = ecs_manager.create_system<PhysicsSystem>();
  auto& render = ecs_manager.create_system<RenderSystem>();
  auto& combat = ecs_manager.create_system<CombatSystem>();

  // Entity with TRANSFORM | RIGID_BODY should only be in PhysicsSystem
  const rtw::ecs::EntitySignature<ComponentType> physics_entity{ComponentType::TRANSFORM | ComponentType::RIGID_BODY};
  ecs_manager.create_entity(physics_entity);
  EXPECT_EQ(physics.size(), 1U);
  EXPECT_EQ(render.size(), 0U);
  EXPECT_EQ(combat.size(), 0U);

  // Entity with TRANSFORM | SPRITE should only be in RenderSystem
  const rtw::ecs::EntitySignature<ComponentType> render_entity{ComponentType::TRANSFORM | ComponentType::SPRITE};
  ecs_manager.create_entity(render_entity);
  EXPECT_EQ(physics.size(), 1U);
  EXPECT_EQ(render.size(), 1U);
  EXPECT_EQ(combat.size(), 0U);

  // Entity with HEALTH | DAMAGE should only be in CombatSystem
  const rtw::ecs::EntitySignature<ComponentType> combat_entity{ComponentType::HEALTH | ComponentType::DAMAGE};
  ecs_manager.create_entity(combat_entity);
  EXPECT_EQ(physics.size(), 1U);
  EXPECT_EQ(render.size(), 1U);
  EXPECT_EQ(combat.size(), 1U);

  // Entity with ALL components should be in ALL systems
  ecs_manager.create_entity(DEFAULT_ENTITY_SIGNATURE);
  EXPECT_EQ(physics.size(), 2U);
  EXPECT_EQ(render.size(), 2U);
  EXPECT_EQ(combat.size(), 2U);

  // Entity with empty signature should be in no system
  const rtw::ecs::EntitySignature<ComponentType> empty_signature{};
  ecs_manager.create_entity(empty_signature);
  EXPECT_EQ(physics.size(), 2U);
  EXPECT_EQ(render.size(), 2U);
  EXPECT_EQ(combat.size(), 2U);
}
