#pragma once
#include <string>

namespace inference::auth {

class AuthHandler {
public:
    explicit AuthHandler(std::string valid_api_key);
    
    // Validates an "Authorization: Bearer <token>" header
    bool Authenticate(const std::string& auth_header) const;

private:
    std::string valid_api_key_;
};

} // namespace inference::auth
