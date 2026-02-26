#include <opencad/core/Regen.h>
#include <opencad/core/Feature.h>

#include <deque>
#include <unordered_map>

namespace opencad::core {

bool RegenReport::ok() const
{
    for (const auto& it : items)
        if (!it.status.ok())
            return false;
    return true;
}

static bool isFeature(const std::shared_ptr<DocumentObject>& obj)
{
    return static_cast<bool>(std::dynamic_pointer_cast<Feature>(obj));
}

RegenReport RegenManager::rebuildAll(Document& doc)
{
    RegenReport report;

    const auto& order = doc.creationOrder();

    std::unordered_map<ObjectId, int, ObjectIdHash> indeg;
    std::unordered_map<ObjectId, std::vector<ObjectId>, ObjectIdHash> adj;

    indeg.reserve(order.size());
    adj.reserve(order.size());

    for (const auto& id : order) {
        indeg.emplace(id, 0);
        adj.emplace(id, std::vector<ObjectId>{});
    }

    for (const auto& id : order) {
        auto obj = doc.object(id);
        if (!obj)
            continue;

        for (const auto& dep : obj->dependencies()) {
            if (indeg.find(dep) == indeg.end())
                continue;
            adj[dep].push_back(id);
            indeg[id] = indeg[id] + 1;
        }
    }

    std::deque<ObjectId> q;
    for (const auto& id : order)
        if (indeg[id] == 0)
            q.push_back(id);

    std::vector<ObjectId> topo;
    topo.reserve(order.size());

    while (!q.empty()) {
        const auto u = q.front();
        q.pop_front();
        topo.push_back(u);

        for (const auto& v : adj[u]) {
            indeg[v] = indeg[v] - 1;
            if (indeg[v] == 0)
                q.push_back(v);
        }
    }

    const bool hasCycles = topo.size() != order.size();
    const auto& execOrder = hasCycles ? order : topo;

    for (const auto& id : execOrder) {
        auto obj = doc.object(id);
        if (!obj || !isFeature(obj))
            continue;

        auto f = std::dynamic_pointer_cast<Feature>(obj);
        auto st = f->execute(doc);
        report.items.push_back(RegenItem{id, std::move(st)});
    }

    return report;
}

} // namespace opencad::core
