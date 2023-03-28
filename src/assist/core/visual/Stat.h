#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>

#include <assist/core/visual/FlowView.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>

namespace assist::core::visual {

class StateFrame : public ImGuiMainWindow::WindowFrame {
public:

    StateFrame() {
        assist::core::helper::AdvancedTimer::activate();
    }

    virtual ~StateFrame() {
        assist::core::helper::AdvancedTimer::deActivate();
    }

    static void print(const assist::core::helper::AdvancedTimer::TimeStat * stat, unsigned level, double total, double& elapsed, std::string& maxDepth) {
//        auto last = assist::core::helper::AdvancedTimer::getLast();

        for (auto it = stat->m_map.begin();it != stat->m_map.end();it++)
		{
			if (it->second->m_call)
			{
				double ell = it->second->m_ell / 1000.0;

				std::stringstream buffer;
				for (unsigned i = 0; i < level; i++) buffer << "|";
				buffer<<level;

				if(ImGui::CalcTextSize(maxDepth.c_str()).x<ImGui::CalcTextSize(buffer.str().c_str()).x)
					maxDepth = buffer.str();
				ImGui::TableNextColumn();
				ImGui::TableSetColumnIndex(0);
				ImGui::Text(buffer.str().c_str());
				ImGui::TableSetColumnIndex(1);

				ImGui::Text("%d", it->second->m_call);
				ImGui::TableSetColumnIndex(2);

				elapsed += ell;
				ImGui::Text("%0.2f", ell);
				ImGui::TableSetColumnIndex(3);

				ImGui::Text("%0.2f", it->second->m_ellTotal / 1000.0);
				ImGui::TableSetColumnIndex(4);


				ImGui::Text("%0.2f", ell / ((double) it->second->m_call));
				ImGui::TableSetColumnIndex(5);

				ImGui::Text("%0.2f", ell * 100.0 / total);
				ImGui::TableSetColumnIndex(6);

				ImGui::Text("%s", it->first.c_str());
			}
            print(it->second.get(), level+1, total,elapsed,maxDepth);
        }
    }

//    void imgui_frame(ImGuiMainWindow * w) override {
//        if (! assist::core::helper::AdvancedTimer::isActivated())
//            assist::core::helper::AdvancedTimer::activate();
//
//        ImGui::Columns(8, nullptr, false);
//
////        std::cout << "=================================================================================================" << std::endl;
//
//        ImGui::Text("Level");ImGui::NextColumn();
//        ImGui::Text("nb call");ImGui::NextColumn();
//        ImGui::Text("call(avr)");ImGui::NextColumn();
//        ImGui::Text("time(ms)");ImGui::NextColumn();
//        ImGui::Text("time(call)");ImGui::NextColumn();
//        ImGui::Text("time(avr)");ImGui::NextColumn();
//        ImGui::Text("percent");ImGui::NextColumn();
//        ImGui::Text("name");ImGui::NextColumn();
//
//
//        const auto & stat = assist::core::helper::AdvancedTimer::getStat();
//        print(stat, 0 );
//
//        ImGui::EndColumns();
//
//        ImGui::SetCursorPosY(ImGui::GetWindowSize().y-30);
//
//        ImGuiIO& io = ImGui::GetIO();
//        auto & data = assist::core::helper::Scheduler::getSchedulingData(w);
//
//        ImGui::Text("FPS %f ",io.Framerate);
//        ImGui::SameLine();
//        ImGui::InputDouble("Ellapsed" ,&data.m_desiredEllapsedTime);
//
//
//        assist::core::helper::AdvancedTimer::clear();
//    }

};

}

