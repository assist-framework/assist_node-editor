#include <assist/core/visual/custom_gui/CustomGUIFactory.h>
#include <assist/core/visual/NodeView.h>
//#include <assist/core/visual/ContextInspector.h>
#include <assist/core/visual/custom_gui/CustomGUIFactory.h>



std::istream& operator>>(std::istream& in ,ImRect& cam)
{
	double mx,my,Mx,My;
	in >> mx;
	in >> my;
	in >> Mx;
	in >> My;
	cam = ImRect(mx,my,Mx,My);
	return in;
}

std::ostream& operator<<(std::ostream& out ,const ImRect& cam)
{
	return out<<cam.Min.x<<" "<<cam.Min.y<<" "<<cam.Max.x<<" "<<cam.Max.y;
}

std::istream& operator>>(std::istream& in ,ImColor& c)
{
    float r,g,b,a;
    in >> r;
    in >> g;
    in >> b;
    in >> a;
    c = ImColor(r,g,b,a);
    return in;
}

std::ostream& operator<<(std::ostream& out ,const ImColor& c)
{
    return out<<c.Value.x<<" "<<c.Value.y<<" "<<c.Value.z<<" "<<c.Value.w;
}


namespace assist::visual
{
	int NodeViewINT = CustomGUIFactory::RegisterClass().add<NodeView>("NodeView");
}


namespace assist::visual
{
	int ContextInspectorInt = CustomGUIFactory::RegisterClass()
			.add<NodeView>("NodeView");
};
