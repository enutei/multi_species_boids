#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstring>
#include <SFML/Graphics.hpp>
#include "imgui/imgui.h"
#include "imgui-sfml/imgui-SFML.h"
#include "world.h"
#include "preset_manager.h"

// 数学ヘルパー: 点pが線分abの近くにあるか判定
bool isPointNearLine(const ImVec2& p, const ImVec2& a, const ImVec2& b, float thickness) {
    float l2 = (b.x - a.x)*(b.x - a.x) + (b.y - a.y)*(b.y - a.y);
    if (l2 == 0) return false;
    float t = ((p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y)) / l2;
    t = std::max(0.0f, std::min(1.0f, t));
    ImVec2 proj = { a.x + t * (b.x - a.x), a.y + t * (b.y - a.y) };
    float distSq = (p.x - proj.x)*(p.x - proj.x) + (p.y - proj.y)*(p.y - proj.y);
    return distSq < (thickness * thickness);
}

class GuiManager {
public:
    GuiManager()
        : selected_node(-1)
        , selected_edge_src(-1)
        , selected_edge_dst(-1)
        , new_species_boid_count(100) {}

    // 毎フレーム update/render の間に呼ぶ
    void process(World& world, bool is_paused, int sim_width, int gui_width, int window_height) {
        Species& species = world.getSpecies();

        // --- Graph View ---
        ImGui::SetNextWindowPos(ImVec2((float)sim_width, 0.0f));
        ImGui::SetNextWindowSize(ImVec2((float)gui_width, (float)window_height / 2.0f));
        ImGui::Begin("Graph View", nullptr, 
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoInputs);
        
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        
        ImVec2 mouse_pos = ImGui::GetMousePos();
        bool mouse_clicked = ImGui::IsMouseClicked(0);
        bool interactable = !ImGui::GetIO().WantCaptureMouse; 

        int count = species.getCount();

        // 種数に合わせて編集用個体数バッファを更新
        if ((int)species_population_edit.size() != count) {
            species_population_edit.assign(count, 0);
            for (int i = 0; i < count; ++i) {
                species_population_edit[i] = world.getBoidCountForSpecies(i);
            }
        }

        // --- 1. ノード座標の計算 (円形配置) ---
        ImVec2 center(sim_width + gui_width / 2.0f, window_height / 4.0f);
        float radius = 100.0f;
        std::vector<ImVec2> nodes(count);
        for (int i = 0; i < count; ++i) {
            float angle = (float)i / count * 2.0f * 3.14159f - 1.57f;
            nodes[i] = ImVec2(center.x + cos(angle) * radius, center.y + sin(angle) * radius);
        }

        // --- 2. 辺（矢印）の描画と判定 ---
        if (interactable && mouse_clicked) {
            selected_node = -1;
            selected_edge_src = -1;
            selected_edge_dst = -1;
        }

        for (int i = 0; i < count; ++i) {
            for (int j = 0; j < count; ++j) {
                ImVec2 p1 = nodes[i];
                ImVec2 p2 = nodes[j];
                float node_radius = 20.0f;

                // --- self-loop (i == j) ---
                if (i == j) {
                    bool is_selected = (selected_edge_src == i && selected_edge_dst == j);
                    ImU32 color = is_selected
                        ? IM_COL32(255, 255, 0, 255)
                        : IM_COL32(200, 200, 200, 100);
                    float thickness = is_selected ? 4.0f : 2.0f;

                    // ループをノードの少し上に配置
                    ImVec2 center = nodes[i];
                    float loop_radius = 18.0f;
                    ImVec2 loop_center(center.x,
                                       center.y - node_radius - loop_radius * 0.5f);

                    // 円弧として自己ループを描画（ここでは円）
                    draw_list->AddCircle(loop_center, loop_radius, color, 32, thickness);

                    // 右側に矢印ヘッド
                    ImVec2 arrow_pos(loop_center.x + loop_radius, loop_center.y);
                    float angle = 0.0f; // 右向き
                    draw_list->AddTriangleFilled(
                        arrow_pos,
                        ImVec2(arrow_pos.x - cos(angle + 0.5f) * 10.0f,
                               arrow_pos.y - sin(angle + 0.5f) * 10.0f),
                        ImVec2(arrow_pos.x - cos(angle - 0.5f) * 10.0f,
                               arrow_pos.y - sin(angle - 0.5f) * 10.0f),
                        color
                    );

                    // クリック判定（ループ円近傍）
                    if (interactable && mouse_clicked) {
                        float dx = mouse_pos.x - loop_center.x;
                        float dy = mouse_pos.y - loop_center.y;
                        float rr = loop_radius + 5.0f;
                        if (dx * dx + dy * dy < rr * rr) {
                            selected_edge_src = i;
                            selected_edge_dst = j;
                            selected_node = -1;
                        }
                    }
                    continue;
                }

                // --- i != j の有向辺（少し湾曲させる） ---
                // ノードの縁から出るように端点をずらす
                float angle = atan2(p2.y - p1.y, p2.x - p1.x);
                p1.x += cos(angle) * node_radius;
                p1.y += sin(angle) * node_radius;
                p2.x -= cos(angle) * node_radius;
                p2.y -= sin(angle) * node_radius;

                // 曲げるための中点オフセット（法線方向）
                ImVec2 dir = ImVec2(p2.x - p1.x, p2.y - p1.y);
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
                if (len == 0.0f) len = 1.0f;
                ImVec2 nrm = ImVec2(-dir.y / len, dir.x / len);

                // i->j と j->i で逆側にオフセットして重なりを避ける
                float offset = (i < j ? 15.0f : -15.0f);
                ImVec2 mid = ImVec2((p1.x + p2.x) * 0.5f + nrm.x * offset,
                                    (p1.y + p2.y) * 0.5f + nrm.y * offset);

                bool is_selected = (selected_edge_src == i && selected_edge_dst == j);
                ImU32 color = is_selected
                    ? IM_COL32(255, 255, 0, 255)
                    : IM_COL32(200, 200, 200, 100);
                float thickness = is_selected ? 4.0f : 2.0f;

                // 曲線風に 2 本の線分で描画
                draw_list->AddLine(p1, mid, color, thickness);
                draw_list->AddLine(mid, p2, color, thickness);

                // 矢印の先端（最後のセグメントの方向）
                float angle2 = atan2(p2.y - mid.y, p2.x - mid.x);
                draw_list->AddTriangleFilled(
                    p2,
                    ImVec2(p2.x - cos(angle2 + 0.5f) * 10.0f,
                           p2.y - sin(angle2 + 0.5f) * 10.0f),
                    ImVec2(p2.x - cos(angle2 - 0.5f) * 10.0f,
                           p2.y - sin(angle2 - 0.5f) * 10.0f),
                    color
                );

                // クリック判定: 2 本の線分に対して判定
                if (interactable && mouse_clicked &&
                    (isPointNearLine(mouse_pos, p1, mid, 5.0f) ||
                     isPointNearLine(mouse_pos, mid, p2, 5.0f))) {
                    selected_edge_src = i;
                    selected_edge_dst = j;
                    selected_node = -1; // ノード選択解除
                }
            }
        }

        // --- 3. ノードの描画と判定 ---
        for (int i = 0; i < count; ++i) {
            bool is_selected = (selected_node == i);
            // 各種ごとの色を反映
            sf::Color sc = species.getSpeciesParam(i).color;
            ImU32 color = IM_COL32(sc.r, sc.g, sc.b, 255);

            draw_list->AddCircleFilled(nodes[i], 20.0f, color);
            if (is_selected) {
                draw_list->AddCircle(nodes[i], 22.0f, IM_COL32(255, 255, 0, 255), 0, 3.0f);
            }
            
            // ID描画
            char buf[4]; snprintf(buf, 4, "%d", i);
            draw_list->AddText(ImVec2(nodes[i].x - 4, nodes[i].y - 6), IM_COL32(255,255,255,255), buf);

            // 判定: 円の中をクリックしたか
            float dx = mouse_pos.x - nodes[i].x;
            float dy = mouse_pos.y - nodes[i].y;
            if (interactable && mouse_clicked && (dx*dx + dy*dy < 20.0f * 20.0f)) {
                selected_node = i;
                selected_edge_src = -1; // エッジ選択解除
            }
        }
        ImGui::End();

        // --- 4. パラメータ編集パネル (画面下部) ---
        ImGui::SetNextWindowPos(ImVec2((float)sim_width, (float)window_height / 2.0f));
        ImGui::SetNextWindowSize(ImVec2((float)gui_width, (float)window_height / 2.0f));
        ImGui::Begin("Parameter Editor", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);

        // dt （スライダ + 入力）
        float dt = world.getDt();
        ImGui::Text("dt");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(140.0f);
        ImGui::SliderFloat("##dt_slider", &dt, 0.0f, 5.0f);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(80.0f);
        ImGui::InputFloat("##dt_input", &dt);
        world.setDt(dt);

        ImGui::Separator();

        // プリセット名などの変数宣言
        static char node_preset_name[128]  = "default_node";
        static char edge_preset_name[128]  = "default_edge";
        static char project_file[128]      = "default_project";
        static int  node_preset_index      = 0;
        static int  edge_preset_index      = 0;
        static int  project_preset_index   = 0;

        if (selected_node != -1) {
            ImGui::Text("Editing Species [%d]", selected_node);
            ImGui::Separator();
            
            SpeciesParam& param = species.getSpeciesParamRef(selected_node); 

            // Separation Radius
            ImGui::Text("Separation Radius");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##sep_radius_slider", &param.avoid_radius, 0.0f, 100.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##sep_radius_input", &param.avoid_radius);

            // Alignment Radius
            ImGui::Text("Alignment Radius");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##align_radius_slider", &param.align_radius, 0.0f, 100.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##align_radius_input", &param.align_radius);

            // Cohesion Radius
            ImGui::Text("Cohesion Radius");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##coh_radius_slider", &param.unite_radius, 0.0f, 100.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##coh_radius_input", &param.unite_radius);

            // Max Speed
            ImGui::Text("Max Speed");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##max_speed_slider", &param.max_speed, 0.1f, 10.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##max_speed_input", &param.max_speed);
            
            float col[3] = { param.color.r / 255.0f, param.color.g / 255.0f, param.color.b / 255.0f };
            if (ImGui::ColorEdit3("Color", col)) {
                param.color.r = static_cast<sf::Uint8>(col[0] * 255);
                param.color.g = static_cast<sf::Uint8>(col[1] * 255);
                param.color.b = static_cast<sf::Uint8>(col[2] * 255);
            }

            // 個体数編集（停止中のみ変更可）
            ImGui::Separator();
            int current_boid_count = world.getBoidCountForSpecies(selected_node);
            int& edit_boid_count = species_population_edit[selected_node];

            ImGui::Text("Boid Count");
            ImGui::Text("Current: %d", current_boid_count);

            if (!is_paused) {
                ImGui::BeginDisabled();
            }

            ImGui::InputInt("New Count", &edit_boid_count);
            if (edit_boid_count < 0) edit_boid_count = 0;

            if (ImGui::Button("Apply Boid Count")) {
                world.setBoidCountForSpecies(selected_node, edit_boid_count);
                // 実際の数に合わせてバッファを同期
                species_population_edit[selected_node] = world.getBoidCountForSpecies(selected_node);
            }

            if (!is_paused) {
                ImGui::EndDisabled();
                ImGui::TextDisabled("Pause (Space) to change boid count.");
            }

            // 停止中のみ種削除を許可
            ImGui::Separator();
            if (is_paused) {
                if (ImGui::Button("Delete This Species")) {
                    int delete_index = selected_node;
                    world.removeSpecies(delete_index);
                    selected_node = -1;
                    selected_edge_src = -1;
                    selected_edge_dst = -1;
                }
            } else {
                ImGui::BeginDisabled();
                ImGui::Button("Delete This Species");
                ImGui::EndDisabled();
            }

            // --- Node Preset（選択中ノード1つ分） ---
            ImGui::Separator();
            ImGui::Text("Node Preset");
            ImGui::InputText("##node_preset_name", node_preset_name, IM_ARRAYSIZE(node_preset_name));

            // 既存プリセットから選択
            auto node_list = PresetManager::listPresets("species");
            if (!node_list.empty()) {
                if (node_preset_index < 0 || node_preset_index >= (int)node_list.size()) {
                    node_preset_index = 0;
                }
                ImGui::SameLine();
                ImGui::SetNextItemWidth(140.0f);
                const char* preview = node_list[node_preset_index].c_str();
                if (ImGui::BeginCombo("##node_preset_combo", preview)) {
                    for (int i = 0; i < (int)node_list.size(); ++i) {
                        bool is_selected = (i == node_preset_index);
                        if (ImGui::Selectable(node_list[i].c_str(), is_selected)) {
                            node_preset_index = i;
                            std::strncpy(node_preset_name, node_list[i].c_str(), sizeof(node_preset_name));
                            node_preset_name[sizeof(node_preset_name) - 1] = '\0';
                        }
                        if (is_selected) ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }
            }

            if (ImGui::Button("Save Node Preset")) {
                PresetManager::saveSpeciesParams(param, node_preset_name);
            }
            ImGui::SameLine();
            if (ImGui::Button("Load Node Preset")) {
                PresetManager::loadSpeciesParams(param, node_preset_name);
            }

        } else if (selected_edge_src != -1 && selected_edge_dst != -1) {
            ImGui::Text("Editing Interaction: [%d] -> [%d]", selected_edge_src, selected_edge_dst);
            ImGui::Text("(How Species %d reacts to Species %d)", selected_edge_src, selected_edge_dst);
            ImGui::Separator();

            weightParam& weight = species.getWeightParamRef(selected_edge_src, selected_edge_dst);

            // Separation Weight
            ImGui::Text("Separation Weight");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##sep_weight_slider", &weight.avoid_weight, 0.0f, 5.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##sep_weight_input", &weight.avoid_weight);

            // Alignment Weight
            ImGui::Text("Alignment Weight");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##align_weight_slider", &weight.align_weight, 0.0f, 5.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##align_weight_input", &weight.align_weight);

            // Cohesion Weight（負値も可）
            ImGui::Text("Cohesion Weight");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            ImGui::SliderFloat("##coh_weight_slider", &weight.unite_weight, -5.0f, 5.0f);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::InputFloat("##coh_weight_input", &weight.unite_weight);

            // --- Edge Preset（選択中エッジ1つ分） ---
            ImGui::Separator();
            ImGui::Text("Edge Preset");
            ImGui::InputText("##edge_preset_name", edge_preset_name, IM_ARRAYSIZE(edge_preset_name));

            auto edge_list = PresetManager::listPresets("weights");
            if (!edge_list.empty()) {
                if (edge_preset_index < 0 || edge_preset_index >= (int)edge_list.size()) {
                    edge_preset_index = 0;
                }
                ImGui::SameLine();
                ImGui::SetNextItemWidth(140.0f);
                const char* preview = edge_list[edge_preset_index].c_str();
                if (ImGui::BeginCombo("##edge_preset_combo", preview)) {
                    for (int i = 0; i < (int)edge_list.size(); ++i) {
                        bool is_selected = (i == edge_preset_index);
                        if (ImGui::Selectable(edge_list[i].c_str(), is_selected)) {
                            edge_preset_index = i;
                            std::strncpy(edge_preset_name, edge_list[i].c_str(), sizeof(edge_preset_name));
                            edge_preset_name[sizeof(edge_preset_name) - 1] = '\0';
                        }
                        if (is_selected) ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }
            }

            if (ImGui::Button("Save Edge Preset")) {
                PresetManager::saveWeights(weight, edge_preset_name);
            }
            ImGui::SameLine();
            if (ImGui::Button("Load Edge Preset")) {
                PresetManager::loadWeights(weight, edge_preset_name);
            }

        } else {
            ImGui::Text("Select a node (Species) or an edge (Interaction) to edit.");
        }

        // --- インタラクションマトリクス ---
        ImGui::Separator();
        ImGui::Text("Interaction Matrix (row: observer, column: target)");

        if (ImGui::BeginTable("interaction_matrix", count + 1,
                              ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchSame)) {
            // 列ヘッダ
            ImGui::TableSetupColumn(" ");
            for (int j = 0; j < count; ++j) {
                std::string label = std::to_string(j);
                ImGui::TableSetupColumn(label.c_str());
            }
            ImGui::TableHeadersRow();

            // 各セル
            for (int i = 0; i < count; ++i) {
                ImGui::TableNextRow();

                // 行ラベル
                ImGui::TableSetColumnIndex(0);
                std::string row_label = std::to_string(i);
                ImGui::TextUnformatted(row_label.c_str());

                // i -> j のセル
                for (int j = 0; j < count; ++j) {
                    ImGui::TableSetColumnIndex(j + 1);

                    ImGui::PushID(i * count + j);
                    bool is_selected_cell = (selected_edge_src == i && selected_edge_dst == j);

                    if (is_selected_cell) {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.85f, 0.1f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.9f, 0.9f, 0.3f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.8f, 0.8f, 0.0f, 1.0f));
                    }

                    // ラベル無しボタン（セル全体をクリック領域にする）
                    if (ImGui::SmallButton("##cell")) {
                        selected_edge_src = i;
                        selected_edge_dst = j;
                        selected_node = -1;
                    }

                    if (is_selected_cell) {
                        ImGui::PopStyleColor(3);
                    }
                    ImGui::PopID();
                }
            }
            ImGui::EndTable();
        }

        // --- 種追加 ---
        ImGui::Separator();
        ImGui::Text("Species Management");

        if (!is_paused) {
            ImGui::BeginDisabled();
        }

        ImGui::InputInt("Boids per new species", &new_species_boid_count);
        if (new_species_boid_count < 0) new_species_boid_count = 0;

        if (ImGui::Button("Add Species")) {
            world.addDefaultSpecies(new_species_boid_count);
        }

        if (!is_paused) {
            ImGui::EndDisabled();
            ImGui::TextDisabled("Pause (Space) to add species.");
        }

        // --- 全 Boid 位置のランダム再配置 ---
        ImGui::Separator();
        ImGui::Text("Simulation Utilities");
        if (ImGui::Button("Randomize All Boid Positions")) {
            world.randomizeBoidPositions();
        }

        // --- Project Preset（世界全体） ---
        ImGui::Separator();
        ImGui::Text("Project Preset");
        ImGui::InputText("##project_file", project_file, IM_ARRAYSIZE(project_file));

        auto project_list = PresetManager::listPresets("project");
        if (!project_list.empty()) {
            if (project_preset_index < 0 || project_preset_index >= (int)project_list.size()) {
                project_preset_index = 0;
            }
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140.0f);
            const char* preview = project_list[project_preset_index].c_str();
            if (ImGui::BeginCombo("##project_preset_combo", preview)) {
                for (int i = 0; i < (int)project_list.size(); ++i) {
                    bool is_selected = (i == project_preset_index);
                    if (ImGui::Selectable(project_list[i].c_str(), is_selected)) {
                        project_preset_index = i;
                        std::strncpy(project_file, project_list[i].c_str(), sizeof(project_file));
                        project_file[sizeof(project_file) - 1] = '\0';
                    }
                    if (is_selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        }

        if (ImGui::Button("Save Project")) {
            PresetManager::saveProject(world, project_file);
        }
        ImGui::SameLine();
        if (ImGui::Button("Load Project")) {
            if (PresetManager::loadProject(world, project_file)) {
                selected_node = -1;
                selected_edge_src = -1;
                selected_edge_dst = -1;
            }
        }

        ImGui::End(); // Parameter Editor
    }

private:
    int selected_node;
    int selected_edge_src;
    int selected_edge_dst;
    int new_species_boid_count;
    std::vector<int> species_population_edit;
};