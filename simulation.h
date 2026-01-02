#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include "world.h"
#include "grid.h"
#include "imgui/imgui.h"
#include "imgui-sfml/imgui-SFML.h"
#include "gui_manager.h"

class Simulation {
    public:
        Simulation(int sim_w, int sim_h, int gui_w) 
            : sim_width(sim_w), sim_height(sim_h), gui_width(gui_w) {}

        std::vector<int> getWindowSize() const {
            return {sim_width, sim_height};
        }

        void run() {
            World world(sim_width, sim_height);

            SpeciesParam species1_params = {
                12.0f,              // avoid_radius
                60.0f,              // unite_radius (cohesion)
                35.0f,              // align_radius
                2.0f,               // max_speed
                sf::Color::Red      // color
            };
            weightParam species1_weights = {
                1.5f,   // avoid_weight
                0.25f,  // unite_weight
                0.05f   // align_weight
            };
            world.getSpecies().addSpecies(species1_params, species1_weights);

            world.addBoidsFromSpecies(0, 150);
            //end temp
            
            sf::RenderWindow window(sf::VideoMode(sim_width + gui_width, sim_height), "Simulation");
            window.setFramerateLimit(60);
            sf::CircleShape boid_shape(3.0f);
            boid_shape.setOrigin(3.0f, 3.0f);

            //GUI
            if (!ImGui::SFML::Init(window)) return;
            sf::Clock deltaClock;

            while (window.isOpen()){
                sf::Event event;
                while (window.pollEvent(event))
                {
                    ImGui::SFML::ProcessEvent(window,event);
                    if (event.type == sf::Event::Closed)
                        window.close();
                    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Space) {
                        is_stop = !is_stop;
                    }
                }
                ImGui::SFML::Update(window, deltaClock.restart());
                // GUIの処理（停止フラグを渡す）
                guiManager.process(world, is_stop, sim_width, gui_width, sim_height);

                if(!is_stop){
                    world.ProgressOneStep();
                }

                window.clear();
                const auto& boid_list = world.getBoidList();
                Species& species = world.getSpecies();
                for(const auto& boid : boid_list){
                    const sf::Vector2f& pos = boid.getPosition();
                    boid_shape.setPosition(pos.x, pos.y);
                    int species_id = boid.getSpeciesID();
                    sf::Color color = species.getSpeciesParam(species_id).color;
                    boid_shape.setFillColor(color);
                    window.draw(boid_shape);
                }
                // シミュレーション領域とGUI領域の境界線を描く（任意）
                sf::Vertex line[] = {
                    sf::Vertex(sf::Vector2f((float)sim_width, 0.0f)),
                    sf::Vertex(sf::Vector2f((float)sim_width, (float)sim_height))
                };
                window.draw(line, 2, sf::Lines);
                
                ImGui::SFML::Render(window);
                window.display();
            }
            ImGui::SFML::Shutdown();
        }
    
    private:
        int sim_width;
        int sim_height;
        int gui_width; // 追加
        bool is_stop = true;
        GuiManager guiManager;
};