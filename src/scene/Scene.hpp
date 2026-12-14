#pragma once
#include "scene/Transform.hpp"
#include <string>
#include <vector>
#include <unordered_map>

namespace av {
using NodeId=int;
constexpr NodeId noNode=-1;
struct SceneNode {
    std::string name;
    NodeId parent=noNode;
    Transform local;
    glm::mat4 world{1};
    glm::quat worldRotation{1,0,0,0};
};
// A deliberately small scene graph. IDs stay stable; there is no ECS framework.
class Scene {
public:
    NodeId add(const std::string& name,NodeId parent=noNode,const Transform& transform={});
    void setParent(NodeId node,NodeId parent);
    void updateWorld();
    SceneNode& node(NodeId id);
    const SceneNode& node(NodeId id) const;
    NodeId find(const std::string& name) const;
    std::size_t size() const {return nodes_.size();}
    glm::vec3 worldPosition(NodeId id) const {return glm::vec3(node(id).world[3]);}
private:
    void updateNode(NodeId id,std::vector<unsigned char>& state);
    std::vector<SceneNode> nodes_;
    std::unordered_map<std::string,NodeId> names_;
};
}
