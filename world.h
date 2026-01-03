#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>
#include <SFML/System/Vector2.hpp>
#include "species.h"
#include "boid.h"
#include "grid.h"

class World{
    public:

        World(int w, int h)
            : world_width(w), world_height(h), species(), grid(w, h, 50) {}

        std::vector<int> getWorldSize() const {
            return {world_width, world_height};
        }

        std::vector<Boid>& getBoidList() {
            return boid_list;
        }
        const std::vector<Boid>& getBoidList() const {
            return boid_list;
        }

        Species& getSpecies() {
            return species;
        }
        const Species& getSpecies() const {
            return species;
        }

        void addBoid(const Boid& boid){
            boid_list.push_back(boid);
        }
        void addBoidsFromSpecies(int species_id, int count){
            const SpeciesParam& params = species.getSpeciesParam(species_id);
            for(int i = 0; i < count; ++i){
                sf::Vector2f position{
                    static_cast<float>(std::rand() % world_width),
                    static_cast<float>(std::rand() % world_height)
                };
                sf::Vector2f velocity{
                    (static_cast<float>(std::rand() % 100) / 100.0f - 0.5f) * params.max_speed,
                    (static_cast<float>(std::rand() % 100) / 100.0f - 0.5f) * params.max_speed
                };
                boid_list.emplace_back(position, velocity, species_id);
            }
        }

        // デフォルトパラメータの種を追加し、指定数の Boid を生成
        void addDefaultSpecies(int boid_count) {
            int idx = species.getCount();

            SpeciesParam param;
            // 「普通の Boids」っぽい挙動用の初期値
            param.avoid_radius = 12.0f;   // 近距離の分離
            param.align_radius = 35.0f;   // 中距離の整列
            param.unite_radius = 60.0f;   // 遠距離の結合
            param.max_speed    = 2.0f;

            static const sf::Color palette[] = {
                sf::Color::Green, sf::Color::Red,   sf::Color::Blue,
                sf::Color::Yellow, sf::Color::Cyan, sf::Color::Magenta
            };
            constexpr int palette_size = sizeof(palette) / sizeof(palette[0]);
            param.color = palette[idx % palette_size];

            // 分離 > 結合 > 整列 の強さ（自己ループ用）
            param.self_weight = {1.5f, 0.25f, 0.05f};

            species.addSpecies(param);
            addBoidsFromSpecies(idx, boid_count);
        }

        // 種を削除し、対応する Boid も削除＆ID を詰める
        void removeSpecies(int index) {
            if (index < 0 || index >= species.getCount()) return;

            boid_list.erase(
                std::remove_if(
                    boid_list.begin(),
                    boid_list.end(),
                    [index](const Boid& b) { return b.getSpeciesID() == index; }),
                boid_list.end()
            );

            for (auto& b : boid_list) {
                int id = b.getSpeciesID();
                if (id > index) {
                    b.setSpeciesID(id - 1);
                }
            }

            species.removeSpecies(index);
        }

        // 全ての種と Boid を削除（プリセット読み込み用）
        void clearAll() {
            boid_list.clear();
            next_boid_list.clear();
            species.clear();
        }

        // 全ての Boid の位置をランダムに再配置（速度・種IDは保持）
        void randomizeBoidPositions() {
            for (auto& b : boid_list) {
                sf::Vector2f position{
                    static_cast<float>(std::rand() % world_width),
                    static_cast<float>(std::rand() % world_height)
                };
                b.setPosition(position);
            }
        }

        // 指定した種に属する Boid 数を取得
        int getBoidCountForSpecies(int species_id) const {
            if (species_id < 0 || species_id >= species.getCount()) return 0;
            int cnt = 0;
            for (const auto& b : boid_list) {
                if (b.getSpeciesID() == species_id) ++cnt;
            }
            return cnt;
        }

