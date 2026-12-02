#include "Assembler/Parser.h"

using namespace ISA;

namespace
{
	std::optional<uint8_t> RegIndex(const std::string& name)
	{
		static const std::unordered_map<std::string, uint8_t> table{
			{ "AX", 0 },{ "CX", 1 },{ "DX", 2 },{ "BX", 3 },
			{ "SP", 4 },{ "BP", 5 },{ "SI", 6 },{ "DI", 7 } };

		const auto it = table.find(Utils::String::ToUpper(name));

		if (it == table.end()) return std::nullopt;
		return it->second;
	}

	static const std::map<std::pair<std::string, Form>, Enc> kEnc = {
		{ { "MOV", Form::RegImm },{ 0xB8, true,  false, 2 } },
		{ { "MOV", Form::RegReg },{ 0x89, false, true,  0 } },
		{ { "ADD", Form::RegReg },{ 0x01, false, true,  0 } },
		{ { "DEC", Form::Reg16 },{ 0x48, true,  false, 0 } },
		{ { "JNZ", Form::Rel8 },{ 0x75, false, false, 1 } },
		{ { "HLT", Form::None },{ 0xF4, false, false, 0 } } };

	bool IsMnemonicName(const std::string& name)
	{
		const std::string up = Utils::String::ToUpper(name);
		for (const auto& [key, _] : kEnc)
		{
			if (key.first == up) return true;
		}
		return false;
	}
}

Parser::Parser(std::span<const Token> tokens) :
	m_pos{ 0 },
	m_currentAddress{ 0x0000 },
	m_startAddress{ 0x0000 }
{
	m_tokens.assign(tokens.begin(), tokens.end());
	ResetStatement();
}

bool Parser::ParserErrors() const noexcept
{
	return !m_errors.empty();
}

uint16_t Parser::GetStartAddress() const noexcept
{
	return m_startAddress;
}

std::span<const Statement> Parser::GetStatements() const noexcept
{
	return m_statements;
}

std::span<const AssemblerError> Parser::GetErrors() const noexcept
{
	return m_errors;
}

std::span<const AssemblerWarning> Parser::GetWarnings() const noexcept
{
	return m_warnings;
}

void Parser::SetTokens(std::span<const Token> tokens)
{
	m_tokens.assign(tokens.begin(), tokens.end());
}

void Parser::AddLabels()
{
	m_labels.clear();
	m_pos = 0;
	m_currentAddress = 0x0000;
	m_currentStatementHasError = false;

	Logger::AddInfoMessage("In First Pass\n");
	while (m_pos < m_tokens.size() && Peek().type != TokenType::END_OF_FILE)
	{
		const Token& currentToken = Peek();

		if (auto it = std::find_if(m_scanHandlers.begin(), m_scanHandlers.end(), [currentToken](const auto& handler) {
			return handler.first(currentToken);
			});
			it != m_scanHandlers.end())
		{
			it->second();
		}
		else
		{
			AddError(std::format("Error at line {}, column {}: Undefined symbol '{}'.",
				Peek().line, Peek().column, Peek().value));
			ConsumeLine();
		}
	}
	Logger::AddInfoMessage("Out First Pass\n");
}

void Parser::ParseTokens()
{
	m_statements.clear();
	m_errors.clear();
	m_warnings.clear();

	AddLabels();
	PrintLabels();

	m_pos = 0;
	m_currentAddress = 0x0000;
	m_startAddress = 0x0000;
	m_currentStatementHasError = false;
	ResetStatement();

	Logger::AddInfoMessage("In Second Pass\n");
	while (Peek().type != TokenType::END_OF_FILE)
	{
		const Token& currentToken = Peek();

		if (auto it = std::find_if(m_emitHandlers.begin(), m_emitHandlers.end(), [currentToken](const auto& handler) {
			return handler.first(currentToken);
			});
			it != m_emitHandlers.end())
		{
			it->second();
		}
		else
		{
			AddError(std::format("Error at line {}, column {}: '{}' is not a recognized instruction.",
				Peek().line, Peek().column, Peek().value));
			ConsumeLine();
		}
	}
	Logger::AddInfoMessage("Out Second Pass\n");
}

void Parser::AddStatement()
{
	m_statements.emplace_back(m_currentStatement);
}

void Parser::AddError(std::string_view message)
{
	m_errors.emplace_back(AssemblerStage::PARSER, Peek().line, Peek().column, message);
}

void Parser::AddWarning(std::string_view message)
{
	m_warnings.emplace_back(AssemblerStage::PARSER, Peek().line, Peek().column, message);
}

