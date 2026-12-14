#include "scene/Scene.hpp"
#include <stdexcept>

namespace av {
SceneNode& Scene::node(NodeId id) {if(id<0 || static_cast<std::size_t>(id)>=nodes_.size()) throw std::out_of_range("Invalid scene node");return nodes_[id];}
const SceneNode& Scene::node(NodeId id) const {if(id<0 || static_cast<std::size_t>(id)>=nodes_.size()) throw std::out_of_range("Invalid scene node");return nodes_[id];}
NodeId Scene::find(const std::string& name) const {auto it=names_.find(name);if(it==names_.end()) throw std::out_of_range("Unknown node: "+name);return it->second;}
NodeId Scene::add(const std::string& name,NodeId parent,const Transform& local) {
    if(name.empty() || names_.count(name)) throw std::invalid_argument("Scene node name must be unique and nonempty");
    if(parent!=noNode) node(parent);
    const auto id=static_cast<NodeId>(nodes_.size());nodes_.push_back({name,parent,local,glm::mat4(1),glm::quat(1,0,0,0)});names_.emplace(name,id);return id;
}
void Scene::setParent(NodeId id,NodeId parent) {
    node(id);if(parent!=noNode) node(parent);
    for(NodeId cursor=parent;cursor!=noNode;cursor=node(cursor).parent) if(cursor==id) throw std::invalid_argument("Parenting would create a cycle");
    node(id).parent=parent;
}
void Scene::updateNode(NodeId id,std::vector<unsigned char>& state) {
    if(state[id]==2) return;
    if(state[id]==1) throw std::logic_error("Scene cycle detected");
    state[id]=1;auto& current=node(id);
    if(current.parent!=noNode) {
        updateNode(current.parent,state);
        current.world=node(current.parent).world*current.local.matrix();
        current.worldRotation=glm::normalize(node(current.parent).worldRotation*current.local.rotation);
    } else {current.world=current.local.matrix();current.worldRotation=glm::normalize(current.local.rotation);}
    state[id]=2;
}
void Scene::updateWorld() {std::vector<unsigned char> state(nodes_.size(),0);for(NodeId id=0;id<static_cast<NodeId>(nodes_.size());++id) updateNode(id,state);}
}
