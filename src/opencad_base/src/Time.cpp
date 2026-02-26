#include <opencad/base/time/Time.h>

#include <ctime>
#include <iomanip>
#include <locale>
#include <sstream>

namespace opencad::base::time {

static std::tm gmtimeUtc(std::time_t t)
{
    std::tm out{};
#if defined(_WIN32)
    gmtime_s(&out, &t);
#else
    gmtime_r(&t, &out);
#endif
    return out;
}

std::string toIsoUtcWithMs(std::chrono::system_clock::time_point tp)
{
    using namespace std::chrono;
    const auto ms = duration_cast<milliseconds>(tp.time_since_epoch());
    const auto s = duration_cast<seconds>(ms);
    const auto msPart = static_cast<int>((ms - s).count());

    const std::time_t tt = system_clock::to_time_t(tp);
    const std::tm tm = gmtimeUtc(tt);

    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S")
       << '.' << std::setw(3) << std::setfill('0') << msPart << 'Z';
    return os.str();
}

} // namespace opencad::base::time
