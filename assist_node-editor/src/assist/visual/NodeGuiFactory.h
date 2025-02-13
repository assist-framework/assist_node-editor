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

    static BaseNodeGui::SPtr create(core::BaseNode::WPtr d);

private:
    std::vector<BaseCreator::SPtr> m_creators;

    NodeGuiFactory() {}
};

}
