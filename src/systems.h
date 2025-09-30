#pragma once
#include "ecs.h"
#include "genome.h"
#include "nn.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>

namespace systems {

    // Simple food entity creation: each food is an entity with position and energy store
    void spawnRandomFood(ecs::World &w, int count, float width, float height) {
        for (int i=0;i<count;++i) {
            auto e = w.create();
            float x = (float)(rand() % (int)width);
            float y = (float)(rand() % (int)height);
            // CORRIGIDO: Passando x, y diretamente (sem as chaves {})
            w.addComponent<ecs::CompPosition>(e, x, y);
            w.addComponent<ecs::CompEnergy>(e, 20.0f); // energy available in food
        }
    }

    // Tick-based spawn: small prob per tick
    void spawnFoodTick(ecs::World &w, float dt, float spawnProbPerTick, float width, float height) {
        float r = (rand()/(float)RAND_MAX);
        if (r < spawnProbPerTick) {
            spawnRandomFood(w, 1, width, height);
        }
    }

    // sensingSystem: for each cyngget, fill a small input vector based on nearest food etc.
    void sensingSystem(ecs::World &w) {
        // We'll store temporary inputs into CompGenome::nn buffers (not ideal but simple)
        w.each<ecs::CompGenome, ecs::CompPosition>([&](ecs::Entity id, ecs::CompGenome &cg, ecs::CompPosition &pos){
            // find nearest food (brute force)
            float bestDist = 1e9f; ecs::Entity bestFood = 0; ecs::CompPosition *bestPos = nullptr; ecs::CompEnergy *bestE = nullptr;
            w.each<ecs::CompEnergy, ecs::CompPosition>([&](ecs::Entity fe, ecs::CompEnergy &feE, ecs::CompPosition &feP){
                // assume foods are those that have energy and do not have a genome component
                if (w.hasComponent<ecs::CompGenome>(fe)) return; // skip cynggets
                float dx = feP.x - pos.x; float dy = feP.y - pos.y;
                float d2 = dx*dx + dy*dy;
                if (d2 < bestDist) { bestDist = d2; bestFood = fe; bestPos = &feP; bestE = &feE; }
            });
            // fill an input array in cg.nn.buffers[0] temporarily (we'll create a small array here)
            float inputs[8] = {0};
            if (bestPos) {
                float dx = bestPos->x - pos.x; float dy = bestPos->y - pos.y; float dist = std::sqrt(bestDist) + 1e-6f;
                inputs[0] = dx / (dist); // direction x
                inputs[1] = dy / (dist); // direction y
                inputs[2] = 1.0f / (1.0f + dist); // proximity
                inputs[3] = bestE ? bestE->value / 50.0f : 0.0f; // food energy
            }
            // hunger
            inputs[4] = cg.g.size() > 0 ? (1.0f - (/*energy influence placeholder*/0.0f)) : 0.0f;
            // random desire
            inputs[5] = (rand()/(float)RAND_MAX) * 0.1f;
            // placeholder audio/tacto
            inputs[6] = (float)cg.g.tacto() / 63.0f;
            inputs[7] = (float)cg.g.audio() / 63.0f;

            // store inputs into first buffer to be consumed by neuralSystem
            // We'll copy into a reserved input area on the NN if we had one; instead store in genome hex (hack)
            // For now attach a simple field: we'll compute NN immediately in neuralSystem using same sensing logic.
            (void)inputs;
        });
    }

