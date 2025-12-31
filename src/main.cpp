#include <SFML/Graphics.hpp>
#include "headers/Utils.h"
#include <math.h>
#include <vector>

#include <imgui.h>
#include <imgui-SFML.h>
#include <implot.h>

bool start = false;
bool paused = true;
double elapsedT = 0.0;
//rk4
void stepSimulation(Simulation& sim)
{
    double t1 = sim.p1.theta.asRadians();
    double t2 = sim.p2.theta.asRadians();
    double t1_dot = sim.p1.theta_dot.asRadians();
    double t2_dot = sim.p2.theta_dot.asRadians();

    Derivatives k1 = computeDerivatives(t1, t2, t1_dot, t2_dot);

    Derivatives k2 = computeDerivatives(
        t1 + 0.5 * dt * k1.theta1_dot,
        t2 + 0.5 * dt * k1.theta2_dot,
        t1_dot + 0.5 * dt * k1.theta1_ddot,
        t2_dot + 0.5 * dt * k1.theta2_ddot
    );

    Derivatives k3 = computeDerivatives(
        t1 + 0.5 * dt * k2.theta1_dot,
        t2 + 0.5 * dt * k2.theta2_dot,
        t1_dot + 0.5 * dt * k2.theta1_ddot,
        t2_dot + 0.5 * dt * k2.theta2_ddot
    );

    Derivatives k4 = computeDerivatives(
        t1 + dt * k3.theta1_dot,
        t2 + dt * k3.theta2_dot,
        t1_dot + dt * k3.theta1_ddot,
        t2_dot + dt * k3.theta2_ddot
    );

    t1 += (dt / 6.0) * (k1.theta1_dot + 2*k2.theta1_dot + 2*k3.theta1_dot + k4.theta1_dot);
    t2 += (dt / 6.0) * (k1.theta2_dot + 2*k2.theta2_dot + 2*k3.theta2_dot + k4.theta2_dot);
    t1_dot += (dt / 6.0) * (k1.theta1_ddot + 2*k2.theta1_ddot + 2*k3.theta1_ddot + k4.theta1_ddot);
    t2_dot += (dt / 6.0) * (k1.theta2_ddot + 2*k2.theta2_ddot + 2*k3.theta2_ddot + k4.theta2_ddot);

    sim.p1.theta = sf::radians(t1);
    sim.p2.theta = sf::radians(t2);
    sim.p1.theta_dot = sf::radians(t1_dot);
    sim.p2.theta_dot = sf::radians(t2_dot);

    sim.time += dt;
}

void recordHistory(Simulation& sim)
{
    // 1. Calculate the positions of the joints/tips
    sf::Vector2f p1 = AngleToPosition(sim.p1.theta.asRadians(), l);
    sf::Vector2f p2 = p1 + AngleToPosition(sim.p2.theta.asRadians(), l2);

 

    double Ep = g * (m2 * p2.y);

    // 4. Kinetic Energy (Ek) - Your rod-based formula is correct
    double theta1 = sim.p1.theta.asRadians();
    double theta2 = sim.p2.theta.asRadians();
    double theta1_dot = sim.p1.theta_dot.asRadians();
    double theta2_dot = sim.p2.theta_dot.asRadians();

    double Ek =
        0.5 * m  * (0.25 * l*l * theta1_dot*theta1_dot) +                   
        0.5 * m2 * (l*l * theta1_dot*theta1_dot + 0.25 * l2*l2 * theta2_dot*theta2_dot + 
                    l*l2 * theta1_dot*theta2_dot * cos(theta1 - theta2)) + 
        0.5 * (1.0/12.0) * m  * l*l * theta1_dot*theta1_dot +               
        0.5 * (1.0/12.0) * m2 * l2*l2 * theta2_dot*theta2_dot;              
    // 5. Store history
    sim.x1_hist.push_back(p1.x);
    sim.y1_hist.push_back(p1.y);
    sim.x2_hist.push_back(p2.x);
    sim.y2_hist.push_back(p2.y);
    sim.t_hist.push_back(sim.time);


    sim.Ek_hist.push_back(Ek);
    sim.Ep_hist.push_back(Ep);


}


void updateVisuals(const Simulation& sim,sf::RectangleShape& rod1, sf::CircleShape& mass1, sf::RectangleShape& rod2, sf::CircleShape& mass2, const sf::Vector2f& origin)
{
    rod1.setRotation(sim.p1.theta);
    mass1.setPosition(origin - AngleToPosition(sim.p1.theta.asRadians(), l * rod1.getScale().y));

    sf::Vector2f joint =
        origin - AngleToPosition(sim.p1.theta.asRadians(), l * rod1.getScale().y);

    rod2.setPosition(joint);
    rod2.setRotation(sim.p2.theta);

    mass2.setPosition(
        joint - AngleToPosition(sim.p2.theta.asRadians(), l2 * rod2.getScale().y)
    );
}




