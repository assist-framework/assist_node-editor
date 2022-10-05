#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <map>
#include <set>
#include <memory>
#include <imgui.h>
#include <ros2/flow/Node.h>

namespace ros2::flow::visual {

class WidgetData : public flow::InternalDataContainer::InternalData {
public:
    virtual void draw() = 0;
};

template<class DATA, class WIDGET>
class GenericDataWidget : public WidgetData {
public:

    GenericDataWidget(DATA * p) : m_parameter(p) {}

    void draw() {
        WIDGET::draw(m_parameter);
    }

private:
    DATA * m_parameter;
};

class SimpleDataWidget : public WidgetData {
public:

    SimpleDataWidget(BaseParameter * p) : m_parameter(p) {}

    void draw() {
        ImGui::Text("Value : %s", m_parameter->getValueString().c_str());
    }

private:
    BaseParameter * m_parameter;
};

class WidgetFactory {
public:

    static WidgetFactory * getFactory();

    class BaseCreator {
    public:
        typedef std::shared_ptr<BaseCreator> SPtr;

        virtual bool canCreate(BaseParameter *) = 0;

        virtual std::shared_ptr<WidgetData> create(BaseParameter * ) = 0;
    };

    template<class DATA,class WIDGET>
    class Creator : public BaseCreator {
    public:
        bool canCreate(BaseParameter * d) override {
            return dynamic_cast<DATA*>(d)!=NULL;
        }

        std::shared_ptr<WidgetData> create(BaseParameter * d) override {
            return std::shared_ptr<WidgetData>(new GenericDataWidget<DATA,WIDGET>((DATA*) d));
        }
    };

    class RegisterClass {
    public:
        template<class DATA,class WIDGET>
        static RegisterClass add() {
            getFactory()->m_creators.push_back(BaseCreator::SPtr(new Creator<DATA,WIDGET>()));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    std::shared_ptr<WidgetData> create(BaseParameter * d) {
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i]->canCreate(d))
                return getFactory()->m_creators[i]->create(d);
        }

        return std::shared_ptr<WidgetData>(new SimpleDataWidget(d));
    }

private:
    std::vector<BaseCreator::SPtr> m_creators;

    WidgetFactory() {}
};

}
