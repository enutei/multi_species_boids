#pragma once
#include <SFML/System/Vector2.hpp>

// Boid stores position and velocity as sf::Vector2f to avoid heap allocations.
class Boid{
    public:
        Boid(sf::Vector2f position_, sf::Vector2f velocity_, int species_id_)
            : position(position_), velocity(velocity_), species_id(species_id_) {}

        const sf::Vector2f& getPosition() const { return position; }
        const sf::Vector2f& getVelocity() const { return velocity; }
        int getSpeciesID() const { return species_id; }

        void setPosition(const sf::Vector2f& pos) { position = pos; }
        void setVelocity(const sf::Vector2f& vel) { velocity = vel; }
        void setSpeciesID(int id) { species_id = id; }

        void move(float dt) {
            position += velocity * dt;
        }
    
    private:
        sf::Vector2f position;
        sf::Vector2f velocity;
        int species_id;
};