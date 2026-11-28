/* This code is subject to the terms of the Mozilla Public License, v.2.0. http://mozilla.org/MPL/2.0/. */
#include "fountain/concurrent_fountain_decoder_sink.h"
#include "fountain/fountain_encoder_stream.h"
#include "fountain/FountainInit.h"
#include <cassert>
#include <chrono>
#include <future>
#include <sstream>
#include <thread>

using namespace std::chrono_literals;

static std::string frame(unsigned id)
{
	std::stringstream input(std::string(1200, 'a' + id));
	auto encoder = fountain_encoder_stream::create(input, 690, id);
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
	assert(FountainInit::init());
	std::promise<void> entered, release;
	auto enteredFuture = entered.get_future();
	auto releaseFuture = release.get_future();
	concurrent_fountain_decoder_sink sink(690, [&](const std::string& name, const std::vector<uint8_t>&) {
		if (name == "0.1200")
		{
			entered.set_value();
			releaseFuture.wait();
		}
		return name;
	});
	auto first = frame(0), second = frame(1);
	std::thread a([&] { sink << first; });
	assert(enteredFuture.wait_for(2s) == std::future_status::ready);
	std::promise<void> started, returned;
	auto startedFuture = started.get_future();
	auto returnedFuture = returned.get_future();
	std::thread b([&] { started.set_value(); sink << second; returned.set_value(); });
	assert(startedFuture.wait_for(2s) == std::future_status::ready);
	// A producer cannot return while the active drain is blocked. It must
	// participate in a subsequent drain before reporting completion.
	assert(returnedFuture.wait_for(100ms) == std::future_status::timeout);
	release.set_value();
	a.join();
	b.join();
	assert(sink.num_done() == 2);
	assert(sink.get_done().size() == 2);
	assert(sink.num_streams() == 0);
}
