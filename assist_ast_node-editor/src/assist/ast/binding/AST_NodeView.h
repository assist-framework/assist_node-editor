#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_Utils.h>
#include <assist/visual/gui/NodeView.h>
#include <algorithm>
#include <sstream>
#include <vector>

namespace assist::ast {

namespace AST_NodeView {

    static std::string contextPath(const core::ContainerContext* context) {
        std::vector<std::string> parts;
        while (context && context->getParent()) {
            auto* owner = dynamic_cast<const core::BaseNode*>(context);
            if (!owner) break;
            parts.push_back(owner->getName());
            context = context->getParent();
        }
        std::reverse(parts.begin(), parts.end());
        std::ostringstream result;
        for (std::size_t i = 0; i < parts.size(); ++i) {
            if (i) result << '/';
            result << parts[i];
        }
        return result.str();
    }

    static core::ContainerContext* resolveContextPath(const std::string& path) {
        core::ContainerContext* context = core::RootContext::getRootContext();
        std::size_t begin = 0;
        while (begin < path.size()) {
            const auto end = path.find('/', begin);
            const std::string name = path.substr(
                begin, end == std::string::npos ? std::string::npos : end - begin);
            core::BaseNode* child = nullptr;
            if (auto* root = dynamic_cast<core::RootContext*>(context))
                child = root->getNode(name);
            else if (auto* parent = dynamic_cast<core::BaseNodeContext*>(context))
                child = parent->getNode(name);
            context = dynamic_cast<core::ContainerContext*>(child);
            if (!context) return nullptr;
            if (end == std::string::npos) break;
            begin = end + 1;
        }
        return context;
    }

    // DataViews persist the same public proxy path as model links.  The AST
    // endpoint factory does not necessarily resolve BlockNode runtime proxies
    // during a view-only reload, even though the proxy already exists.
    // Resolve an explicitly named child export through the Core interface
    // before falling back to the regular AST resolver.
    static core::BaseConnectable* resolvePublicDataExport(
        core::ContainerContext* context, const AstConnectionPath& path) {
        if (!context || path.path_node.empty() || path.node_attribute.empty())
            return nullptr;
        core::BaseNode* child = nullptr;
        if (auto* root = dynamic_cast<core::RootContext*>(context))
            child = root->getNode(path.path_node);
        else if (auto* parent = dynamic_cast<core::BaseNodeContext*>(context))
            child = parent->getNode(path.path_node);
        auto* boundary = dynamic_cast<core::BaseNodeContext*>(child);
        if (!boundary) return nullptr;
        for (auto* proxy : boundary->outputProxies())
            if (proxy && path.node_attribute == proxy->getName())
                return proxy->getConnectable();
        for (auto* proxy : boundary->inputProxies())
            if (proxy && path.node_attribute == proxy->getName())
                return proxy->getConnectable();
        return nullptr;
    }

    static core::BaseConnectable* resolveLocalDataEndpoint(
        core::ContainerContext* context, const AstConnectionPath& path) {
        if (!context || path.path_node.empty()) return nullptr;
        core::BaseNode* child = nullptr;
        if (auto* root = dynamic_cast<core::RootContext*>(context))
            child = root->getNode(path.path_node);
        else if (auto* parent = dynamic_cast<core::BaseNodeContext*>(context))
            child = parent->getNode(path.path_node);
        if (!child || child->getContainerContext() != context) return nullptr;
        if (path.node_attribute.empty())
            return dynamic_cast<core::BaseConnectable*>(child);
        for (auto* candidate : child->getConnectable())
            if (candidate && path.node_attribute == candidate->getName())
                return candidate;
        return nullptr;
    }

