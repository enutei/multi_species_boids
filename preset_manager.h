#pragma once
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include "world.h"

class PresetManager {
public:
    // 既存プリセット名一覧を取得（拡張子抜き）
    static std::vector<std::string> listPresets(const std::string& kind) {
        namespace fs = std::filesystem;
        std::vector<std::string> names;

        fs::path dir = fs::path("preset") / kind;
        if (!fs::exists(dir) || !fs::is_directory(dir)) {
            return names;
        }

        std::string ext;
        if (kind == "project") {
            ext = ".bproj";
        } else if (kind == "species") {
            ext = ".bsp";
        } else if (kind == "weights") {
            ext = ".bwt";
        } else {
            return names;
        }

        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            const fs::path& p = entry.path();
            if (p.extension() == ext) {
                names.push_back(p.stem().string());
            }
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    // 内部ヘルパー: ディレクトリ作成 + パス生成（種類ごとに独自拡張子を付与）
    static std::string makePresetPath(const std::string& kind, const std::string& filename) {
        namespace fs = std::filesystem;
        fs::path base = "preset";
        fs::path dir  = base / kind;
        fs::create_directories(dir);

        fs::path file = filename;
        if (file.extension().empty()) {
            if (kind == "project") {
                file += ".bproj";
            } else if (kind == "species") {
                file += ".bsp";
            } else if (kind == "weights") {
                file += ".bwt";
            }
        }
        return (dir / file).string();
    }

    // プロジェクト全体プリセット
    // フォーマット:
    //   line1: species_count
    //   次に species_count 行:
    //     avoid_radius unite_radius align_radius max_speed r g b boid_count
    //   次に species_count 行 (各行に species_count 個の (avoid unite align)):
    //     a00 u00 l00  a01 u01 l01  ... a0N u0N l0N
    //     ...
    //     aN0 uN0 lN0  ... aNN uNN lNN
    static bool saveProject(const World& world, const std::string& path) {
        const Species& species = world.getSpecies();
        int count = species.getCount();

        std::string full_path = makePresetPath("project", path);
        std::ofstream ofs(full_path);
        if (!ofs) return false;

        ofs << count << "\n";

        // 各種の個体数をカウント
        std::vector<int> boid_counts(count, 0);
        for (const auto& b : world.getBoidList()) {
            int id = b.getSpeciesID();
            if (0 <= id && id < count) {
                boid_counts[id]++;
            }
        }

        // SpeciesParam + 個体数
        for (int i = 0; i < count; ++i) {
            const SpeciesParam& p = species.getSpeciesParam(i);
            ofs << p.avoid_radius << ' '
                << p.unite_radius  << ' '
                << p.align_radius  << ' '
                << p.max_speed     << ' '
                << static_cast<int>(p.color.r) << ' '
                << static_cast<int>(p.color.g) << ' '
                << static_cast<int>(p.color.b) << ' '
                << boid_counts[i] << '\n';
        }

        // weight 行列
        for (int i = 0; i < count; ++i) {
            for (int j = 0; j < count; ++j) {
                const weightParam& w = species.getWeightParam(i, j);
                ofs << w.avoid_weight << ' '
                    << w.unite_weight << ' '
                    << w.align_weight;
                if (j + 1 < count) ofs << ' ';
            }
            ofs << '\n';
        }

        return true;
    }

    static bool loadProject(World& world, const std::string& path) {
        std::string full_path = makePresetPath("project", path);
        std::ifstream ifs(full_path);
        if (!ifs) return false;

        int count = 0;
        ifs >> count;
        if (!ifs || count < 0) return false;

        world.clearAll();
        Species& species = world.getSpecies();

        struct SpeciesLine {
            SpeciesParam param;
            int boid_count;
        };
        std::vector<SpeciesLine> lines(count);

        for (int i = 0; i < count; ++i) {
            SpeciesParam p{};
            int r, g, b;
            int boids = 0;
            ifs >> p.avoid_radius
                >> p.unite_radius
                >> p.align_radius
                >> p.max_speed
                >> r >> g >> b
                >> boids;
            if (!ifs) return false;
            p.color.r = static_cast<sf::Uint8>(r);
            p.color.g = static_cast<sf::Uint8>(g);
            p.color.b = static_cast<sf::Uint8>(b);
            // self_weight は後で weight 行列から設定する
            p.self_weight = {1.0f, 1.0f, 1.0f};
            lines[i] = {p, boids};
        }

        for (int i = 0; i < count; ++i) {
            species.addSpecies(lines[i].param);
        }

        // weight 行列を上書き
        for (int i = 0; i < count; ++i) {
            for (int j = 0; j < count; ++j) {
                weightParam w{};
                ifs >> w.avoid_weight >> w.unite_weight >> w.align_weight;
                if (!ifs) return false;
                species.setWeightParam(i, j, w);
            }
        }

        // setWeightParam で self_weight も同期済み

        // Boid を再生成（位置はランダム）
        for (int i = 0; i < count; ++i) {
            if (lines[i].boid_count > 0) {
                world.addBoidsFromSpecies(i, lines[i].boid_count);
            }
        }

        return true;
    }

    // ノード (1つの SpeciesParam) のみ保存
    // フォーマット:
    //   avoid_radius unite_radius align_radius max_speed r g b self_avoid self_unite self_align
    static bool saveSpeciesParams(const SpeciesParam& param, const std::string& path) {
        std::string full_path = makePresetPath("species", path);
        std::ofstream ofs(full_path);
        if (!ofs) return false;

        ofs << param.avoid_radius << ' '
            << param.unite_radius  << ' '
            << param.align_radius  << ' '
            << param.max_speed     << ' '
            << static_cast<int>(param.color.r) << ' '
            << static_cast<int>(param.color.g) << ' '
            << static_cast<int>(param.color.b) << ' '
            << param.self_weight.avoid_weight  << ' '
            << param.self_weight.unite_weight  << ' '
            << param.self_weight.align_weight  << '\n';
        return true;
    }

    static bool loadSpeciesParams(SpeciesParam& param, const std::string& path) {
        std::string full_path = makePresetPath("species", path);
        std::ifstream ifs(full_path);
        if (!ifs) return false;

        SpeciesParam p{};
        int r, g, b;
        ifs >> p.avoid_radius
            >> p.unite_radius
            >> p.align_radius
            >> p.max_speed
            >> r >> g >> b
            >> p.self_weight.avoid_weight
            >> p.self_weight.unite_weight
            >> p.self_weight.align_weight;
        if (!ifs) return false;
        p.color.r = static_cast<sf::Uint8>(r);
        p.color.g = static_cast<sf::Uint8>(g);
        p.color.b = static_cast<sf::Uint8>(b);

        param = p;
        return true;
    }

    // エッジ (1つの weightParam) のみ保存
    // フォーマット:
    //   avoid_weight unite_weight align_weight
    static bool saveWeights(const weightParam& weight, const std::string& path) {
        std::string full_path = makePresetPath("weights", path);
        std::ofstream ofs(full_path);
        if (!ofs) return false;

        ofs << weight.avoid_weight << ' '
            << weight.unite_weight << ' '
            << weight.align_weight << '\n';
        return true;
    }

    static bool loadWeights(weightParam& weight, const std::string& path) {
        std::string full_path = makePresetPath("weights", path);
        std::ifstream ifs(full_path);
        if (!ifs) return false;

        weightParam w{};
        ifs >> w.avoid_weight >> w.unite_weight >> w.align_weight;
        if (!ifs) return false;

        weight = w;
        return true;
    }
};
