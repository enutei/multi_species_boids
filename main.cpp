#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include "simulation.h"

int main(int argc, char** argv)
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    
    // シミュレーション領域のサイズ
    int sim_width = argc > 1 ? std::stoi(argv[1]) : 900;
    int sim_height = argc > 2 ? std::stoi(argv[2]) : sim_width;
    
    // GUI領域の幅 (固定値400pxなど)
    int gui_width = 400;

    // Simulationクラスに3つの引数を渡す
    Simulation sim(sim_width, sim_height, gui_width);
    sim.run();

    return 0;
}