        // 指定した種の Boid 数を変更し、変更があれば全 Boid の位置をランダムに再配置
        void setBoidCountForSpecies(int species_id, int new_count) {
            if (species_id < 0 || species_id >= species.getCount() || new_count < 0) return;

            int current = getBoidCountForSpecies(species_id);
            if (new_count == current) return;

            if (new_count < current) {
                int to_remove = current - new_count;
                for (auto it = boid_list.begin(); it != boid_list.end() && to_remove > 0; ) {
                    if (it->getSpeciesID() == species_id) {
                        it = boid_list.erase(it);
                        --to_remove;
                    } else {
                        ++it;
                    }
                }
            } else {
                int to_add = new_count - current;
                addBoidsFromSpecies(species_id, to_add);
            }

            // 個体数変更後に全個体の位置をリセット
            randomizeBoidPositions();
        }

        float getDt() const { return dt; }
        void setDt(float new_dt) { dt = new_dt; }

        void ProgressOneStep(){
            grid.clearGrid();
            for(auto& boid : boid_list){
                grid.putBoidInGrid(&boid);
            }
            next_boid_list.clear();
            next_boid_list.reserve(boid_list.size());
            for(auto& boid : boid_list){
                int speciesid = boid.getSpeciesID();
                SpeciesParam param = species.getSpeciesParam(speciesid);
                float max_r = std::max({param.avoid_radius, param.unite_radius, param.align_radius});
                std::vector<Boid*> neighbor_boids = grid.getBoidsInRadius(boid, max_r);

                sf::Vector2f avoid_vec{0.0f, 0.0f};
                sf::Vector2f unite_vec{0.0f, 0.0f};
                sf::Vector2f align_vec{0.0f, 0.0f};
                int unite_count = 0;
                int align_count = 0;
                const sf::Vector2f& self_pos = boid.getPosition();
                const sf::Vector2f& self_vel = boid.getVelocity();

                for(const auto* other_boid : neighbor_boids){
                    sf::Vector2f diff = other_boid->getPosition() - self_pos;
                    float dist_sq = diff.x * diff.x + diff.y * diff.y;
                    // float dist = std::sqrt(dist_sq);
                    int other_speciesid = other_boid->getSpeciesID();
                    weightParam weights = species.getWeightParam(speciesid, other_speciesid);
                    if(dist_sq < param.avoid_radius * param.avoid_radius){
                        float inv = 1.0f / (dist_sq + 1e-6f);
                        avoid_vec -= diff * (inv * weights.avoid_weight);
                    }
                    if(dist_sq < param.unite_radius * param.unite_radius){
                        unite_vec += diff * weights.unite_weight;
                        ++unite_count;
                    }
                    if(dist_sq < param.align_radius * param.align_radius){
                        align_vec += (other_boid->getVelocity() - self_vel) * weights.align_weight;
                        ++align_count;
                    }
                }
                if(unite_count > 0){
                    unite_vec /= static_cast<float>(unite_count);
                }
                if(align_count > 0){
                    align_vec /= static_cast<float>(align_count);
                }

                sf::Vector2f new_velocity = self_vel + avoid_vec + unite_vec + align_vec;
                float speed_sq = new_velocity.x * new_velocity.x + new_velocity.y * new_velocity.y;
                float max_speed = param.max_speed;
                if(speed_sq > max_speed * max_speed){
                    float inv_len = max_speed / std::sqrt(speed_sq);
                    new_velocity *= inv_len;
                }

                Boid newboid = boid;
                newboid.setVelocity(new_velocity);
                newboid.move(dt);
                sf::Vector2f pos = newboid.getPosition();
                if(pos.x < 0) pos.x += world_width;
                if(pos.x >= world_width) pos.x -= world_width;
                if(pos.y < 0) pos.y += world_height;
                if(pos.y >= world_height) pos.y -= world_height;
                newboid.setPosition(pos);
                next_boid_list.push_back(newboid);
            }
            boid_list = next_boid_list;
        }

    private:
        int world_width;
        int world_height;
        Species species;
        std::vector<Boid> boid_list;
        std::vector<Boid> next_boid_list;
        Grid grid;
        float dt = 1.0f;
};