#include "Utils/StringUtils.h"

namespace Utils
{
	namespace String
	{
		std::string ToUpper(std::string_view word)
		{
			std::string upper{ word };
			std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
			return upper;
		}

		std::string ToLower(std::string_view word)
		{
			std::string lower{ word };
			std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
			return lower;
		}

		std::string RemoveWhiteSpace(std::string_view word)
		{
			std::string s{ word };
			auto it = std::remove_if(s.begin(), s.end(), [](unsigned char c) {
				return c == ' ';
				});
			return s;
		}

		void CheckBase(std::string_view prefix, uint16_t& base)
		{
			if (prefix == "0b" || prefix == "0B") base = 2u;
			else if (prefix == "0x" || prefix == "0X") base = 16u;
		}

		bool HasPrefix(std::string_view word)
		{
			if (word.size() < 2) return false;
			return word[0] == '0' && (word[1] == 'b' || word[1] == 'B' || word[1] == 'x' || word[1] == 'X');
		}

		bool StartsLikeNumber(std::string_view word)
		{
			if (word.empty()) return false;
			return HasPrefix(word) || isdigit(word[0]);
		}

		bool IsNumber(std::string_view word)
		{
			std::string prefix;
			uint16_t base = 10u;
			size_t startingPosition{};

			if (HasPrefix(word))
			{
				startingPosition += 2;
				prefix = word.substr(0, 2);
				CheckBase(prefix, base);
			}

			return std::all_of(word.begin() + startingPosition, word.end(), [base](unsigned char c) {
				return Utils::Character::IsValidDigit(c, base);
				});
		}

		ParsedNumber ParseNumber(const std::string& word)
		{
			uint16_t base = 10u;
			std::string_view digits = word;

			if (HasPrefix(word))
			{
				const std::string prefix = word.substr(0, 2);
				CheckBase(prefix, base);
				digits = std::string_view(word).substr(2);
			}

			uint32_t value{};
			auto [ptr, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), value, base);

			if (ec == std::errc::result_out_of_range)
			{
				return { 0u, true };
			}

			return { value, false };
		}

		std::string_view OperatorKindToString(ISA::OperandKind operatorKind)
		{
			switch (operatorKind)
			{
			case ISA::OperandKind::NONE:						return "None";
			case ISA::OperandKind::REG_8:						return "8-bit Register";
			case ISA::OperandKind::REG_16:						return "16-bit Register";
			case ISA::OperandKind::SEG:							return "Segment Register";
			case ISA::OperandKind::IMM_8:						return "Immediate 8-bit value";
			case ISA::OperandKind::IMM_16:						return "Immediate 16-bit value";
			case ISA::OperandKind::MEM:							return "Memeory Address";
			case ISA::OperandKind::REL_8:						return "Relative 8-bit Address";
			case ISA::OperandKind::REL_16:						return "Relative 16-bit Address";
			case ISA::OperandKind::REG_REG:						return "Two Registries";
			default:											return "Error";
			}
		}

		std::string_view SlotToString(Slot slot)
		{
			switch (slot)
			{
			case Slot::NONE:					return "None";
			case Slot::IN_OPCODE:				return "In Opcode";
			case Slot::MOD_RM_REG:				return "Mod RM Reg";
			case Slot::MOD_RM_RM:				return "Mod RM RM";
			case Slot::IMM:						return "IMM";
			default:							return "Error";
			}
		}

		std::string_view SegmentOverrideToString(SegmentOverride segment)
		{
			switch (segment)
			{
			case SegmentOverride::ES:			return "ES";
			case SegmentOverride::SS:			return "SS";
			case SegmentOverride::DS:			return "DS";
			case SegmentOverride::CS:
			case SegmentOverride::NONE:			return "CS";
			default:							return "ERROR";
			}
		}

		std::string_view TokenTypeToString(const Token& token)
		{
			switch (token.type)
			{
			case TokenType::INVALID:			return "invalid";
			case TokenType::REGISTER:			return "register";
			case TokenType::INSTRUCTION:		return "instruction";
			case TokenType::NUMBER:				return "number";
			case TokenType::STRING:				return "string";
			case TokenType::FLOAT:				return "float";
			case TokenType::DOLLAR:				return "dollar";
			case TokenType::QUESTION:			return "question";
			case TokenType::NEW_LINE:			return "newline";
			case TokenType::IDENTIFIER:			return "identifier";

			case TokenType::SIZE_SPECIFIER:		return "size specifier";
			case TokenType::JUMP_SPECIFIER:		return "jump specifier";
			case TokenType::PREFIX:				return "prefix";

			case TokenType::LEFT_PARAN:			return "left paranthesis";
			case TokenType::RIGHT_PARAN:		return "right paranthesis";
			case TokenType::LEFT_BRACKET:		return "left bracket";
			case TokenType::RIGHT_BRACKET:		return "right bracket";

			case TokenType::PLUS:				return "plus (+)";
			case TokenType::MINUS:				return "minus (-)";
			case TokenType::STAR:				return "star (*)";
			case TokenType::SLASH:				return "slash (/)";
			case TokenType::PERCENT:			return "percent (%)";
			case TokenType::DOUBLE_SLASH:		return "double_slash (//)";
			case TokenType::AMPERSAND:			return "ampersand (&)";
			case TokenType::PIPE:				return "pipe (|)";
			case TokenType::CARET:				return "caret (^)";
			case TokenType::TILDE:				return "tilde (~)";
			case TokenType::SHIFT_LEFT:			return "shift left (<<)";
			case TokenType::SHIFT_RIGHT:		return "shift right (>>)";
			case TokenType::SIGNED_SHIFT_LEFT:	return "signed shift left (<<<)";
			case TokenType::SIGNED_SHIFT_RIGHT:	return "signed shift right (>>>)";

			case TokenType::EQUAL:				return "equal (=)";
			case TokenType::DOUBLE_EQUAL:		return "double equal (==)";
			case TokenType::NOT_EQUAL:			return "not equal (!= or <>)";
			case TokenType::LESS:				return "less (<)";
			case TokenType::LESS_EQUAL:			return "less equal (<=)";
			case TokenType::GREATER:			return "greater (>)";
			case TokenType::GREATER_EQUAL:		return "greater equal (>=)";
			case TokenType::EXCLAMATION:		return "exclamation (!)";
			case TokenType::DOUBLE_AMPERSAND:	return "double ampersand (&&)";
			case TokenType::DOUBLE_PIPE:		return "double pipe (||)";
			case TokenType::DOUBLE_CARET:		return "double caret (^^)";

			case TokenType::SEG:				return "seg";
			case TokenType::WRT:				return "write";
			case TokenType::LEFT_BRACE:			return "left brace ({)";
			case TokenType::RIGHT_BRACE:		return "right brace (})";

			case TokenType::COLON:				return "colon";
			case TokenType::COMMA:				return "comma";
			case TokenType::DOT:				return "dot";

			case TokenType::DIRECTIVE:			return "directive";

			case TokenType::END_OF_FILE:		return "end of file";

			default:							return "error";
			}
		}

		std::string_view PrefixToString(uint8_t instruction)
		{
			switch (instruction)
			{
			case 0xF2:						return "REPNZ";
			case 0xF3:						return "REPZ";
			default:						return "ERRROR";
			}
		}
	}
}