void Parser::ResetStatement()
{
	m_currentStatement.opcode = std::nullopt;
	m_currentStatement.modRM = std::nullopt;

	m_currentStatement.imm = 0u;
	m_currentStatement.immBytes = 0u;
	m_currentStatement.length = 0u;
	m_currentStatement.operandCount = 0u;
	m_currentStatement.address = 0x00000;
	m_currentStatement.entry = nullptr;
}

void Parser::PrintStatements() const noexcept
{
	std::cout << "Statements: " << m_statements.size() << '\n';
	for (const auto& statement : m_statements)
	{
		if (statement.entry)
		{
			Logger::AddInfoMessage(std::format("MNEMONIC: {}\n", statement.entry->mnemonic));
		}

		if (statement.opcode.has_value())
		{
			Logger::AddInfoMessage(std::format("OPCODE: 0x{}\n", static_cast<int>(statement.opcode.value())));
		}
		Logger::AddInfoMessage("VALUE(S): ");

		Logger::AddInfoMessage("\n\n");
	}
}

void Parser::PrintLabels() const noexcept
{
	std::cout << "Labels: " << m_labels.size() << '\n';
	Logger::AddInfoMessage(std::format("Labels: {}\n\n", m_labels.size()));
	for (auto it = m_labels.begin(); it != m_labels.end(); it++)
	{
		Logger::AddInfoMessage(std::format("Label: {}\n", it->first));
		Logger::AddInfoMessage(std::format("Address: {}\n", static_cast<int>(it->second.address)));
		Logger::AddInfoMessage(std::format("Line declaration: {}\n", static_cast<int>(it->second.lineDeclaration)));
	}
	Logger::AddInfoMessage("\n\n\n");
}

