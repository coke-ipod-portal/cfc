#pragma once

#include <deque>
#include <set>
#include <string>
#include <vector>

// The owner serializes access. Keep completions not yet delivered to Java
// across decoder replacement and camera shutdown.
class CompletedFiles
{
public:
	void collect(const std::vector<std::string>& names)
	{
		for (const auto& name : names)
			if (_seen.insert(name).second)
				_pending.push_back(name);
	}

	std::string take()
	{
		if (_pending.empty()) return {};
		std::string name = _pending.front();
		_pending.pop_front();
		return name;
	}

private:
	std::set<std::string> _seen;
	std::deque<std::string> _pending;
};
