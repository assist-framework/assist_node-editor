#include <ros2/flow/visual/graphics/GraphicsData.h>
#include <map>
#include <tinyxml.h>


namespace ros2::flow::graphics {

void SceneView::save(const std::string & filename, flow::Context * ctx,const Mat3x3d & R, const Vec4d & T) {
#if 0
    TiXmlDocument xmlDoc;

    TiXmlElement view("View");

    auto objects = ctx->getObjects();

    //First we export component in order to generate uid for connections
    for (auto it=objects.cbegin();it!=objects.cend();it++) {
        BaseNode * object = *it;

        GraphicsData * data = object->internalData().get<GraphicsData>();
        if (data == NULL) continue;

        TiXmlElement component("Node");

        component.SetAttribute("name", object->getName());
        component.SetAttribute("x", data->getPos().x());
        component.SetAttribute("y", data->getPos().y());
        component.SetAttribute("w", data->getSize().x());
        component.SetAttribute("h", data->getSize().y());

        view.InsertEndChild(component);
    }


    TiXmlElement camera("View");
    {
        double M[9] = {R[0][0],R[0][1],R[0][2],
                       R[1][0],R[1][1],R[1][2],
                       R[2][0],R[2][1],R[2][2]};

        std::stringstream ss_M;
        for (unsigned i=0;i<9;i++) ss_M << M[i] << " ";
        camera.SetAttribute("transform",ss_M.str());
    }

    {
        double N[4] = {T[0],T[1],T[2],T[3]};

        std::stringstream ss_N;
        for (unsigned i=0;i<4;i++) ss_N << N[i] << " ";
        camera.SetAttribute("rect",ss_N.str());
    }

    view.InsertEndChild(camera);


    TiXmlDeclaration decl( "1.0", "", "" );
    xmlDoc.InsertEndChild(decl);
    xmlDoc.InsertEndChild(view);
    xmlDoc.SaveFile(filename);
#endif
}

}
