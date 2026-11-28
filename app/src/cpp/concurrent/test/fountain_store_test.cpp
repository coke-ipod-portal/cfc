/* This code is subject to the terms of the Mozilla Public License, v.2.0. http://mozilla.org/MPL/2.0/. */
#include "fountain/fountain_decoder_sink.h"
#include "fountain/fountain_encoder_stream.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>

static std::string frame()
{
	std::stringstream input(std::string(1200, 'x'));
	auto encoder = fountain_encoder_stream::create(input, 690, 1);
	std::string result;
	for (int i = 0; i < 60; ++i)
	{
		char buffer[115];
		auto n = encoder->readsome(buffer, sizeof(buffer));
		assert(n == sizeof(buffer));
		result.append(buffer, n);
	}
	return result;
}

int main()
{
	char directory[] = "/tmp/cfc-store-test-XXXXXX";
	assert(mkdtemp(directory));
	const std::vector<uint8_t> bytes{'t', 'e', 's', 't'};
	assert(write_on_store<std::ofstream>(directory)("plain", bytes) == "plain");
	assert(write_on_store<std::ofstream>("/dev")("full", bytes).empty());
	assert(write_on_store<std::ofstream>("/not/a/directory")("file", bytes).empty());

	// A malformed skippable header must not be interpreted as a size.
	const unsigned char malformed[] = {0x50, 0x2a, 0x4d, 0x18, 0xff, 0xff, 0xff, 0x7f, 1};
	assert(cimbar::zstd_header_check::get_filename(malformed, sizeof(malformed)).empty());

	const char compressed[] = "(\xb5" "/\xfd" "`\xe8\x02\x8d\x00\x00" "P0123456789\x01\x00\xdb[\x15$";
	std::vector<uint8_t> zstd(compressed, compressed + 27);
	auto decompress = decompress_on_store<std::ofstream>(directory);
	assert(decompress("complete", zstd) == "complete");
	zstd.pop_back();
	assert(decompress("truncated", zstd).empty());
	assert(decompress("invalid", bytes).empty());
	assert(write_on_store<cimbar::zstd_decompressor<std::ofstream>>(directory)("wrapped", zstd).empty());

	int attempts = 0;
	fountain_decoder_sink sink(690, [&](const std::string& name, const std::vector<uint8_t>& contents) {
		assert(contents.size() == 1200);
		return ++attempts == 1 ? std::string() : name;
	});
	std::string encoded = frame();
	assert(!sink.write(encoded.data(), encoded.size()));
	assert(sink.num_done() == 0 && sink.num_streams() == 1);
	assert(sink.write(encoded.data(), encoded.size()));
	assert(attempts == 2 && sink.num_done() == 1 && sink.num_streams() == 0);

	fountain_decoder_sink manual(690);
	assert(manual.write(encoded.data(), encoded.size()));
	FountainMetadata metadata(encoded.data(), encoded.size());
	std::vector<unsigned char> output(1200);
	assert(!manual.recover(metadata.id(), output.data(), 1));
	assert(manual.num_streams() == 1);
	assert(manual.recover(metadata.id(), output.data(), output.size()));
	assert(manual.num_streams() == 0);

	assert(unlink((std::string(directory) + "/plain").c_str()) == 0);
	assert(unlink((std::string(directory) + "/complete").c_str()) == 0);
	assert(unlink((std::string(directory) + "/truncated").c_str()) == 0);
	assert(unlink((std::string(directory) + "/invalid").c_str()) == 0);
	assert(unlink((std::string(directory) + "/wrapped").c_str()) == 0);
	assert(rmdir(directory) == 0);
}
