#pragma once

#include "Debugger/InstructionDef.h"

#include "Assembler/AssemblerError.h"
#include "Assembler/AssemblerWarning.h"
#include "Assembler/LexerUtils.h"

#include "Utils/StringUtils.h"

#include <iostream>
#include <vector>
#include <span>
#include <functional>

using TokenHandler = std::function<void()>;

class Lexer
{
public:
	Lexer() = default;
	Lexer(std::string_view sourceCode);

	void Tokenize();

	bool LexerErrors() const noexcept;

	[[nodiscard]] std::span<const Token>				GetTokens()		const noexcept;
	[[nodiscard]] std::span<const AssemblerError>		GetErrors()		const noexcept;
	[[nodiscard]] std::span<const AssemblerWarning>		GetWarnings()	const noexcept;

	void PrintTokens() const noexcept;

	void SetSourceCode(std::string_view sourceCode);

private:

	void ConsumeWord();
	void ConsumeWhiteSpace();
	void ConsumeComment();
	void ConsumeNewLine();

	void ConsumePlus();
	void ConsumeMinus();
	void ConsumeStar();
	void ConsumeSlash();

	void ConsumeLeftParanthesis();
	void ConsumeRightParanthesis();
	void ConsumeLeftBracket();
	void ConsumeRightBracket();

	void ConsumeColon();
	void ConsumeComma();
	void ConsumeDot();

	// Helper for other tokens
	void ConsumeSymbol(TokenType tokenType, std::string_view symbol);

	void AddError(std::string_view message, uint32_t column);
	void AddWarning(std::string_view message, uint32_t column);

	Token BuildToken(std::string_view word);

private:
	std::string m_sourceCode;
	uint32_t m_lineNumber{};
	uint32_t m_columnNumber{};
	size_t m_pos{};

	std::vector<Token> m_tokens;
	std::vector<AssemblerError> m_errors;
	std::vector<AssemblerWarning> m_warnings;

	const std::vector<std::pair<std::function<bool(unsigned char)>, TokenHandler>> m_handlers =
	{
		{ [](unsigned char c) {return isalnum(c);}, [this] {ConsumeWord();} },

		{ [](unsigned char c) {return c == ';';}, [this] {ConsumeComment();} },

		{ [](unsigned char c) {return c == ' ' || c == '\t';}, [this] {ConsumeWhiteSpace();} },

		{ [](unsigned char c) {return c == '\n';}, [this] {ConsumeNewLine();} },

		{ [](unsigned char c) {return c == '+';}, [this] {ConsumePlus();} },

		{ [](unsigned char c) {return c == '-';}, [this] {ConsumeMinus();} },

		{ [](unsigned char c) {return c == '*';}, [this] {ConsumeStar();} },

		{ [](unsigned char c) {return c == '\\';}, [this] {ConsumeSlash();} },

		{ [](unsigned char c) {return c == ':';}, [this] {ConsumeColon();} },

		{ [](unsigned char c) {return c == ',';}, [this] {ConsumeComma();} },

		{ [](unsigned char c) {return c == '.';}, [this] {ConsumeDot();} },

		{ [](unsigned char c) {return c == '(';}, [this] {ConsumeLeftParanthesis();} },

		{ [](unsigned char c) {return c == ')';}, [this] {ConsumeRightParanthesis();} },

		{ [](unsigned char c) {return c == '[';}, [this] {ConsumeLeftBracket();} },

		{ [](unsigned char c) {return c == ']';}, [this] {ConsumeRightBracket();} }
	};
};