    static core::BaseData* resolveData(core::ContainerContext* context,
                                       const AstConnectionPath& path) {
        if (!context) return nullptr;
        auto* endpoint = resolvePublicDataExport(context, path);
        // DataView metadata must also resolve a private endpoint without
        // requiring a public model proxy. This is intentionally local to the
        // source context recorded in .view.
        if (!endpoint) endpoint = resolveLocalDataEndpoint(context, path);
        if (!endpoint) endpoint = AstGetConnectableFactory::invoke(context, path);
        for (unsigned depth = 0; endpoint && depth < 32; ++depth) {
            auto* proxy = dynamic_cast<core::BaseProxy*>(endpoint);
            if (!proxy) break;
            auto* target = proxy->getConnectable();
            if (!target || target == endpoint) break;
            endpoint = target;
        }
        if (auto* parameter = dynamic_cast<core::BaseConnectableParam*>(endpoint))
            return parameter->owningData();
        return dynamic_cast<core::BaseData*>(endpoint);
    }

    static core::BaseConnectable* resolveRoutePeer(
        core::ContainerContext* context, const AstConnectionPath& path) {
        if (!context) return nullptr;
        auto* endpoint = resolvePublicDataExport(context, path);
        if (!endpoint) endpoint = resolveLocalDataEndpoint(context, path);
        if (!endpoint) endpoint = AstGetConnectableFactory::invoke(context, path);
        return visual::NodeView::dataViewRealEndpoint(endpoint);
    }

    static bool localConnectablePath(core::ContainerContext* context,
                                     core::BaseConnectable* endpoint,
                                     AstConnectionPath& path) {
        endpoint = visual::NodeView::dataViewRealEndpoint(endpoint);
        auto* owner = endpoint ? endpoint->getConnectableOwner() : nullptr;
        auto* node = dynamic_cast<core::BaseNode*>(owner);
        if (!node || node->getContainerContext() != context) return false;
        path.path_node = node->getName();
        path.node_attribute = dynamic_cast<core::BaseDataNode*>(endpoint)
            ? std::string{} : endpoint->getName();
        return resolveRoutePeer(context, path) == endpoint;
    }

