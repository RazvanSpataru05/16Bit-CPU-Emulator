#include "IO/DataLoader.h"

std::vector<uint8_t> DataLoader::ParseHexValuesFromFile(const std::filesystem::path& path, bool& hasData)
{
	std::ifstream file(path);
	if (!file.is_open())
	{
		throw std::runtime_error("Error: could not open file " + path.string());
	}

	std::vector<uint8_t> values;
	unsigned hexValue{};

	while (file >> std::hex >> hexValue)
	{
		values.emplace_back(static_cast<uint8_t>(hexValue));
		if (hexValue != 0x00)
		{
			hasData = true;
		}
	}

	file.close();
	return values;
}

std::vector<uint8_t> DataLoader::ParseHexValues(const std::string& code)
{
	std::vector<uint8_t> bytes{};
	std::stringstream ss(code);
	unsigned temp{};

	while (ss >> std::hex >> temp)
	{
		bytes.push_back(static_cast<uint8_t>(temp));
	}

	return bytes;
}

Program DataLoader::ParseStatements(std::span<const Statement> statements, uint16_t startAddress)
{
	std::vector<AddressValue> values;
	Program program;
	program.startAddress = startAddress;

	for (const auto& statement : statements)
	{
		uint20_t address = statement.address;

		program.addrValues.emplace_back(address, *statement.opcode, true);

		if (statement.modRM)
		{
			program.addrValues.emplace_back(++address, *statement.modRM, false);
		}

		for (uint8_t i = 0; i < statement.immBytes; ++i)
		{
			program.addrValues.emplace_back(++address,
				static_cast<uint8_t>((statement.imm >> (8 * i)) & 0xFF), false);
		}
	}

	std::cout << "address values: " << program.addrValues.size() << '\n';
	for (AddressValue val : program.addrValues)
	{
		std::cout << std::hex << static_cast<int>(val.value) << ' ';
	}

	if (values.size() < Utils::Constants::MEMORY_SIZE)
	{
		return program;
	}

	return Program();
}
