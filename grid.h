#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>
#include "boid.h"

// 名前空間の汚染を避けるため std:: を省略しない

class Grid {
public:
    Grid(int w, int h, int cell_size)
        : window_width(w), window_height(h), cell_size(cell_size) {
        // 0除算対策
        if (cell_size <= 0) this->cell_size = 10; 
        
        cols = (window_width + this->cell_size - 1) / this->cell_size;
        rows = (window_height + this->cell_size - 1) / this->cell_size;
        
        // 1次元配列として確保 (キャッシュ効率向上)
        grid.resize(cols * rows);
    }

    // 毎フレーム呼ぶことを想定
    void clearGrid() {
        for (auto& cell : grid) {
            cell.clear(); 
            // note: vector::clear()はcapacityを維持するため、再確保のコストは低い
        }
    }

    // インデックス計算のヘルパー
    // 範囲外チェックを含み、1次元インデックスを返す
    int getGridIndex(int col, int row) const {
        if (col < 0) col = 0;
        if (col >= cols) col = cols - 1;
        if (row < 0) row = 0;
        if (row >= rows) row = rows - 1;
        return row * cols + col;
    }

    std::pair<int, int> getCellCoords(const Boid* boid) const {
        const sf::Vector2f& pos = boid->getPosition();
        int col = static_cast<int>(pos.x) / cell_size;
        int row = static_cast<int>(pos.y) / cell_size;
        return {col, row};
    }

    void putBoidInGrid(Boid* boid) {
        auto [col, row] = getCellCoords(boid);
        int index = getGridIndex(col, row);
        grid[index].push_back(boid);
    }

    // 値渡しではなく参照渡し (const Boid&) に変更
    std::vector<Boid*> getBoidsInRadius(const Boid& boid, float radius) {
        std::vector<Boid*> nearby_boids;

        auto [col, row] = getCellCoords(&boid);
        int cell_radius = static_cast<int>(radius) / cell_size + 1;
        float radius_sq = radius * radius;
        const sf::Vector2f& pos1 = boid.getPosition();

        int start_col = std::max(0, col - cell_radius);
        int end_col   = std::min(cols - 1, col + cell_radius);
        int start_row = std::max(0, row - cell_radius);
        int end_row   = std::min(rows - 1, row + cell_radius);

        for (int r = start_row; r <= end_row; ++r) {
            for (int c = start_col; c <= end_col; ++c) {
                int index = r * cols + c;

                for (auto other_boid : grid[index]) {
                    if (&boid == other_boid) continue;

                    const sf::Vector2f& pos2 = other_boid->getPosition();
                    sf::Vector2f diff = pos1 - pos2;
                    float dist_sq = diff.x * diff.x + diff.y * diff.y;

                    if (dist_sq <= radius_sq) {
                        nearby_boids.push_back(other_boid);
                    }
                }
            }
        }
        return nearby_boids;
    }

private:
    // 2次元グリッドを1次元vectorで表現: grid[row * cols + col]
    std::vector<std::vector<Boid*>> grid;
    
    const int window_width;
    const int window_height;
    int cell_size;
    int cols;
    int rows;
};