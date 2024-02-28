#include <assist/visual/drawing/DataSignalNodeGui.h>
#include <assist/visual/NodeView.h>

namespace assist::visual
{

Vec4f DataSignalNodeGui::getColor(NodeView * fw) {
    if (m_setColor) return m_color;
    else return fw->p_data_color.getValue();
}

void DataSignalNodeGui::drawHeader(NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;

    std::string fullName = data->getClassName();
    if (data->getTemplateName().size()) fullName += "<" + data->getTemplateName() + ">";
    std::string short_template_name = data->getClassName() + std::string("<...>");

    double name_size = ImGui::CalcTextSize(data->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 posc(node_param.cursor_position[0],node_param.cursor_position[1]);

    ImGui::SetCursorPos(ImVec2(posc.x + node_param.size[0] * 0.5 - name_size * 0.5, posc.y));
    ImGui::TextUnformatted(data->getName().c_str());

    //text
    if (node_param.size[0]>=(class_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x+ node_param.size[0] * 0.5 - class_template_size * 0.5,posc.y + 15));
        ImGui::TextUnformatted(fullName.c_str());
    } else if(node_param.size[0]>=(short_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x + node_param.size[0] * 0.5 - short_template_size * 0.5, posc.y + 15));
        ImGui::TextUnformatted((data->getClassName() + std::string("<...>")).c_str());
    } else {
        ImGui::SetCursorPos(ImVec2(posc.x+ node_param.size[0] * 0.5 - 10, posc.y + 15));
        ImGui::TextUnformatted(std::string("...").c_str());
    }

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.header_size = Vec2d(name_size,
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}


class DataSignalInputPin : public NodePinGui {
public:

    DataSignalInputPin(core::SignalIn::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinSig::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinSig>(this,m_owner_node).lock();

        pin_in->draw(fw,owner->getLinked().size());
        ImGui::SameLine(0);


        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        ImGui::Text("%s",owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable() override {
        return core::BaseDataContainer::WPtr();
    }

    bool canConnect(bool type, Connectable * c) override {
        if (!type) return false;
//        auto d = c->getData().lock();
//        if (! d) return false;
        auto owner = m_owner.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable().lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable().lock();
        if (d) owner->disconnect(d.get());
        else owner->disconnect(NULL);
    }

    void draw_links(NodeView * n) override {
        auto owner = m_owner.lock();
        if(!owner) return;

        std::set<core::BaseConnectable*> toerase;
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            if (!owner->isConnected(it->first))
                toerase.insert(it->first);
        }

        for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
            m_internal_link.erase(*it);
        }

        for (auto it=owner->getLinked().cbegin();it!=owner->getLinked().cend();it++) {
            auto link = m_internal_link.find(*it);
            if (link == m_internal_link.cend()) {
                std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
                sptr->set_links(owner.get(),*it);
                sptr->draw_link(n);
                m_internal_link[*it] = sptr;
            } else {
                link->second->set_links(owner.get(),*it);
                link->second->draw_link(n);
            }
        }
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            links.push_back(it->second.get());
        }
    }

private:
    SignalIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
    std::map<core::BaseConnectable*,std::shared_ptr<LinkGui> > m_internal_link;
};

void DataSignalNodeGui::drawPins(NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;

    auto owner = m_data.lock();
    if (!owner) return;

    core::SignalIn::SPtr signal = owner->getSignal().lock();
    if (!signal) return;

    //pins
    DataSignalInputPin::SPtr pin_in = owner->internalData().get_or_create<NodePinGui,DataSignalInputPin>(signal,this).lock();
//    PinOut::SPtr pin_out = data->internalData().get_or_create<PinOut>(this,this).lock();
    ContextParam & node_param = m_params[fw->getContextId()];
//    ImVec2 size(node_param.size[0],node_param.size[1]);

//    bool valid = data->isValid();
//    int valid_alpha = (valid) ? VALID_ALPHA*2 : INVALID_ALPHA*2;//why do we need to multi by 2 ?

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]));

    pin_in->draw(fw,0);

//    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] - 25,
//                               node_param.cursor_position[1]));

//    pin_out->draw(fw,valid,valid_alpha);

//    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
//                               node_param.cursor_position[1] + node_param.header_size[1]));

//    float sz_in = 0;
//    double pos_y_in = ImGui::GetCursorPosY();
//    for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
//        core::BaseParameter::SPtr param = *it;
//        if (param->hasFlag(core::BaseParameter::EXPORT_IN)) {
//            ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this).lock(); //!SEG FAULT
//            float calc = data_link->draw(fw, 0);
//            sz_in = std::max(sz_in, calc);
//        }
//    }

//    float sz_out = 0;
//    ImGui::SetCursorPosY(pos_y_in);
//    for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
//        core::BaseParameter::SPtr param = *it;
//        if (param->hasFlag(core::BaseParameter::EXPORT_OUT)) {
//            ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this).lock(); //!SEG FAULT
//            float calc = data_link->draw(fw, size.x);
//            sz_out = std::max(sz_out, calc);
//        }
//    }

//    ImGui::GetWindowDrawList()->AddRectFilled(
//            ImGui::GetCursorScreenPos(),
//            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
//    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

//    node_param.pin_size = Vec2d(60,
//                                ImGui::GetCursorPos().y - node_param.header_size[1] - node_param.cursor_position[1]);
}

void DataSignalNodeGui::draw_links(const std::string & , NodeView * n) {
    auto owner = m_data.lock();
    if (!owner) return;

    NodePinGui::SPtr data_link = owner->internalData().get<NodePinGui>().lock();
    if (data_link) data_link->draw_links(n);
}

void DataSignalNodeGui::getLinks(std::vector<LinkGui*> & links) {
    for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
        links.push_back(it->second.get());
    }
}

WidgetData::SPtr DataSignalNodeGui::getWidget() {
    auto data = m_data.lock();
    if (!data) return NULL;

    WidgetData::SPtr widget = data->internalData().get<WidgetData>().lock();
    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(data);
        if (widget == NULL) return NULL;
        data->internalData().set<WidgetData>(widget);
    }
    return widget;
}

}
