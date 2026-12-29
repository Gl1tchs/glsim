#pragma once

#include "asset/asset_manager.h"

namespace glsim {

inline constexpr uint32_t MAX_COMPONENTS = 32;

// first 32 bits is index and last 32 bits are version
typedef uint64_t Entity;

typedef std::bitset<MAX_COMPONENTS> ComponentMask;

struct EntityDescriptor {
	Entity id;
	ComponentMask mask;
};

typedef std::vector<EntityDescriptor> EntityContainer;

constexpr inline Entity create_entity_id(uint32_t index, uint32_t version) {
	return ((Entity)index << 32) | version;
}

constexpr inline uint32_t get_entity_index(Entity entity) { return entity >> 32; }

constexpr inline uint32_t get_entity_version(Entity entity) {
	// this conversion will lose the top 32 bits
	return (uint32_t)entity;
}

constexpr inline bool is_entity_valid(Entity entity) { return (entity >> 32) != UINT32_MAX; }

inline uint32_t s_component_counter = 0;

// returns different id for different component types
template <class T> inline uint32_t get_component_id() {
	static uint32_t s_component_id = s_component_counter++;
	return s_component_id;
}

inline constexpr Entity INVALID_ENTITY_ID = create_entity_id(UINT32_MAX, 0);

/**
 * Paged component pool for fast lookups with proper non-trivial lifecycle support
 */
class ComponentPool {
public:
	using DestructorFn = void (*)(void*);
	using CopyConstructFn = void (*)(void*, const void*);

	static constexpr size_t PAGE_SIZE = 1024;

	ComponentPool(size_t element_size, DestructorFn destructor = nullptr,
			CopyConstructFn copy_construct = nullptr);
	~ComponentPool();

	ComponentPool(const ComponentPool& other);
	ComponentPool& operator=(const ComponentPool&) = delete;

	size_t get_size() const;

	void* get(size_t idx);
	const void* get(size_t idx) const;

	void destroy(size_t idx);

	template <std::default_initializable T> T* add(uint32_t idx);

	template <typename T> static std::shared_ptr<ComponentPool> create();

private:
	struct Page {
		std::unique_ptr<uint8_t[]> data;
		std::bitset<PAGE_SIZE> occupied;
	};

	std::vector<Page> _pages;
	size_t _element_size = 0;
	DestructorFn _destructor = nullptr;
	CopyConstructFn _copy_construct = nullptr;
};

template <typename... TComponents> class SceneView {
public:
	SceneView(EntityContainer* entities);

	class Iterator {
	public:
		Iterator(EntityContainer* entities, uint32_t index, ComponentMask mask, bool all);

		Entity operator*() const;

		bool operator==(const Iterator& other) const;

		bool operator!=(const Iterator& other) const;

		Iterator operator++();

	private:
		bool _is_index_valid();

	private:
		EntityContainer* _entities;
		uint32_t _index;
		ComponentMask _mask;
		bool _all = false;
	};

	const Iterator begin() const;

	const Iterator end() const;

private:
	EntityContainer* _entities = nullptr;
	ComponentMask _component_mask;
	bool _all = false;
};

/**
 * Container of entities and components assigned to them.
 */
class Registry {
public:
	virtual ~Registry();

	void clear();

	void copy_to(Registry& dest);

	/**
	 * Create new entity instance on the scene
	 */
	Entity spawn();

	/**
	 * Find out whether the entity is valid or not
	 */
	bool is_valid(Entity entity) const;

	/**
	 * Removes entity from the scene and increments
	 * version
	 */
	void despawn(Entity entity);

	/**
	 * Sets component mask of the component_id
	 */
	bool assign_id(Entity entity, uint32_t component_id);

	bool remove(Entity entity, uint32_t component_id);

	bool has(Entity entity, uint32_t component_id) const;

	/**
	 * Assigns specified component to the entity
	 */
	template <typename T> T* assign(Entity entity);

	/**
	 * Assigns given components to the entity
	 */
	template <typename... TComponents> std::tuple<TComponents*...> assign_many(Entity entity);

	/**
	 * Remove specified component from the entity
	 */
	template <typename T> bool remove(Entity entity);

	/**
	 * Remove specified components from the entity
	 */
	template <typename... TComponents> void remove_many(Entity entity);

	/**
	 * Get specified component from the entity
	 */
	template <typename T> T* get(Entity entity);

	/**
	 * Get specified components from the entity
	 */
	template <typename... TComponents> std::tuple<TComponents*...> get_many(Entity entity);

	/**
	 * Find out whether an entity has the specified components
	 */
	template <typename... TComponents> bool has(Entity entity) const;

	/**
	 * Get entities with specified components,
	 * if no component provided it will return all
	 * of the entities
	 */
	template <typename... TComponents> SceneView<TComponents...> view();

	AssetManager& get_asset_manager();

private:
	uint32_t _entity_counter = 0;
	EntityContainer _entities;
	std::queue<uint32_t> _free_indices;
	std::vector<std::shared_ptr<ComponentPool>> _component_pools;

	AssetManager _asset_manager;
};

} //namespace glsim

#include "core/registry.inl"