    bool load(visual::NodeView * v, AstElement * elmt) {
        auto parent = elmt->as<AstInternalDataElement>();
        if (! parent) return false;

        for (auto attr : parent->getAttributes()) {
            if (attr.first == "current_context") continue;
            if (auto p = v->getParam(attr.first)) {
                AstLoadFactory::invoke(p,parent);
            } else {
                std::cerr << "[AST Loader] Cannot restore node-view property '" << attr.first
                          << "' for view '" << v->getName() << "': the property is not supported."
                          << std::endl;
            }
        }

        v->clearDataViews();
        bool complete = true;
        for (const auto& child : parent->getChilds()) {
            if (!child || child->getClassName() != "__data_view__") continue;
            const auto contextAttr = child->getAttribute("context");
            auto* context = resolveContextPath(
                contextAttr && contextAttr->hasValue() ? contextAttr->getValue() : std::string{});
            if (!context) {
                std::cerr << "[AST NodeView] Cannot restore Data View context '"
                          << (contextAttr && contextAttr->hasValue()
                                  ? contextAttr->getValue() : std::string{})
                          << "'." << std::endl;
                complete = false;
                continue;
            }

            std::string pathNode, pathAttribute;
            core::BaseData* source = nullptr;
            auto sourceAttr = child->getAttribute("source");
            if (sourceAttr && !sourceAttr->getConnectionPaths().empty()) {
                const auto& path = sourceAttr->getConnectionPaths().front();
                pathNode = path.path_node;
                pathAttribute = path.node_attribute;
                // A relative path is resolved at the source/destination LCA,
                // not necessarily in the context containing the presentation.
                auto* resolutionContext = context;
                if (auto attr = child->getAttribute("source_context"); attr && attr->hasValue())
                    resolutionContext = resolveContextPath(attr->getValue());
                source = resolveData(resolutionContext, path);
                if (!source) {
                    std::cerr << "[AST NodeView] Cannot resolve Data View source '"
                              << pathNode << "." << pathAttribute << "'."
                              << std::endl;
                }
                if (sourceAttr->getConnectionPaths().size() > 1)
                    std::cerr << "[AST NodeView] Data View source must contain exactly one path; "
                                 "extra paths were ignored." << std::endl;
                if (!source) {
                    // Do not silently turn a saved connected alias into an
                    // apparently valid but disconnected presentation node.
                    complete = false;
                    continue;
                }
            }

            double x = 0.0, y = 0.0, width = 0.0, height = 0.0;
            if (auto attr = child->getAttribute("x"); attr && attr->hasValue()) {
                try { x = std::stod(attr->getValue()); } catch (...) {}
            }
            if (auto attr = child->getAttribute("y"); attr && attr->hasValue()) {
                try { y = std::stod(attr->getValue()); } catch (...) {}
            }
            if (auto attr = child->getAttribute("width"); attr && attr->hasValue()) {
                try { width = std::stod(attr->getValue()); } catch (...) {}
            }
            if (auto attr = child->getAttribute("height"); attr && attr->hasValue()) {
                try { height = std::stod(attr->getValue()); } catch (...) {}
            }
            auto view = v->addDataView(source, context, Vec2d(x, y),
                                       std::move(pathNode), std::move(pathAttribute),
                                       Vec2d(width, height));
            if (!view) {
                complete = false;
                continue;
            }
            for (const auto& route : child->getChilds()) {
                if (!route || route->getClassName() != "__route__") continue;
                auto direction = route->getAttribute("direction");
                auto peerContext = route->getAttribute("peer_context");
                auto peerPath = route->getAttribute("peer");
                if (!direction || !direction->hasValue() ||
                    !peerContext || !peerContext->hasValue() ||
                    !peerPath || peerPath->getConnectionPaths().size() != 1) {
                    complete = false;
                    continue;
                }
                auto* peer = resolveRoutePeer(resolveContextPath(peerContext->getValue()),
                                              peerPath->getConnectionPaths().front());
                if (!peer) {
                    complete = false;
                    continue;
                }
                if (direction->getValue() == "in")
                    view->preferredInputPeers.emplace(
                        peer, std::make_unique<visual::DataViewPeerReference>(peer));
                else if (direction->getValue() == "out")
                    view->preferredOutputPeers.emplace(
                        peer, std::make_unique<visual::DataViewPeerReference>(peer));
                else
                    complete = false;
            }
        }

        if (auto attr = parent->getAttribute("current_context"); attr && attr->hasValue()) {
            if (auto* context = resolveContextPath(attr->getValue()))
                v->setContext(context);
            else
                complete = false;
        }

        parent->bind(v);
        return complete;
    }

