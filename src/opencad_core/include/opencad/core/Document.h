#pragma once

#include <opencad/core/DocumentObject.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace opencad::core {

class Document final {
public:
    Document() = default;

    const std::string& name() const { return _name; }
    void setName(std::string n) { _name = std::move(n); }

    bool contains(const ObjectId& id) const { return _objects.find(id) != _objects.end(); }

    std::shared_ptr<DocumentObject> object(const ObjectId& id) const;

    const std::vector<ObjectId>& creationOrder() const { return _creationOrder; }

    void addObject(std::shared_ptr<DocumentObject> obj);
    bool removeObject(const ObjectId& id);

    const std::unordered_map<ObjectId, std::shared_ptr<DocumentObject>, ObjectIdHash>& objects() const
    {
        return _objects;
    }

private:
    std::string _name{"Untitled"};
    std::unordered_map<ObjectId, std::shared_ptr<DocumentObject>, ObjectIdHash> _objects;
    std::vector<ObjectId> _creationOrder;
};

} // namespace opencad::core