    // neuralSystem: produce outputs and write to a transient per-entity command (velocity, eat/repro flags)
    void neuralSystem(ecs::World &w) {
        // For each entity with genome and position
        w.each<ecs::CompGenome, ecs::CompPosition>([&](ecs::Entity id, ecs::CompGenome &cg, ecs::CompPosition &pos){
            // Build inputs again (same as sensing for simplicity)
            float inputs[8] = {0};
            float bestDist = 1e9f; ecs::CompPosition *bestPos = nullptr; ecs::CompEnergy *bestE = nullptr; ecs::Entity bestFood = 0;
            w.each<ecs::CompEnergy, ecs::CompPosition>([&](ecs::Entity fe, ecs::CompEnergy &feE, ecs::CompPosition &feP){
                if (w.hasComponent<ecs::CompGenome>(fe)) return; // skip cynggets
                float dx = feP.x - pos.x; float dy = feP.y - pos.y;
                float d2 = dx*dx + dy*dy;
                if (d2 < bestDist) { bestDist = d2; bestFood = fe; bestPos = &feP; bestE = &feE; }
            });
            if (bestPos) {
                float dx = bestPos->x - pos.x; float dy = bestPos->y - pos.y; float dist = std::sqrt(bestDist) + 1e-6f;
                inputs[0] = dx / dist; inputs[1] = dy / dist; inputs[2] = 1.0f / (1.0f + dist);
                inputs[3] = bestE ? bestE->value / 50.0f : 0.0f;
            }
            inputs[4] = 0.0f; // hunger placeholder
            inputs[5] = (rand()/(float)RAND_MAX) * 0.1f;
            inputs[6] = (float)cg.g.tacto() / 63.0f;
            inputs[7] = (float)cg.g.audio() / 63.0f;

            float outputs[4];
            // CORRIGIDO: Agora usa '->' pois 'nn' é um std::unique_ptr
            if (cg.nn) cg.nn->forward(inputs, outputs); 

            // apply to velocity component
            auto *vel = w.getComponent<ecs::CompVelocity>(id);
            if (vel) {
                float maxSpeed = std::max(0.1f, (float)cg.g.speed() / 10.0f);
                vel->vx = outputs[0] * maxSpeed;
                vel->vy = outputs[1] * maxSpeed;
            }
            // store desire to eat/reproduce into genome metadata? For now we directly effect in feeding/repro systems
            // We'll use energy thresholds in reproduction system.
        });
    }

    void movementSystem(ecs::World &w, float dt) {
        w.each<ecs::CompPosition, ecs::CompVelocity>([&](ecs::Entity id, ecs::CompPosition &p, ecs::CompVelocity &v){
            p.x += v.vx * dt * 60.0f; // scaled to tick
            p.y += v.vy * dt * 60.0f;
        });
    }

    void metabolismSystem(ecs::World &w, float dt) {
        w.each<ecs::CompEnergy, ecs::CompGenome>([&](ecs::Entity id, ecs::CompEnergy &e, ecs::CompGenome &cg){
            // base metabolic cost depends on size
            float sizeFactor = (float)cg.g.size() / 20.0f;
            float cost = 0.1f * sizeFactor * dt * 60.0f;
            e.value -= cost;
            // death if energy <= 0
            if (e.value <= 0.0f) {
                w.removeComponent<ecs::CompGenome>(id);
                w.removeComponent<ecs::CompPosition>(id);
                w.removeComponent<ecs::CompVelocity>(id);
                w.removeComponent<ecs::CompEnergy>(id);
            }
        });
    }

    void feedingSystem(ecs::World &w) {
        // for each cyngget, check nearest food and consume small amount if close
        w.each<ecs::CompGenome, ecs::CompPosition>([&](ecs::Entity id, ecs::CompGenome &cg, ecs::CompPosition &pos){
            ecs::CompEnergy *energy = w.getComponent<ecs::CompEnergy>(id);
            if (!energy) return; // Cyngget deve ter CompEnergy

            ecs::Entity bestFood = 0; ecs::CompPosition *bestPos = nullptr; ecs::CompEnergy *bestE = nullptr;
            w.each<ecs::CompEnergy, ecs::CompPosition>([&](ecs::Entity fe, ecs::CompEnergy &feE, ecs::CompPosition &feP){
                if (w.hasComponent<ecs::CompGenome>(fe)) return; // skip cynggets
                float dx = feP.x - pos.x; float dy = feP.y - pos.y;
                float d2 = dx*dx + dy*dy;
                if (d2 < 25.0f) { // check if within a small radius (e.g., 5.0 units)
                    bestFood = fe; bestPos = &feP; bestE = &feE;
                }
            });

            if (bestFood != 0) {
                // Consume 5.0 energy from the food
                float consumed = std::min(5.0f, bestE->value);
                energy->value += consumed;
                bestE->value -= consumed;

                // Remove food if depleted
                if (bestE->value <= 0.0f) {
                    w.removeComponent<ecs::CompEnergy>(bestFood);
                    w.removeComponent<ecs::CompPosition>(bestFood);
                }
            }
        });
    }
}