    bool save(visual::NodeView * v,AstElement * c) {
        if (v->get_save_view())
            v->d_viewLocation.setValue(v->getClipRect());

        for (auto p : v->getParams()) {
            AstSaveFactory::invoke(p,c);
        }

        auto* parent = c->as<AstInternalDataElement>();
        if (!parent) return false;
        if (auto* context = v->getContext()) {
            auto current = AstAttribute::create("current_context");
            current->setValue(contextPath(context));
            parent->addAttribute(current);
        }
        bool complete = true;
        for (const auto& view : v->getDataViews()) {
            if (!view || !v->isDataViewContextAlive(view->context)) continue;
            auto item = AstInternalDataElement::create("__data_view__");

            auto contextAttr = AstAttribute::create("context");
            contextAttr->setValue(contextPath(view->context));
            item->addAttribute(contextAttr);

            auto sourceAttr = AstAttribute::create("source");
            auto* source = view->source.source();
            auto* endpoint = visual::NodeView::dataViewEndpoint(source);
            auto* original = visual::NodeView::dataViewSourceContext(source);
            auto* common = original
                ? core::ContainerContext::findLCA(original, view->context) : nullptr;
            // Save the identity in the source's own context first. A DataView
            // is presentation metadata, so this must not create an export in
            // the model. Public paths remain a compatibility fallback for old
            // views and endpoint types without a resolvable local AST path.
            auto* resolutionContext = original;
            bool savedSource = false;
            if (original && endpoint && !view->sourcePathNode.empty()) {
                sourceAttr->addConnectionPath(
                    {view->sourcePathNode, view->sourcePathAttribute});
                savedSource = true;
            }
            auto validSourcePath = [&]() {
                const auto& routes = sourceAttr->getConnectionPaths();
                return savedSource && routes.size() == 1 &&
                    resolveData(resolutionContext, routes.front()) == source;
            };
            if (!validSourcePath() && original && endpoint) {
                sourceAttr = AstAttribute::create("source");
                savedSource = save_link(sourceAttr, original, endpoint);
            }
            if (!validSourcePath() && common && endpoint) {
                sourceAttr = AstAttribute::create("source");
                resolutionContext = common;
                savedSource = false;
                if (auto* boundary =
                        visual::NodeView::dataViewReferenceBoundary(original, view->context)) {
                    if (auto* proxy = boundary->findExportedAsOutput(endpoint)) {
                        sourceAttr->addConnectionPath({boundary->getName(), proxy->getName()});
                        savedSource = true;
                    }
                }
            }
            if (!validSourcePath()) {
                std::cerr << "[AST NodeView] Cannot serialize Data View source for '"
                          << (source ? source->getName() : "disconnected source")
                          << "'." << std::endl;
                complete = false;
                continue;
            }
            auto resolution = AstAttribute::create("source_context");
            resolution->setValue(contextPath(resolutionContext));
            item->addAttribute(resolution);
            item->addAttribute(sourceAttr);

            const Vec2d position = view->gui ? view->gui->getPosition()
                                             : view->position;
            const Vec2d size = view->gui ? view->gui->getSize()
                                         : Vec2d{0.0, 0.0};
            auto x = AstAttribute::create("x");
            x->setValue(std::to_string(position[0]));
            item->addAttribute(x);
            auto y = AstAttribute::create("y");
            y->setValue(std::to_string(position[1]));
            item->addAttribute(y);
            auto width = AstAttribute::create("width");
            width->setValue(std::to_string(size[0]));
            item->addAttribute(width);
            auto height = AstAttribute::create("height");
            height->setValue(std::to_string(size[1]));
            item->addAttribute(height);

            // The Core connection remains in the scene .ts. Only the choice
            // of visual endpoint for each existing cable belongs to .view.
            auto saveRoute = [&](core::BaseConnectable* peer, const char* direction) {
                peer = visual::NodeView::dataViewRealEndpoint(peer);
                auto* owner = peer ? peer->getConnectableOwner() : nullptr;
                auto* peerContext = owner ? owner->getContainerContext() : nullptr;
                if (!peerContext) { complete = false; return; }
                auto peerAttr = AstAttribute::create("peer");
                AstConnectionPath localPath;
                bool saved = localConnectablePath(peerContext, peer, localPath);
                if (saved)
                    peerAttr->addConnectionPath(localPath);
                else
                    saved = save_link(peerAttr, peerContext, peer,
                                      std::string(direction) == "out");
                const auto& paths = peerAttr->getConnectionPaths();
                if (!saved || paths.size() != 1 ||
                    resolveRoutePeer(peerContext, paths.front()) != peer) {
                    complete = false;
                    return;
                }
                auto route = AstInternalDataElement::create("__route__");
                auto dir = AstAttribute::create("direction");
                dir->setValue(direction);
                route->addAttribute(dir);
                auto ctx = AstAttribute::create("peer_context");
                ctx->setValue(contextPath(peerContext));
                route->addAttribute(ctx);
                route->addAttribute(peerAttr);
                item->addChild(route);
            };
            for (const auto& route : view->preferredInputPeers)
                if (auto* peer = route.second->peer()) saveRoute(peer, "in");
            for (const auto& route : view->preferredOutputPeers)
                if (auto* peer = route.second->peer()) saveRoute(peer, "out");
            parent->addChild(item);
        }

        c->bind(v);
        return complete;
    }

    static const bool pluginRegistered = [] {         AstLoadFactory::add<visual::NodeView>(&load);
        AstSaveFactory::add<visual::NodeView>(&save);         return true;     }();

}

}