void drawUI(bool& start, Simulation& sim)
{
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(10, 8));
    static float theta1_start = 0.0f;
    static float theta2_start = 0.0f;

    const float toolbarHeight = 60.0f;

    ImGui::SetNextWindowPos(ImVec2(175, -10));
    ImGui::SetNextWindowSize(ImVec2(450, toolbarHeight));

    ImGui::Begin("Toolbar", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoScrollbar
    );

    auto CenterVertically = [](float contentHeight)
    {
        float avail = ImGui::GetContentRegionAvail().y;
        float offset = (avail - contentHeight) * 0.5f;
        if (offset > 0)
            ImGui::Dummy(ImVec2(0.0f, offset));
    };

    if (ImGui::BeginTable("ToolbarTable", 4,
        ImGuiTableFlags_BordersInnerV |
        ImGuiTableFlags_SizingFixedFit))
    {
        // ---- Column 0: Sliders ----
        ImGui::TableNextColumn();
        CenterVertically(2 * ImGui::GetFrameHeight());

        ImGui::SetNextItemWidth(140);
        ImGui::SliderAngle("##theta1", &theta1_start, -180.f, 180.f);
        ImGui::SameLine();
        ImGui::Text("01");

        ImGui::SetNextItemWidth(140);
        ImGui::SliderAngle("##theta2", &theta2_start, -180.f, 180.f);
        ImGui::SameLine();
        ImGui::Text("02");

        if (!start) {
            sim.p1.theta = sf::radians(theta1_start);
            sim.p2.theta = sf::radians(theta2_start);
        }

        // ---- Column 1: Time ----
        ImGui::TableNextColumn();
        CenterVertically(ImGui::GetFrameHeight());

        ImGui::Text("t = %.3f", elapsedT);

        // ---- Column 2: Status ----
        ImGui::TableNextColumn();
        CenterVertically(ImGui::GetFrameHeight());

        const char* status = paused ? "PAUSED" : "RUNNING";
        ImGui::TextColored(
            paused ? ImVec4(1,0.5f,0.2f,1) : ImVec4(0.2f,1,0.2f,1),
            "%s", status
        );

        // ---- Column 3: Buttons ----
        ImGui::TableNextColumn();
        CenterVertically(2 * ImGui::GetFrameHeight());

        const float buttonWidth = 90.0f;

        if (ImGui::Button("Start", ImVec2(buttonWidth, 0))) {
            start = true;
            paused = false;
        }

        if (ImGui::Button("Pause", ImVec2(buttonWidth, 0))) {
            paused = !paused;
        }

        ImGui::EndTable();
    }

    ImGui::End();
    ImGui::PopStyleVar();
}






