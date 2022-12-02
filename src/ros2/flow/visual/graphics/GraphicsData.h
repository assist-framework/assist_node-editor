#pragma once

#include <map>
#include <ros2/flow/Context.h>
#include <ros2/flow/type/Mat.h>

namespace ros2::flow::graphics {

class GraphicsData;

class GraphicsData : public flow::InternalDataContainer::InternalData {
public:

    GraphicsData(flow::BaseNode * obj)
    : m_object(obj)
    , m_size(0.0,0.0) {}

//    virtual ~GraphicsData() {
//        if (m_component!=NULL) {
//            ros2::flow::qt::QtScheduler::qt_execute_sync([=]{
//                delete m_component;
//            });
//        }

//        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
//            (*it)->destroy();
//        }
//    }

    const Vector2 & getPos() {
        return m_position;
    }

    const Vector2 & getSize() {
        return m_size;
    }

    inline void setPosition(double x,double y) {
        m_position[0] = x;
        m_position[1] = y;
    }

    inline void setPosition(const Vec2f & p) { setPosition(p[0],p[1]); }

    double width() { return m_size[0]; }

    double height() { return m_size[1]; }

    void resize(double w,double h) {
        m_size[0] = w;
        m_size[1] = h;
    }

    std::string getClassName() { return m_object->getClassName(); }

    std::string getTemplateName() { return m_object->getTemplateName(); }

    std::string getName() { return m_object->getName(); }

    std::string getInternalDataName() { return "GraphicsData"; }

    bool hasErr() {
        return false;
//        return ! m_object->serr.empty();
    }

    bool hasWarn() {
        return false;
//        return ! m_object->sout.empty();
    }

    const Vector2 & getPosition() { return m_position; }

protected:
    flow::BaseNode * m_object;
    Vector2 m_position,m_size;
};

class SceneView {
public:

    static void save(const std::string & path, flow::Context * ctx, const Mat3x3d &R, const Vec4d &T);

};

}
