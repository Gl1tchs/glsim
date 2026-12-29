#include "core/registry.h"

namespace glsim {

ComponentPool::ComponentPool(
		size_t element_size, DestructorFn destructor, CopyConstructFn copy_construct) :
		_element_size(element_size), _destructor(destructor), _copy_construct(copy_construct) {}

ComponentPool::~ComponentPool() {
	if (_destructor) {
		for (auto& page : _pages) {
			if (!page.data) {
				continue;
			}
			for (size_t i = 0; i < PAGE_SIZE; ++i) {
				if (page.occupied.test(i)) {
					_destructor(page.data.get() + (i * _element_size));
				}
			}
		}
	}
}

ComponentPool::ComponentPool(const ComponentPool& other) :
		_element_size(other._element_size),
		_destructor(other._destructor),
		_copy_construct(other._copy_construct) {
	_pages.resize(other._pages.size());
	for (size_t p = 0; p < other._pages.size(); ++p) {
		const auto& src_page = other._pages[p];
		if (!src_page.data) {
			continue;
		}

		auto& dst_page = _pages[p];
		dst_page.data = std::make_unique<uint8_t[]>(PAGE_SIZE * _element_size);
		dst_page.occupied = src_page.occupied;

		if (_copy_construct) {
			for (size_t i = 0; i < PAGE_SIZE; ++i) {
				if (src_page.occupied.test(i)) {
					_copy_construct(dst_page.data.get() + (i * _element_size),
							src_page.data.get() + (i * _element_size));
				}
			}
		} else {
			std::memcpy(dst_page.data.get(), src_page.data.get(), PAGE_SIZE * _element_size);
		}
	}
}

size_t ComponentPool::get_size() const { return _element_size; }

void* ComponentPool::get(size_t idx) {
	const size_t page_idx = idx / PAGE_SIZE;
	const size_t offset = idx % PAGE_SIZE;

	if (page_idx >= _pages.size() || !_pages[page_idx].data) {
		return nullptr;
	}

	return _pages[page_idx].data.get() + (offset * _element_size);
}

const void* ComponentPool::get(size_t idx) const {
	const size_t page_idx = idx / PAGE_SIZE;
	const size_t offset = idx % PAGE_SIZE;

	if (page_idx >= _pages.size() || !_pages[page_idx].data) {
		return nullptr;
	}

	return _pages[page_idx].data.get() + (offset * _element_size);
}

void ComponentPool::destroy(size_t idx) {
	const size_t page_idx = idx / PAGE_SIZE;
	const size_t offset = idx % PAGE_SIZE;

	if (page_idx >= _pages.size() || !_pages[page_idx].data) {
		return;
	}

	if (_pages[page_idx].occupied.test(offset)) {
		if (_destructor) {
			_destructor(_pages[page_idx].data.get() + (offset * _element_size));
		}
		_pages[page_idx].occupied.reset(offset);
	}
}

Registry::~Registry() { clear(); }

void Registry::clear() {
	// Clear all data (ComponentPool destructors destroy occupied slots)
	_component_pools.clear();
	_entities.clear();
	_free_indices = {};
	_entity_counter = 0;
}

void Registry::copy_to(Registry& dest) {
	dest.clear();

	// Copy trivial data
	dest._entity_counter = _entity_counter;
	dest._free_indices = _free_indices;
	dest._entities = _entities; // This copies versions and component masks

	// Prepare destination pools
	dest._component_pools.resize(_component_pools.size(), nullptr);

	// Iterate all pools and copy component data
	for (size_t comid = 0; comid < _component_pools.size(); comid++) {
		if (_component_pools[comid] == nullptr) {
			continue; // This component type isn't used
		}

		// Copy the components
		const auto& old_pool = _component_pools[comid];
		dest._component_pools[comid] = std::make_shared<ComponentPool>(*old_pool);
	}
}

Entity Registry::spawn() {
	if (!_free_indices.empty()) {
		uint32_t new_idx = _free_indices.front();
		_free_indices.pop();

		Entity new_id = create_entity_id(new_idx, get_entity_version(_entities[new_idx].id));

		_entities[new_idx].id = new_id;

		return new_id;
	}

	_entities.push_back({ create_entity_id(_entities.size(), 0), ComponentMask() });

	return _entities.back().id;
}

bool Registry::is_valid(Entity entity) const {
	if (get_entity_index(entity) >= _entities.size()) {
		return false;
	}

	return _entities[get_entity_index(entity)].id == entity;
}

void Registry::despawn(Entity entity) {
	if (!is_valid(entity)) {
		return;
	}

	const uint32_t entity_idx = get_entity_index(entity);

	// Destroy all active components belonging to this entity
	const ComponentMask& mask = _entities[entity_idx].mask;
	for (size_t component_id = 0; component_id < _component_pools.size(); ++component_id) {
		if (mask.test(component_id) && _component_pools[component_id]) {
			_component_pools[component_id]->destroy(entity_idx);
		}
	}

	Entity new_entity_id = create_entity_id(UINT32_MAX, get_entity_version(entity) + 1);

	_entities[entity_idx].id = new_entity_id;
	_entities[entity_idx].mask.reset();

	_free_indices.push(entity_idx);
}

bool Registry::assign_id(Entity entity, uint32_t component_id) {
	if (!is_valid(entity)) {
		return false;
	}

	_entities[get_entity_index(entity)].mask.set(component_id);

	return true;
}

bool Registry::remove(Entity entity, uint32_t component_id) {
	if (!is_valid(entity)) {
		return false;
	}

	const uint32_t entity_idx = get_entity_index(entity);

	if (_entities[entity_idx].mask.test(component_id)) {
		if (component_id < _component_pools.size() && _component_pools[component_id]) {
			_component_pools[component_id]->destroy(entity_idx);
		}
		_entities[entity_idx].mask.reset(component_id);
	}

	return true;
}

bool Registry::has(Entity entity, uint32_t component_id) const {
	if (!is_valid(entity)) {
		return false;
	}

	return _entities[get_entity_index(entity)].mask.test(component_id);
}

AssetManager& Registry::get_asset_manager() { return _asset_manager; }

} //namespace glsim
