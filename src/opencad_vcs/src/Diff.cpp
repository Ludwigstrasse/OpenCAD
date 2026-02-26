#include <opencad/vcs/Diff.h>

#include <opencad/core/Ids.h>

#include <algorithm>
#include <sstream>
#include <unordered_set>

namespace opencad::vcs {

static std::string joinIds(const std::vector<opencad::core::ObjectId>& ids)
{
    std::ostringstream ss;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i)
            ss << ",";
        ss << opencad::core::toString(ids[i]);
    }
    return ss.str();
}

static std::string valueToString(const opencad::core::PropertyValue& v)
{
    switch (opencad::core::propertyType(v)) {
    case opencad::core::PropertyType::Null: return "null";
    case opencad::core::PropertyType::Bool: return std::get<bool>(v) ? "true" : "false";
    case opencad::core::PropertyType::Int: return std::to_string(std::get<std::int64_t>(v));
    case opencad::core::PropertyType::Double: {
        std::ostringstream ss;
        ss << std::get<double>(v);
        return ss.str();
    }
    case opencad::core::PropertyType::String: return std::get<std::string>(v);
    }
    return "";
}

static void addEntry(DiffReport& r,
                     std::string kind,
                     const opencad::core::ObjectId& objId,
                     std::string field,
                     std::string before,
                     std::string after)
{
    DiffEntry e;
    e.kind = std::move(kind);
    e.objectId = opencad::core::toString(objId);
    e.field = std::move(field);
    e.before = std::move(before);
    e.after = std::move(after);
    r.entries.push_back(std::move(e));
}

DiffReport diffDocuments(const opencad::core::Document& a, const opencad::core::Document& b)
{
    DiffReport r;

    std::unordered_set<std::string> aIds;
    std::unordered_set<std::string> bIds;
    aIds.reserve(a.objects().size());
    bIds.reserve(b.objects().size());
    for (const auto& kv : a.objects())
        aIds.insert(opencad::core::toString(kv.first));
    for (const auto& kv : b.objects())
        bIds.insert(opencad::core::toString(kv.first));

    // Adds / removes
    for (const auto& kv : b.objects()) {
        const auto& id = kv.first;
        const auto& obj = *kv.second;
        const auto sid = opencad::core::toString(id);
        if (aIds.find(sid) == aIds.end())
            addEntry(r, "add", id, "object", "", obj.typeName());
    }

    for (const auto& kv : a.objects()) {
        const auto& id = kv.first;
        const auto& obj = *kv.second;
        const auto sid = opencad::core::toString(id);
        if (bIds.find(sid) == bIds.end())
            addEntry(r, "remove", id, "object", obj.typeName(), "");
    }

    // Modifications
    for (const auto& kv : a.objects()) {
        const auto& id = kv.first;
        const auto sid = opencad::core::toString(id);
        if (bIds.find(sid) == bIds.end())
            continue;

        const auto aObj = kv.second;
        const auto bObj = b.object(id);
        if (!bObj)
            continue;

        if (aObj->typeName() != bObj->typeName())
            addEntry(r, "modify", id, "type", aObj->typeName(), bObj->typeName());

        if (aObj->label() != bObj->label())
            addEntry(r, "modify", id, "label", aObj->label(), bObj->label());

        if (aObj->dependencies() != bObj->dependencies())
            addEntry(r, "modify", id, "deps", joinIds(aObj->dependencies()), joinIds(bObj->dependencies()));

        // Property diff (sorted key union)
        std::vector<std::string> keys;
        keys.reserve(aObj->properties().size() + bObj->properties().size());
        for (const auto& p : aObj->properties())
            keys.push_back(p.first);
        for (const auto& p : bObj->properties())
            keys.push_back(p.first);
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

        for (const auto& k : keys) {
            const auto itA = aObj->properties().find(k);
            const auto itB = bObj->properties().find(k);

            if (itA == aObj->properties().end() && itB != bObj->properties().end()) {
                addEntry(r, "add", id, "props." + k, "", valueToString(itB->second.value));
                continue;
            }
            if (itA != aObj->properties().end() && itB == bObj->properties().end()) {
                addEntry(r, "remove", id, "props." + k, valueToString(itA->second.value), "");
                continue;
            }
            if (itA == aObj->properties().end() || itB == bObj->properties().end())
                continue;

            const auto& pa = itA->second;
            const auto& pb = itB->second;
            if (pa.value != pb.value)
                addEntry(r, "modify", id, "props." + k, valueToString(pa.value), valueToString(pb.value));
            if (pa.flags != pb.flags)
                addEntry(r, "modify", id, "props." + k + ".flags", std::to_string(static_cast<std::uint32_t>(pa.flags)),
                         std::to_string(static_cast<std::uint32_t>(pb.flags)));
        }
    }

    r.summary = "entries=" + std::to_string(r.entries.size());
    return r;
}

} // namespace opencad::vcs
