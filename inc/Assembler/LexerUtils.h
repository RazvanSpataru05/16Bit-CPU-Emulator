#pragma once

#include "Assembler/TokenType.h"

#include <regex>
#include <string_view>

namespace LexerUtils
{
	TokenType HandleToken(std::string_view token);
}