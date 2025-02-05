#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

class NodeGuiFactory {
public:

    class BaseCreator {
    public:
        typedef std::shared_ptr<BaseCreator> SPtr;

        virtual bool canCreate(core::BaseNode::SPtr ) = 0;

        virtual BaseNodeGui::SPtr create(core::BaseNode::SPtr ) = 0;
    };

    template<class OBJECT,class NODE_OBJECT>
    class Creator : public BaseCreator {
    public:

        bool canCreate(core::BaseNode::SPtr node) override {
            return node->canCast(typeid(OBJECT));
        }

        BaseNodeGui::SPtr create(core::BaseNode::SPtr node) override {
            return BaseNodeGui::SPtr(new NODE_OBJECT(std::dynamic_pointer_cast<OBJECT>(node)));
        }
    };

    static NodeGuiFactory * getFactory() {
        static NodeGuiFactory * s_factory = NULL;

        if (s_factory == NULL) s_factory = new NodeGuiFactory();
        return s_factory;
    }


    class RegisterClass {
    public:

        template<class OBJECT,class VISUAL_OBJECT>
        static RegisterClass add() {
            getFactory()->m_creators.push_back(BaseCreator::SPtr(new Creator<OBJECT,VISUAL_OBJECT>()));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static BaseNodeGui::SPtr create(core::BaseNode::WPtr d) {
        auto node = d.lock();
        if (!node) return NULL;

        BaseNodeGui::SPtr gui = node->internalData().get<BaseNodeGui>();
        if (gui) return gui;

        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i]->canCreate(node)) {
                auto new_gui = getFactory()->m_creators[i]->create(node);
                if (new_gui) node->internalData().set<BaseNodeGui>(new_gui);
                return new_gui;
            }
        }



        // if (! gui) {
        //     if (auto n = std::dynamic_pointer_cast<core::BaseDataNode>(node)) {
        //         gui = DataNodeGui::SPtr(new DataNodeGui(n));
        //         if (gui) node->internalData().set<BaseNodeGui>(gui);
        //     } else if (auto n = std::dynamic_pointer_cast<core::TaskNode>(node)) {
        //         gui = NodeTaskGui::SPtr(new NodeTaskGui(n));
        //         if (gui) node->internalData().set<BaseNodeGui>(gui);
        //     } else if (core::GroupNode::SPtr g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
        //         gui = GroupNodeGui::SPtr(new GroupNodeGui(g));
        //         if (gui) node->internalData().set<BaseNodeGui>(gui);
        //     }
        // }

        return NULL;
    }

private:
    std::vector<BaseCreator::SPtr> m_creators;

    NodeGuiFactory() {}
};

}
