#include "CompletedFiles.h"
#include <cassert>

int main()
{
	CompletedFiles files;
	files.collect({"a", "b"});
	assert(files.take() == "a");
	// Repeated snapshots and a replacement decoder must not lose or repeat b.
	files.collect({"a", "b", "c"});
	assert(files.take() == "b");
	assert(files.take() == "c");
	assert(files.take().empty());
	files.collect({"b"});
	assert(files.take().empty());
}
