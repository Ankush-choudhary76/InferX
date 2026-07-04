#include "auth_handler.hpp"

namespace inference::auth {

AuthHandler::AuthHandler(std::string valid_api_key) 
    : valid_api_key_(std::move(valid_api_key)) {}

bool AuthHandler::Authenticate(const std::string& auth_header) const {
    if (valid_api_key_.empty()) return true; // Authentication disabled
    
    const std::string prefix = "Bearer ";
    if (auth_header.length() > prefix.length() && auth_header.substr(0, prefix.length()) == prefix) {
        std::string token = auth_header.substr(prefix.length());
        return token == valid_api_key_;
    }
    return false;
}

} // namespace inference::auth
