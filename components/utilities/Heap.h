#pragma once

#include <cstdint>
#include <vector>

struct HeapBlock
{
	int offset;
	int byteCount;

	HeapBlock();

	bool isValid() const;
};

// An allocator for a fixed size buffer owned elsewhere.
class HeapAllocator
{
private:
	uintptr_t baseAddress;
	std::vector<HeapBlock> freeBlocks;
	std::vector<HeapBlock> usedBlocks;

	// Index of the free block that alloc() would use, or -1 if none can hold the allocation.
	// Checking the block's own offset is required, since an unaligned block needs extra padding.
	int findFreeBlockIndex(int byteCount, int alignment) const;
public:
	static constexpr int DefaultAlignment = 8;

	HeapAllocator();

	void init(uintptr_t baseAddress, int byteCount);

	int getFreeBytes() const;
	int getUsedBytes() const;
	int getLargestFreeBlockBytes() const;

	// Whether an aligned allocation of the given size fits in the heap. Callers can use this to
	// pick a heap without risking a failed alloc(), since both share the same condition.
	bool canAllocate(int byteCount, int alignment = DefaultAlignment) const;

	HeapBlock alloc(int byteCount, int alignment = DefaultAlignment);

	void free(HeapBlock block);

	void clear();
};
