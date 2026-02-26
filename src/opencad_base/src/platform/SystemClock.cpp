#include <opencad/base/platform/IClock.h>

#include <opencad/base/time/Time.h>

#include <memory>

namespace opencad::base::platform {

class SystemClock final : public IClock {
public:
    std::string nowIsoUtcWithMs() const override { return opencad::base::time::nowIsoUtcWithMs(); }
};

std::shared_ptr<IClock> makeSystemClock()
{
    return std::make_shared<SystemClock>();
}

} // namespace opencad::base::platform
