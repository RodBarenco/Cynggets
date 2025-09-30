#pragma once
// Simple, efficient ECS suitable for prototyping and easy to extend.
// Uses contiguous component storages (sparse-set like) per component type.

#include <vector>
#include <unordered_map>
#include <typeindex>
#include <type_traits>
#include <memory> 
#include <cassert>
#include <utility> // Para std::move

#include "genome.h"

struct NN; // <--- OK: Forward declaration

namespace ecs {
    using Entity = uint32_t;
    constexpr Entity INVALID_ENTITY = 0;

    // Basic components used by the skeleton
    struct CompPosition { float x = 0.f, y = 0.f; };
    struct CompVelocity { float vx = 0.f, vy = 0.f; };
    struct CompEnergy   { float value = 0.f; };
    struct CompGenome   { Genome g; std::unique_ptr<NN> nn; }; 

    // Internal: a component storage for T
    template<typename T>
    class ComponentStorage {
    public:
        // CORREÇÃO 1: Aceita o componente para movimentação (T&&)
        void add(Entity e, T&& comp) {
            assert(e != INVALID_ENTITY);
            if (entityToIndex.find(e) != entityToIndex.end()) return; // already exists
            size_t idx = data.size();
            // CORREÇÃO 1.1: Move o componente para o vector
            data.push_back(std::move(comp)); 
            entities.push_back(e);
            entityToIndex[e] = idx;
        }

        bool has(Entity e) const { return entityToIndex.find(e) != entityToIndex.end(); }

        void remove(Entity e) {
            auto it = entityToIndex.find(e);
            if (it == entityToIndex.end()) return;
            size_t idx = it->second;
            size_t last = data.size()-1;
            if (idx != last) {
                // CORREÇÃO 2: Usa std::move para a atribuição
                // Isso resolve o erro de função de cópia deletada para CompGenome
                data[idx] = std::move(data[last]); 
                Entity movedE = entities[last];
                entities[idx] = movedE;
                entityToIndex[movedE] = idx;
            }
            data.pop_back(); entities.pop_back(); entityToIndex.erase(it);
        }

        T* get(Entity e) {
            auto it = entityToIndex.find(e);
            if (it == entityToIndex.end()) return nullptr;
            return &data[it->second];
        }

        const std::vector<T>& rawData() const { return data; }
        const std::vector<Entity>& rawEntities() const { return entities; }

    private:
        std::vector<T> data;
        std::vector<Entity> entities;
        std::unordered_map<Entity, size_t> entityToIndex;
    };

    // The World/Registry
    class World {
    public:
        World() : nextEntity(1) {}

        Entity create() { Entity e = nextEntity++; entities.push_back(e); return e; }

        template<typename C, typename... Args>
        void addComponent(Entity e, Args&&... args) {
            // CORREÇÃO 1.2: Usa std::move para passar o objeto temporário para add()
            getStorage<C>()->add(e, C{std::forward<Args>(args)...});
        }

        template<typename C>
        bool hasComponent(Entity e) {
            return getStorage<C>()->has(e);
        }

        template<typename C>
        C* getComponent(Entity e) {
            return getStorage<C>()->get(e);
        }

        template<typename C>
        void removeComponent(Entity e) { getStorage<C>()->remove(e); }

        // Iterate over entities that have component C and call fn(Entity, C&)
        template<typename C, typename Fn>
        void each(Fn&& fn) {
            auto* stor = getStorage<C>();
            auto const& ents = stor->rawEntities();
            auto& data = stor->rawData();
            for (size_t i = 0; i < ents.size(); ++i) {
                fn(ents[i], const_cast<C&>(data[i]));
            }
        }

        // Multi-component iteration (two components): call fn(Entity, A&, B&)
        template<typename A, typename B, typename Fn>
        void each(Fn&& fn) {
            auto* sa = getStorage<A>();
            auto* sb = getStorage<B>();
            auto const& entsA = sa->rawEntities();
            auto const& entsB = sb->rawEntities();
            // iterate over smaller set and lookup in other
            if (entsA.size() <= entsB.size()) {
                for (size_t i=0;i<entsA.size();++i) {
                    Entity e = entsA[i];
                    auto* a = sa->get(e);
                    auto* b = sb->get(e);
                    if (b) fn(e, *a, *b);
                }
            } else {
                for (size_t i=0;i<entsB.size();++i) {
                    Entity e = entsB[i];
                    auto* a = sa->get(e);
                    auto* b = sb->get(e);
                    if (a) fn(e, *a, *b);
                }
            }
        }

        void updateSystems(float dt) { (void)dt; }

    private:
        Entity nextEntity;
        std::vector<Entity> entities;

        // type-erased storage map
        std::unordered_map<std::type_index, std::shared_ptr<void>> storages;

        template<typename C>
        ComponentStorage<C>* getStorage() {
            std::type_index ti(typeid(C));
            auto it = storages.find(ti);
            if (it == storages.end()) {
                auto stor = std::make_shared<ComponentStorage<C>>();
                storages[ti] = stor;
                return reinterpret_cast<ComponentStorage<C>*>(stor.get());
            }
            return reinterpret_cast<ComponentStorage<C>*>(it->second.get());
        }
    };
}