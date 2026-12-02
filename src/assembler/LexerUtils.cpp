#include "LexerUtils.h"

namespace
{
    const std::regex identifierRegex(R"([a-zA-Z_][a-zA-Z0-9_]*)");
    const std::regex numberRegex(R"([+]?\d+)");
    const std::regex sizeSpecifierRegex(R"(\b(BYTE|WORD|DWORD|QWORD|TWORD|OWORD|YWORD|ZWORD)\b)", std::regex_constants::icase);
    const std::regex jumpSpecifierRegex(R"(\b(SHORT|NEAR|FAR|REL|ABS|STRICT)\b)", std::regex_constants::icase);
    const std::regex prefixRegex(R"(\b(LOCK|REP|REPE|REPZ|REPNE|REPNZ|TIMES|O16|O32|A16|A32)\b)", std::regex_constants::icase);
    const std::regex instructionRegex(R"(\b(MOV|ADD|DEC|JNZ|HLT)\b)", std::regex_constants::icase);
    const std::regex registerRegex(R"(\b(AX|CX|DX|BX)\b)", std::regex_constants::icase);
    const std::regex characterRegex(R"([.,:])");

    TokenType HandleCharacterToken(std::string_view token)
    {
        if (token == ".") return TokenType::DOT;
        if (token == ",") return TokenType::COMMA;
        if (token == ":") return TokenType::COLON;
    }
}

TokenType LexerUtils::HandleToken(std::string_view token)
{
    if (std::regex_match(std::string(token), registerRegex))
    {
        return TokenType::REGISTER;
    }
    if (std::regex_match(std::string(token), instructionRegex))
    {
        return TokenType::INSTRUCTION;
    }
    if (std::regex_match(std::string(token), sizeSpecifierRegex))
    {
        return TokenType::SIZE_SPECIFIER;
    }
    if (std::regex_match(std::string(token), jumpSpecifierRegex))
    {
        return TokenType::JUMP_SPECIFIER;
    }
    if (std::regex_match(std::string(token), prefixRegex))
    {
        return TokenType::PREFIX;
    }
    if (std::regex_match(std::string(token), identifierRegex))
    {
        return TokenType::IDENTIFIER;
    }
    if (std::regex_match(std::string(token), numberRegex))
    {
        return TokenType::NUMBER;
    }
    if (std::regex_match(std::string(token), characterRegex))
    {
        return HandleCharacterToken(token);
    }
    return TokenType::END_OF_FILE;
}
