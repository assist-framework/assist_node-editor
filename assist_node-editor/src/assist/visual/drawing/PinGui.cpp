#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

inline void fill_signal_message(std::stringstream & msg, core::BaseSignal * sig) {
    msg << core::helper::NameDecoder::decodeClassName(sig->getTypeInfo()) << std::endl;

    if (sig->getRequirements().size()) {
        msg << "\t-Test Requirement on :" << std::endl;
        for (auto req: sig->getRequirements()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }
#ifdef NOINPUT
    if (sig->getTaskInputs().size()) {
        msg << "\t-Notify Inputs on :" << std::endl;
        for (auto req: sig->getTaskInputs()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }
#endif
    if (sig->getExecMap().size()) {
        msg << "\t-Exec :" << std::endl;
        for (auto & in: sig->getExecMap()) {
            msg << "\t  *" << in->getName() << std::endl;
        }
    }
    msg << std::endl;
}

void GuiPinData::showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) {
    GuiPinData * pin = this;

    if(pin != hoover) {
        beginHooverTime = std::chrono::system_clock::now();
        hoover = pin;
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
    {
        ConnectablePin * c = getOwner();
        std::stringstream msg;

        core::BaseConnectable * data = pin->getOwner()->getBaseConnectable(pin->type());
        if (! data) return;

        msg << core::helper::NameDecoder::decodeFullClassName(c->getTypeInfo());
        if (auto d = dynamic_cast<core::BaseDataSignal*>(data))
            msg << "(" << d->getNbModification() << ")" << d->isValid() << std::endl;
        else msg << std::endl;

        msg << "****************************" << std::endl;

        if (! std::string(data->getHelp()).empty()) {
            msg << data->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        //            msg << d->getValueString();
        //            msg << "****************************" << std::endl;
        //        } else if (auto l = std::dynamic_pointer_cast<core::BaseDataLink>(data)) {
        //            if (l->isConnected()) {
        //                msg << l->getLinked()->getValueString();
        //                msg << "****************************" << std::endl;
        //            }
        //        }

        if (auto sig = dynamic_cast<core::BaseConnectable*>(data)) {
            fill_signal_message(msg,&sig->signal_connection);
            fill_signal_message(msg,&sig->signal_disconnection);
        }

        if (auto sig = dynamic_cast<core::SignalContainer*>(data)) {
            for (auto it = sig->getSignals().cbegin();it!=sig->getSignals().cend();it++) {
                fill_signal_message(msg,*it);
            }
            // fill_signal_message(msg,&sig->signal_validation);
            // fill_signal_message(msg,&sig->signal_invalidation);
        }

        if (auto sig = dynamic_cast<core::BaseSignalOut*>(data)) {
            fill_signal_message(msg,sig->getSignal());
        }

        //        auto help = data->internalData().get_from_xml<core::InternalDataHelp>().lock();
        //        if (help) {
        //            msg << "-----------NOTE-----------" << std::endl;
        //            msg << help->d_help.getValue() << std::endl;
        //        }

        msg << "-----------IN/OUT-----------" << std::endl;
        auto & input = data->getInputs();
        if (input.size()) {
            msg << "Inputs:" << std::endl;
            for (auto it=input.cbegin();it!=input.cend();it++) {
                msg << "   *" << (*it)->getName() << std::endl;
            }
        }


        auto & output = data->getOutputs();
        if (output.size()) {
            msg << "Outputs:" << std::endl;
            for (auto it=output.cbegin();it!=output.cend();it++) {
                msg << "   *" << (*it)->getName() << std::endl;
            }
        }

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding),
                                                  ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(80, 106, 133), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
    }
}

}

