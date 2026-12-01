#include "LexerUtils.h"

namespace
{
    const std::regex identifierRegex(R"([a-zA-Z_][a-zA-Z]*)");
    const std::regex numberRegex(R"([+-]?\d+)");
    const std::regex sizeSpecifierRegex(R"(\b(BYTE|WORD|DWORD|QWORD|TWORD|OWORD|YWORD|ZWORD)\b)", std::regex_constants::icase);
    const std::regex jumpSpecifierRegex(R"(\b(SHORT|NEAR|FAR|REL|ABS|STRICT)\b)", std::regex_constants::icase);
    const std::regex prefixRegex(R"(\b(LOCK|REP|REPE|REPZ|REPNE|REPNZ|TIMES|O16|O32|A16|A32)\b)", std::regex_constants::icase);
    const std::regex registerRegex(R"(\b(AX|BX|CX|DX)\b)", std::regex_constants::icase);
}

TokenType LexerUtils::HandleToken(std::string_view token)
{
    return TokenType();
}