void Parser::HandleDWToken_Emit()
{
	Next();
	if (Peek().type == TokenType::IDENTIFIER)
	{
		const std::string label = Utils::String::ToLower(Peek().value);
		if (m_labels.find(label) == m_labels.end())
		{
			AddError(std::format("Error at line {}, column {}: Undefined label '{}'.",
				Peek().line, Peek().column, Peek().value));
			ConsumeLine();
			return;
		}

		Logger::AddInfoMessage("Define Word Emit (DWE)\n");
		const uint16_t address = m_labels.at(label).address;

		m_currentStatement.address = m_currentAddress;
		AddStatement();
	}
	else if (Peek().type == TokenType::NUMBER)
	{
		const ParsedNumber parsedNumber = ConsumeNumber();
		if (CheckNumericLimit<uint16_t>(parsedNumber))
		{
			const uint16_t address = static_cast<uint16_t>(parsedNumber.value);

			m_currentStatement.address = address;
			AddStatement();
		}
	}
	else
	{
		AddError(std::format("Error at line {}, column {}: Expected identifier or 16-bit address, found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();
		return;
	}
}

void Parser::HandleIdentifierToken_Emit()
{
	if (IsLabelDefinition())
	{
		ConsumeLabel();
	}
	else
	{
		AddError(std::format("Error at line {}, column {}: Unexpected identifier '{}'.",
			Peek().line, Peek().column, Peek().value));
		ConsumeLine();
	}
}

void Parser::HandleMnemonicToken_Scan()
{
	const std::string mnemonic = Utils::String::ToUpper(Peek().value);
	Next();
	const ParsedOperands o = ParseOperands();

	if (o.ok)
	{
		const auto it = kEnc.find({ mnemonic, o.form });
		if (it != kEnc.end())
		{
			m_currentAddress += 1 + (it->second.hasModRM ? 1 : 0) + it->second.immBytes;
		}
	}

	ConsumeLine();
	if (Peek().type == TokenType::NEW_LINE)
	{
		Next();
	}
}

void Parser::HandleMnemonicToken_Emit()
{
	const std::string mnemonic = Utils::String::ToUpper(Peek().value);
	Next();
	const ParsedOperands o = ParseOperands();
	if (!o.ok)
	{
		ConsumeLine();
		if (Peek().type == TokenType::NEW_LINE)
		{
			Next();
			
		}
		return;
	}

	const auto it = kEnc.find({ mnemonic, o.form });
	if (it == kEnc.end())
	{
		AddError(std::format("Error at line {}, column {}: unsupported instruction/operand '{}'.",
			Peek().line, Peek().column, mnemonic));
		ConsumeLine();
		if (Peek().type == TokenType::NEW_LINE)
		{
			Next();
		}
		return;
	}

	const Enc& e = it->second;

	Statement statement{};
	statement.address = m_currentAddress;
	statement.opcode = e.regInOpcode ? static_cast<uint8_t>(e.opcode + o.reg0) : e.opcode;
	if (e.hasModRM)
	{
		statement.modRM = static_cast<uint8_t>(0xC0 | (o.reg1 << 3) | o.reg0);
	}

	statement.immBytes = e.immBytes;
	statement.imm = o.imm;
	statement.length = static_cast<uint8_t>(1 + (e.hasModRM ? 1 : 0) + e.immBytes);
	statement.operandCount = statement.length - 1;

	if (o.form == Form::Rel8)
	{
		const auto label = m_labels.find(o.label);
		if (label == m_labels.end())
		{
			AddError(std::format("Error at line {}, column {}: Undefined label '{}'.",
				Peek().line, Peek().column, o.label));
			ConsumeLine();
			if (Peek().type == TokenType::NEW_LINE)
			{
				Next();
			}

			return;
		}
		const int rel = static_cast<int>(label->second.address) - (static_cast<int>(m_currentAddress) + statement.length);
		if (rel < -128 || rel > 127)
		{
			AddError(std::format("Error at line {}, column {}: rel8 target out of range.",
				Peek().line, Peek().column));
			ConsumeLine();
			if (Peek().type == TokenType::NEW_LINE)
			{
				Next();
			}

			return;
		}
		statement.imm = static_cast<uint8_t>(rel);
	}

	m_currentStatement = statement;
	m_currentAddress += statement.length;
	ExpectEndOfStatement();
	AddStatement();
	ResetStatement();
}

void Parser::HandleOrgDirective()
{
	Next();
	ParsedNumber parsedNumber = ConsumeNumber();

	if (!CheckNumericLimit<uint16_t>(parsedNumber))
	{
		ConsumeLine();
		return;
	}

	if (parsedNumber.value < m_currentAddress)
	{
		AddWarning(std::format("Warning at line {}, column {}: '.org' address is lower than current one. Previous values could be overwritten.",
			Peek().line, Peek().column));
	}

	m_currentAddress = parsedNumber.value;
}

void Parser::HandleNewLineToken()
{
	ResetStatement();
	Next();
}

void Parser::HandleDotToken()
{
	Next();
	if (Peek().type != TokenType::IDENTIFIER)
	{
		AddError(std::format("Error at line {}, column {}: Expected identifier, found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();
		return;
	}

	auto it = m_directiveHandlers.find(Utils::String::ToLower(Peek().value));
	if (it != m_directiveHandlers.end())
	{
		it->second();
	}
	else
	{
		AddError(std::format("Error at line {}, column {}: Unknown directive '{}'.",
			Peek().line, Peek().column, Peek().value));
		ConsumeLine();
		return;
	}

	Next();
}

void Parser::HandleDWToken_Scan()
{
	Next();
	if (Peek().type == TokenType::IDENTIFIER || Peek().type == TokenType::NUMBER)
	{
		m_currentAddress += 2;
		Next();
	}
	else
	{
		AddError(std::format("Error at line {}, column {}: Expected identifier or number, found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();
	}
}

void Parser::HandleIdentifierToken_Scan()
{
	if (IsLabelDefinition())
	{
		const std::string label = Utils::String::ToLower(Peek().value);
		if (m_labels.find(label) != m_labels.end())
		{
			AddError(std::format("Error at line {}, column {}: Label '{}' already exists.",
				Peek().line, Peek().column, Peek().value));
			ConsumeLine();
		}
		else
		{
			Logger::AddInfoMessage(std::format("Label added: {}\n", label));
			m_labels.insert({ label, LabelInfo(m_currentAddress, Peek().line) });
		}
		ConsumeLabel();
	}
	else
	{
		ConsumeLine();
	}
}

void Parser::ExpectEndOfStatement()
{
	if (Peek().type != TokenType::NEW_LINE && Peek().type != TokenType::END_OF_FILE)
	{

		AddError(std::format("Error at line {}, column {}: expected newline or end of file at the end of statement. Found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();
	}

	if (m_pos + 1 < m_tokens.size())
	{
		Next();
	}
}

void Parser::ExpectComma()
{
	if (Peek().type != TokenType::COMMA)
	{
		m_currentStatementHasError = true;

		AddError(std::format("Error at line {}, column {}: expected ',' after first operand of 'MOV', found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();
	}
}

void Parser::ExpectColon()
{
	if (Next().type != TokenType::COLON)
	{
		m_currentStatementHasError = true;

		AddError(std::format("Error at line {}, column {}: expected ':' after label definition, found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();
	}
}

void Parser::ConsumeLabel()
{
	Next(); Next();
}

bool Parser::IsLabelDefinition() const
{
	return m_pos + 1 < m_tokens.size() && m_tokens[m_pos + 1].type == TokenType::COLON;
}

const Token& Parser::Peek() const
{
	return m_tokens[m_pos];
}

const Token& Parser::Next()
{
	if (m_pos == m_tokens.size() - 1) return m_tokens[m_pos];
	return m_tokens[++m_pos];
}

ParsedNumber Parser::ConsumeNumber()
{
	if (Peek().type != TokenType::NUMBER)
	{
		AddError(std::format("Error at line {}, column {}: expected number, found {}.",
			Peek().line, Peek().column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();

		return { 0u, false };
	}

	return Utils::String::ParseNumber(Peek().value);
}

uint16_t Parser::ConsumeSelector()
{
	const Token& token = Next();

	if (token.type == TokenType::REGISTER)
	{
		const std::string upper = Utils::String::ToUpper(token.value);
		if (!reg16ToSelector.contains(upper))
		{
			m_currentStatementHasError = true;

			AddError(std::format("Error at line {}, column {}: '{}' is not a valid register name (valid range: A-D).",
				token.line, token.column, token.value));
			ConsumeLine();
		}

		Next();
		return reg16ToSelector.at(upper);
	}
	else if (token.type == TokenType::NUMBER)
	{
		ParsedNumber parsedNumber = ConsumeNumber();
		if (!CheckNumericLimit<uint16_t>(parsedNumber)) return 0u;

		if (!selectorToReg16.contains(static_cast<uint16_t>(parsedNumber.value)))
		{
			m_currentStatementHasError = true;

			AddError(std::format("Error at line {}, column {}: '{}' is not a valid register selector (valid range: 0x00-0x03).",
				token.line, token.column, parsedNumber.value));
			ConsumeLine();

			return 0u;
		}

		Next();
		return static_cast<uint16_t>(parsedNumber.value);
	}
	else
	{
		m_currentStatementHasError = true;

		AddError(std::format("Error at line {}, column {}: expected register selector or name, found {}.",
			token.line, token.column, Utils::String::TokenTypeToString(Peek())));
		ConsumeLine();

		return 0u;
	}
}

void Parser::ConsumeLine()
{
	Logger::AddInfoMessage("CONSUME LINE called\n\n");
	while (Peek().type != TokenType::NEW_LINE && Peek().type != TokenType::END_OF_FILE)
	{
		Next();
	}
	Logger::AddInfoMessage("CONSUME LINE finished\n");
}

ParsedOperands Parser::ParseOperands()
{
	ParsedOperands operands{};

	const auto fail = [&](const std::string& what) -> ParsedOperands
		{
			AddError(std::format("Error at line {}, column {}: {}.",
				Peek().line, Peek().column, what));
			ConsumeLine();
			operands.ok = false;
			return operands;
		};

	if (Peek().type == TokenType::NEW_LINE || Peek().type == TokenType::END_OF_FILE)
	{
		return operands;
	}

	const Token first = Peek();

	if (first.type == TokenType::REGISTER)
	{
		const auto r0 = RegIndex(first.value);
		if (!r0) return fail("Unknown register '" + first.value + "'");

		operands.reg0 = *r0;
		Next();

		if (Peek().type != TokenType::COMMA)
		{
			operands.form = Form::Reg16;
			return operands;
		}
		Next();

		const Token second = Peek();
		if (second.type == TokenType::REGISTER)
		{
			const auto r1 = RegIndex(second.value);
			if (!r1) return fail("Unknown register '" + second.value + "'");

			operands.reg1 = *r1;
			operands.form = Form::RegReg;
			Next();
		}
		else if (second.type == TokenType::NUMBER)
		{
			const ParsedNumber parsedNumber = ConsumeNumber();
			if (!CheckNumericLimit<uint16_t>(parsedNumber))
			{
				operands.ok = false;
				ConsumeLine();
				return operands;
			}
			operands.imm = static_cast<uint16_t>(parsedNumber.value);
			operands.form = Form::RegImm;
			Next();
		}
		else
		{
			return fail("Expected register or number after ','");
		}
		return operands;
	}

	if (first.type == TokenType::IDENTIFIER)
	{
		operands.label = Utils::String::ToLower(first.value);
		operands.form = Form::Rel8;
		Next();
		return operands;
	}

	return fail("Invalid operand '" + first.value + "'");
}
