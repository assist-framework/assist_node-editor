#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/factory/TreeFactory.h>

namespace assist::visual {

// class NodeGuiFactory {
// public:

//     class BaseCreator {
//     public:
//         typedef std::shared_ptr<BaseCreator> SPtr;

//         virtual bool canCreate(core::BaseNode *) = 0;

//         virtual BaseNodeGui::SPtr create(core::BaseNode *) = 0;
//     };

//     template<class OBJECT,class NODE_OBJECT>
//     class Creator : public BaseCreator {
//     public:

//         bool canCreate(core::BaseNode * node) override {
//             return node->canCast(typeid(OBJECT));
//         }

//         BaseNodeGui::SPtr create(core::BaseNode * node) override {
//             return BaseNodeGui::SPtr(new NODE_OBJECT(dynamic_cast<OBJECT*>(node)));
//         }
//     };

//     static NodeGuiFactory * getFactory() {
//         static NodeGuiFactory * s_factory = NULL;

//         if (s_factory == NULL) s_factory = new NodeGuiFactory();
//         return s_factory;
//     }


//     class RegisterClass {
//     public:

//         template<class OBJECT,class VISUAL_OBJECT>
//         static RegisterClass add() {
//             getFactory()->m_creators.push_back(BaseCreator::SPtr(new Creator<OBJECT,VISUAL_OBJECT>()));
//             return RegisterClass();
//         }

//         operator int() { return 0; }
//     };

//     static BaseNodeGui::SPtr create(core::BaseNode * d);

// private:
//     std::vector<BaseCreator::SPtr> m_creators;

//     NodeGuiFactory() {}
// };

struct NodeGuiFactoryTag{

    static visual::BaseNodeGui* defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        std::cerr << "[NodeGuiFactoryTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return NULL;
    }
};

// Factory pour le SAVE de n’importe quel type T
using NodeGuiFactory = assist::core::TreeFactory<
    NodeGuiFactoryTag,    // Tag unique
    BaseNodeGui*    // RETURN
>;

}
