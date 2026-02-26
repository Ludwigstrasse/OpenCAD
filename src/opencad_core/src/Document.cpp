#include <opencad/core/Document.h>

#include <algorithm>

namespace opencad::core {

std::shared_ptr<DocumentObject> Document::object(const ObjectId& id) const
{
    auto it = _objects.find(id);
    if (it == _objects.end())
        return {};
    return it->second;
}

void Document::addObject(std::shared_ptr<DocumentObject> obj)
{
    if (!obj)
        return;

    const auto id = obj->id();
    if (contains(id))
        return;

    _objects.emplace(id, obj);
    _creationOrder.push_back(id);
}

bool Document::removeObject(const ObjectId& id)
{
    const auto erased = _objects.erase(id);
    if (erased == 0)
        return false;

    auto it = std::remove(_creationOrder.begin(), _creationOrder.end(), id);
    _creationOrder.erase(it, _creationOrder.end());
    return true;
}

} // namespace opencad::core
