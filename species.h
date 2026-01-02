#pragma once
#include <string>
#include <cmath>
#include <vector>
#include <SFML/Graphics.hpp>
#include "boid.h"

struct SpeciesParam{
    float avoid_radius;
    float unite_radius;
    float align_radius;
    float max_speed;
    sf::Color color;
};

struct weightParam{
    float avoid_weight;
    float unite_weight;
    float align_weight;
};

class Species{
    public:
        Species(): species_count(0) {}

        void setWeightParam(int i, int j, const weightParam& param){
            weight_matrix[i][j] = param;
        }
        void setSpeciesParam(int i, const SpeciesParam& param){
            species_params[i] = param;
        }

        const weightParam& getWeightParam(int i, int j){
            return weight_matrix[i][j];
        }
        const SpeciesParam& getSpeciesParam(int i){
            return species_params[i];
        }
        int getCount() const {
            return species_count;
        }
        SpeciesParam& getSpeciesParamRef(int i) {
            return species_params[i];
        }
        weightParam& getWeightParamRef(int i, int j) {
            return weight_matrix[i][j];
        }

        void addSpecies(const SpeciesParam& param, const weightParam& self_weight){
            species_params.push_back(param);
            
            for(auto& row : weight_matrix){
                row.push_back({1.0f, 1.0f, 1.0f}); 
            }

            std::vector<weightParam> new_row;
            new_row.reserve(species_count + 1);
            for(int i=0; i < species_count; ++i) {
                new_row.push_back({1.0f, 1.0f, 1.0f});
            }
            new_row.push_back(self_weight); // 自分自身への重みを適用

            weight_matrix.push_back(new_row);
            species_count++;
        }

        void removeSpecies(int index) {
            if (index < 0 || index >= species_count) return;

            species_params.erase(species_params.begin() + index);

            // 行削除
            weight_matrix.erase(weight_matrix.begin() + index);
            // 列削除
            for (auto& row : weight_matrix) {
                row.erase(row.begin() + index);
            }
            --species_count;
        }
    private:
        int species_count;
        std::vector<std::vector<weightParam>> weight_matrix;
        std::vector<SpeciesParam> species_params;
};