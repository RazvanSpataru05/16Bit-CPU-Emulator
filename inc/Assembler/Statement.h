#pragma once

#include "Assembler/ISAEntry.h"

#include "Core/uint20_t.h"

#include <array>
#include <cstdint>
#include <optional>

enum class Form : uint8_t { None, Reg16, RegReg, RegImm, Rel8 };

struct Statement
{
	std::optional<uint8_t> opcode{ std::nullopt };
	std::optional<uint8_t> modRM{ std::nullopt };

	uint16_t imm{};
	uint8_t immBytes{};
	
	std::string labelRef{};
	uint20_t address{};
	uint8_t length{}; // 1-6 based on the instruction
	uint8_t operandCount{};

	const ISA::ISAEntry* entry{ nullptr };

	Statement() = default;

	void AppendBytes(std::vector<uint8_t>& out) const
	{
		out.emplace_back(*opcode);
		if (modRM) out.emplace_back(*modRM);

		for (uint8_t i = 0; i < immBytes; ++i)
		{
			out.emplace_back(static_cast<uint8_t>(imm >> (8 * i)));
		}
	}
};

struct ParsedOperands
{
	Form form = Form::None;
	uint8_t reg0{};
	uint8_t reg1{};
	uint16_t imm{};
	std::string label{};
	bool ok = true;
};