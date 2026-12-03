#pragma once

#include "Core/uint20_t.h"

struct AddressValue
{
	uint20_t address{};
	uint8_t value{};
	bool isInstruction{};

	AddressValue(uint20_t a, uint8_t v, bool instr) :
		address{ a }, value{ v }, isInstruction{ instr }
	{
	}
};