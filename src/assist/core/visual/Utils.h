#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/Context.h>
#include <assist/core/model/Links.h>
#include <external_imgui-node-editor.h>
#include <assist/core/visual/drawing/PinGui.h>
#include <imgui_node_editor.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <assist/core/type/vector.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>
#include "imgui_extra_math.h"
#include "imgui_extra_math.inl"

std::istream& operator>>(std::istream& in ,ImRect& cam);
std::ostream& operator<<(std::ostream& out ,const ImRect& cam);

namespace assist::visual
{


namespace ed = ax::NodeEditor;

class FlowView;

typedef typename std::function<void(core::Context *)> CustomContextPluginMethods;



class GuiItem : public core::InternalDataWithParams {
public:

	virtual void draw(FlowView *) = 0;

	virtual void save(const std::string & , FlowView *) {}

	virtual void load(const std::string & , FlowView *) {}

};


class GuiLocation : public core::InternalDataWithParams
{
public:
	core::Params <ImRect> d_viewLocation;

	GuiLocation()
			: d_viewLocation(initParams(&d_viewLocation, "viewLocation", "view location")), hasBeenApplied(false)
	{}

	bool applySavedLocationIfFirstTime(ax::NodeEditor::Detail::EditorContext *editor)
	{
		static int nbCalls = 0;
		if (nbCalls <
			4) //Don't ask me why, but node editor doesn't take NavigateTo command into account the 4 first times
		{
			++nbCalls;
			editor->NavigateTo(d_viewLocation.getValue(), true, 0.0f);

			return false;
		}
		return true;

	}

	bool hasBeenApplied;

};


class CustomPluginMethodsContainer : public core::InternalDataContainer::InternalData
{
public:
	CustomPluginMethodsContainer() = default;

	virtual ~CustomPluginMethodsContainer() = default;

	void addCustomMethod(std::string tn, CustomContextPluginMethods &method)
	{
		auto it = m_customMethods.find(tn);
		if (it == m_customMethods.cend())
		{
			m_customMethods.insert(std::make_pair(tn, method));
		}
		else
		{
			std::cout << "ERROR : custom method " << tn << " already in the context" << std::endl;
		}
	}

	void delCustomMethod(std::string tn)
	{
		auto it = m_customMethods.find(tn);
		if (it == m_customMethods.cend()) return;
		m_customMethods.erase(it);
	}

	const std::map <std::string, CustomContextPluginMethods> &getCustomPluginMethods() const
	{ return m_customMethods; }


private:
	std::map <std::string, CustomContextPluginMethods> m_customMethods;
};


class BaseViewDrawingContainer : public core::InternalDataWithParams
{
public:
	core::Params<std::vector < std::string>> d_drawnItems;

	BaseViewDrawingContainer()
			: d_drawnItems(initParams(&d_drawnItems, "drawnItems", "List of current item to draw"))
	{}

	virtual ~BaseViewDrawingContainer() = default;

	void addPotentialObject(GuiItem *item, std::string tn)
	{
		auto it = m_potentialObject.find(item);
		if (it == m_potentialObject.cend())
		{
			m_potentialObject.insert(std::make_pair(item, tn));
			if (std::find(d_drawnItems.getValue().cbegin(), d_drawnItems.getValue().cend(), tn) !=
				d_drawnItems.getValue().cend())
			{
				auto it = m_potentialObject.find(item);
				if (it != m_potentialObject.cend()) m_drawnObject.insert(std::make_pair(item, true));
			}
		}
		else
		{
			std::cout << "ERROR : item " << item << " already in the context" << std::endl;
		}
	}

	void delPotentialObject(GuiItem *item)
	{
		delDrawnObject(item);

		auto it = m_potentialObject.find(item);
		if (it != m_potentialObject.cend()) m_potentialObject.erase(it);
	}

	void delDrawnObject(GuiItem *item)
	{
		auto itt = m_drawnObject.find(item);
		if (itt != m_drawnObject.cend()) m_drawnObject.erase(itt);
		else return;

		auto &dataDrawn = d_drawnItems.beginEdit();
		//If not returned then the object is in the potential list
		std::vector<std::string>::const_iterator it_data = std::find(dataDrawn.cbegin(), dataDrawn.cend(),
																	 m_potentialObject[item]);
		if (it_data != d_drawnItems.getValue().end())
		{
			dataDrawn.erase(it_data);
		}

	}

	void drawPotentialObject(GuiItem *item)
	{
		auto it = m_potentialObject.find(item);
		if (it != m_potentialObject.cend()) m_drawnObject.insert(std::make_pair(item, true));
		if (std::find(d_drawnItems.getValue().cbegin(), d_drawnItems.getValue().cend(), it->second) ==
			d_drawnItems.getValue().cend())
		{
			d_drawnItems.beginEdit().push_back(it->second);
		}
	}

	const std::unordered_map<GuiItem *, std::string> &getPotentialObjects() const
	{
		return m_potentialObject;
	}

	std::unordered_map<GuiItem *, bool> &getDrawnObjects()
	{
		return m_drawnObject;
	}

private:
	std::unordered_map<GuiItem *, std::string> m_potentialObject;
	std::unordered_map<GuiItem *, bool> m_drawnObject;
};


class MainViewDrawingContainer : public BaseViewDrawingContainer
{
public:
	MainViewDrawingContainer() = default;

	virtual ~MainViewDrawingContainer() = default;
};

class LeftPaneViewDrawingContainer : public BaseViewDrawingContainer
{
public:
	LeftPaneViewDrawingContainer() = default;

	virtual ~LeftPaneViewDrawingContainer() = default;
};

}