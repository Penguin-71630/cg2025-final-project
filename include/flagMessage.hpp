#include <string>
#include <iostream>
#include <sstream>
#include <vector>
#include <glm/glm.hpp>

static const char* RED = "\x1b[31m";
static const char* GREEN = "\x1b[32m";
static const char* CYAN = "\x1b[36m";
static const char* YELLOW = "\x1b[33m";
static const char* GRAY = "\x1b[90m";
static const char* COLOREND = "\x1b[0m";


inline std::ostream& operator<<(std::ostream& os, const glm::vec3 v) {
    os << "(" << v.x << ", " << v.y << ", " << v.z << ")";
    return os;
}

template<typename T>
inline std::ostream& operator<<(std::ostream& os, const std::vector<T>& vec) {
    os << "[";
    for (size_t i = 0; i < vec.size(); i++) {
        os << vec[i] << (i != vec.size() - 1 ? ", " : " ");
    }
    os << "]";
    return os;
}

namespace Msg {
    enum class FlagType {
        DEFAULT,
        INFO,
        SUCCESS,
        OK,
        WARNING,
        ERROR
    };

    inline const char* getFlagColor(FlagType type) {
        switch (type) {
            case FlagType::INFO:    return CYAN;
            case FlagType::SUCCESS: return GREEN;
            case FlagType::OK:      return GREEN;
            case FlagType::WARNING: return YELLOW;
            case FlagType::ERROR:   return RED;
            default:                return GRAY;
        }
    }

    inline const char* getFlagTag(FlagType type) {
        switch (type) {
            case FlagType::INFO:    return "   [INFO] ";
            case FlagType::SUCCESS: return "[SUCCESS] ";
            case FlagType::OK:      return "     [OK] ";
            case FlagType::WARNING: return "[WARNING] ";
            case FlagType::ERROR:   return "  [ERROR] ";
            default:                return "[DEFAULT] ";
        }
    }

    template<typename... Args>
    inline void showFlag(FlagType type, Args&&... args) {
        std::ostringstream oss;
        ((oss << args << " "), ...);
        std::cerr << getFlagColor(type) << getFlagTag(type) << oss.str() << COLOREND << std::endl;
    }
}   // namespace Msg