int main()
{
    sf::RenderWindow window(sf::VideoMode({800, 800}), "Pendulum");
    sf::View pendulumView;
    pendulumView.setSize({800.0f, 600.0f});
    pendulumView.setCenter({400.0f, 300.0f});

    pendulumView.setViewport({  { 0.f, 0.f },   { 1.f, 600.f / 800.f }});


    window.setFramerateLimit(1.0 / dt);

    ImGui::SFML::Init(window);
    ImPlot::CreateContext();

    sf::Vector2f visualOrigin(400.f, 280.f);    

    Simulation sim;
    sim.p1 = { sf::radians(3.1415), sf::radians(0.0) };
    sim.p2 = { sf::radians(3.1415), sf::radians(0.0) };

    sim.theta1_hist.reserve(10000);
    sim.x2_hist.reserve(10000);
    sim.y2_hist.reserve(10000);
    sim.t_hist.reserve(10000);

    sf::RectangleShape rod1({0.01f, l});
    rod1.setScale({100.f, 100.f});
    rod1.setFillColor(sf::Color(40,40,40));
    rod1.setPosition(visualOrigin);

    sf::CircleShape mass1(5.f, 32);
    mass1.setOrigin({5.f, 5.f});
    mass1.setFillColor(sf::Color(31,119,180));
    mass1.setScale({m, m});

    sf::RectangleShape rod2({0.01f, l2});
    rod2.setScale({100.f, 100.f});
    rod2.setFillColor(sf::Color(40,40,40));

    sf::CircleShape mass2(5.f, 32);
    mass2.setOrigin({5.f, 5.f});
    mass2.setFillColor(sf::Color(255,127,14));
    mass2.setScale({m, m});

    sf::Clock deltaClock;


    while (window.isOpen())
    {
        ImGui::SFML::Update(window, deltaClock.restart());

        while (auto event = window.pollEvent())
        {
            ImGui::SFML::ProcessEvent(window, *event);
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        drawUI(start, sim);

        if (start && !paused) {
            stepSimulation(sim);
            recordHistory(sim);

            elapsedT = sim.time;
        }

        updateVisuals(sim, rod1, mass1, rod2, mass2, visualOrigin);

        window.clear(sf::Color(105,105,105));

        ImGui::SetNextWindowPos(ImVec2(0, 500));
        ImGui::SetNextWindowSize(ImVec2(800, 300));

        ImGui::Begin("Plots", nullptr,
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse
        );


        ImVec2 avail = ImGui::GetContentRegionAvail();
        
        


        float spacing = ImGui::GetStyle().ItemSpacing.x;
        float plotSize = std::min(avail.y, (avail.x - 2.0f * spacing) / 3.0f);
        ImVec2 plotDim(plotSize, plotSize);

        // ---- Plot 1 ----
        ImPlot::PushStyleColor(ImPlotCol_Line, ImVec4(31/255.f,119/255.f,180/255.f,0.2f));
        if (ImPlot::BeginPlot("P1", plotDim)) {
            ImPlot::SetupAxes("x", "y", ImPlotAxisFlags_Invert, ImPlotAxisFlags_None);
            ImPlot::SetupAxisLimits(ImAxis_X1, -l, l);
            ImPlot::SetupAxisLimits(ImAxis_Y1, -l, l);
            ImPlot::PlotLine("P1",
                sim.x1_hist.data(),
                sim.y1_hist.data(),
                sim.x1_hist.size());
            ImPlot::EndPlot();
        }
        ImPlot::PopStyleColor();

        ImGui::SameLine();

        // ---- Plot 2 ----
        ImPlot::PushStyleColor(ImPlotCol_Line, ImVec4(255/255.f,127/255.f,14/255.f,0.2f));
        if (ImPlot::BeginPlot("P2", plotDim)) {
            ImPlot::SetupAxes("x", "y", ImPlotAxisFlags_Invert, ImPlotAxisFlags_None);
            ImPlot::SetupAxisLimits(ImAxis_X1, -l-l2, l+l2);
            ImPlot::SetupAxisLimits(ImAxis_Y1, -l-l2, l+l2);
            ImPlot::PlotLine("P2",
                sim.x2_hist.data(),
                sim.y2_hist.data(),
                sim.x2_hist.size());
            ImPlot::EndPlot();
        }
        ImPlot::PopStyleColor();

        ImGui::SameLine();


        ImPlot::PushStyleColor(ImPlotCol_Line, ImVec4(44/255.f, 160/255.f, 44/255.f, 0.9f));
        
        if (ImPlot::BeginPlot("Energy (Might be wrong!)", plotDim)) {
        
            ImPlot::SetupAxes("t", "E (J)",ImPlotAxisFlags_None,ImPlotAxisFlags_AutoFit);   
            double t_now = sim.time;
            double window = 5.0;
            ImPlot::SetupAxisLimits( ImAxis_X1,t_now - window,t_now + window,ImPlotCond_Always);
            ImPlot::PushStyleColor(ImPlotCol_Line, ImVec4(44/255.f, 160/255.f, 44/255.f, 0.9f));
            ImPlot::PlotLine("Ep",sim.t_hist.data(),sim.Ep_hist.data(),sim.Ep_hist.size());

            ImPlot::PushStyleColor(ImPlotCol_Line, ImVec4(214.0/255.f, 39.0/255.f, 40.0/255.f, 0.9f));
            ImPlot::PlotLine("Ek",sim.t_hist.data(),sim.Ek_hist.data(),sim.Ep_hist.size());
            ImPlot::PopStyleColor();

            
            //ImPlot::PushStyleColor(ImPlotCol_Line, ImVec4(148.0/255.f, 103.0/255.f, 189.0/255.f, 0.9f));
            //ImPlot::PlotLine("Et",sim.t_hist.data(),sim.Et_hist.data(),sim.Et_hist.size());
            //ImPlot::PopStyleColor();

            ImPlot::EndPlot();
        }




        ImGui::End();

        window.setView(pendulumView);
            
        window.draw(rod1);
        window.draw(rod2);
        window.draw(mass1);
        window.draw(mass2);

        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}
