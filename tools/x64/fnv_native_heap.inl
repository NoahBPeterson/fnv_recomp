// AMD64 implementation of the pool and heap algorithms documented by
// FNV64 (ff1072c, x64-port/ALLOCATOR.md) and the PC memory units.
// Included only by fnv_native_allocator.cpp, under the same owner lock.

constexpr size_t kKiB = 1024;
constexpr size_t kMiB = 1024 * kKiB;
// MSVC's max_align_t can be 8; ordinary AMD64 operator new must also
// handle the SDK's 16-byte SIMD objects without an aligned-new call.
constexpr size_t kAlignment = 16;
static_assert(kAlignment >= alignof(std::max_align_t));
constexpr size_t kScrapReserve = 8 * kMiB;
constexpr size_t kScrapCommit = 64 * kKiB;

bool InRange(const void* address, const void* base, size_t bytes) noexcept
{
    const auto value = reinterpret_cast<uintptr_t>(address);
    const auto start = reinterpret_cast<uintptr_t>(base);
    return base && value >= start && value - start < bytes;
}

size_t AlignUp(size_t value, size_t alignment) noexcept
{
    return (value + alignment - 1) & ~(alignment - 1);
}

bool PowerOfTwo(size_t value) noexcept
{
    return value && !(value & (value - 1));
}

class Pages {
public:
    Pages() = default;
    Pages(const Pages&) = delete;
    Pages& operator=(const Pages&) = delete;
    ~Pages() { if (base) VirtualFree(base, 0, MEM_RELEASE); }

    bool Open(size_t bytes) noexcept
    {
        SYSTEM_INFO info{};
        GetSystemInfo(&info);
        page = info.dwPageSize;
        if (base || !PowerOfTwo(page) || !bytes || bytes > SIZE_MAX - (page - 1))
            return false;
        bytes = AlignUp(bytes, page);
        base = static_cast<std::byte*>(VirtualAlloc(nullptr, bytes, MEM_RESERVE, PAGE_NOACCESS));
        reserved = base ? bytes : 0;
        return base != nullptr;
    }

    bool Grow(size_t bytes) noexcept
    {
        if (!base || bytes > reserved)
            return false;
        const size_t end = AlignUp(bytes, page);
        if (end <= committed)
            return true;
        if (!VirtualAlloc(base + committed, end - committed, MEM_COMMIT, PAGE_READWRITE))
            return false;
        committed = end;
        return true;
    }

    void Trim(size_t bytes) noexcept
    {
        if (!base || bytes >= committed)
            return;
        const size_t end = AlignUp(bytes, page);
        if (end < committed && VirtualFree(base + end, committed - end, MEM_DECOMMIT))
            committed = end;
    }

    std::byte* base = nullptr;
    size_t page = 0;
    size_t reserved = 0;
    size_t committed = 0;
};

class FixedPool {
public:
    void Open(unsigned bytes, size_t reserve) noexcept
    {
        if (!pages.Open(reserve))
            return;
        size = bytes;
        stride = AlignUp(bytes, kAlignment);
        perPage = pages.page / stride;
        const size_t slots = (pages.reserved / pages.page) * perPage;
        live = static_cast<uint64_t*>(std::calloc((slots + 63) / 64, sizeof(uint64_t)));
    }
    ~FixedPool() { std::free(live); }

    bool Contains(const void* p) const noexcept { return InRange(p, pages.base, pages.reserved); }
    size_t Size(const void* p) const noexcept
    {
        size_t index;
        return Slot(p, index) && (live[index / 64] & Bit(index)) ? size : 0;
    }
    void* Allocate() noexcept
    {
        if (!live)
            return nullptr;
        if (!freeHead)
        {
            const auto start = pages.committed;
            if (!pages.Grow(start + pages.page))
                return nullptr;
            for (size_t i = perPage; i--;)
                freeHead = ::new (pages.base + start + i * stride) FreeLink{freeHead};
        }
        FreeLink* p = freeHead;
        size_t index;
        if (!Slot(p, index) || (live[index / 64] & Bit(index)))
            return nullptr;
        freeHead = p->next;
        live[index / 64] |= Bit(index);
        return p;
    }
    void Free(void* p) noexcept
    {
        size_t index;
        if (!Slot(p, index) || !(live[index / 64] & Bit(index)))
            return;
        live[index / 64] &= ~Bit(index);
        freeHead = ::new (p) FreeLink{freeHead};
    }

private:
    struct FreeLink { FreeLink* next; };
    static uint64_t Bit(size_t index) noexcept { return uint64_t{1} << (index % 64); }
    bool Slot(const void* p, size_t& index) const noexcept
    {
        if (!live || !InRange(p, pages.base, pages.committed))
            return false;
        const auto offset = reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(pages.base);
        const auto within = offset % pages.page;
        if (within % stride || within / stride >= perPage)
            return false;
        index = offset / pages.page * perPage + within / stride;
        return true;
    }

    Pages pages;
    unsigned size = 0;
    size_t stride = 0, perPage = 0;
    FreeLink* freeHead = nullptr;
    uint64_t* live = nullptr;
};

class Arena {
    struct alignas(kAlignment) Block { Block* previous; size_t capacityAndFree; };
    struct Link { Block* previous; Block* next; };
    static_assert(sizeof(Block) == kAlignment && sizeof(Link) <= kAlignment);
    static constexpr size_t kBins = 1024;
    static constexpr size_t kWordBits = sizeof(size_t) * CHAR_BIT;
    static_assert(kBins % kWordBits == 0);
    static size_t Capacity(const Block* b) noexcept { return b->capacityAndFree & ~size_t{1}; }
    static bool FreeBlock(const Block* b) noexcept { return (b->capacityAndFree & 1) != 0; }
    static void* Payload(Block* b) noexcept { return b + 1; }
    static Block* Next(Block* b) noexcept
    {
        return reinterpret_cast<Block*>(reinterpret_cast<std::byte*>(Payload(b)) + Capacity(b));
    }
    static Link& Links(Block* b) noexcept { return *static_cast<Link*>(Payload(b)); }
    static size_t Bin(size_t bytes) noexcept { return std::min(bytes / kAlignment - 1, kBins); }

public:
    explicit Arena(bool bumpOnly = false) noexcept : bumpOnly(bumpOnly) {}
    bool Open(size_t reserve, size_t commit) noexcept
    {
        if (!pages.Open(reserve) || !pages.Grow(commit))
            return false;
        initial = pages.committed;
        const size_t slots = pages.reserved / kAlignment;
        live = static_cast<uint64_t*>(std::calloc((slots + 63) / 64, sizeof(uint64_t)));
        return live != nullptr;
    }
    ~Arena() { std::free(live); }
    bool Contains(const void* p) const noexcept { return InRange(p, pages.base, pages.reserved); }
    size_t Size(const void* p) const noexcept { const auto* b = Find(p); return b ? Capacity(b) : 0; }
    size_t Reserved() const noexcept { return pages.reserved; }
    size_t Committed() const noexcept { return pages.committed; }
    template<class Visit> void Walk(Visit visit) const noexcept
    {
        size_t offset = 0;
        while (offset < used)
        {
            const auto* block = reinterpret_cast<const Block*>(pages.base + offset);
            const size_t bytes = Capacity(block);
            visit(bytes, FreeBlock(block));
            offset += sizeof(Block) + bytes;
        }
    }
    bool Check() const noexcept
    {
        size_t offset = 0;
        const Block* previous = nullptr;
        while (offset < used)
        {
            auto* block = reinterpret_cast<const Block*>(pages.base + offset);
            if (used - offset < sizeof(Block) || block->previous != previous)
                return false;
            const auto bytes = Capacity(block);
            if (!bytes || bytes % kAlignment || bytes > used - offset - sizeof(Block) ||
                Live(block + 1) == FreeBlock(block))
                return false;
            previous = block;
            offset += sizeof(Block) + bytes;
        }
        return previous == tail && offset == used;
    }

    void* Allocate(size_t bytes) noexcept
    {
        if (!live || bytes > pages.reserved || bytes > SIZE_MAX - kAlignment)
            return nullptr;
        const size_t capacity = AlignUp(std::max(bytes, kAlignment), kAlignment);
        if (!bumpOnly)
        {
            if (Block* block = TakeFit(capacity))
            {
                const auto available = Capacity(block);
                if (available - capacity >= sizeof(Block) + sizeof(Link))
                {
                    Block* following = block != tail ? Next(block) : nullptr;
                    block->capacityAndFree = capacity;
                    auto* rest = ::new (Next(block)) Block{block, available - capacity - sizeof(Block)};
                    if (following)
                        following->previous = rest;
                    else
                        tail = rest;
                    Insert(rest);
                }
                SetLive(Payload(block), true);
                return Payload(block);
            }
        }
        const size_t available = pages.reserved - used;
        if (available < sizeof(Block) || capacity > available - sizeof(Block) ||
            !pages.Grow(used + sizeof(Block) + capacity))
            return nullptr;
        tail = ::new (pages.base + used) Block{tail, capacity};
        used += capacity + sizeof(Block);
        SetLive(Payload(tail), true);
        return Payload(tail);
    }

    void Free(void* p) noexcept
    {
        Block* block = Find(p);
        if (!block || bumpOnly) // Retail ZeroOverheadHeap::Deallocate is a no-op.
            return;
        SetLive(p, false);
        if (block != tail && FreeBlock(Next(block)))
            Join(block, Next(block));
        if (block->previous && FreeBlock(block->previous))
        {
            Block* previous = block->previous;
            Remove(previous);
            Join(previous, block, false);
            block = previous;
        }
        if (block != tail)
        {
            Insert(block);
            return;
        }
        used -= sizeof(Block) + Capacity(block);
        tail = block->previous;
        pages.Trim(std::max(used, initial));
    }

private:
    bool Live(const void* p) const noexcept
    {
        const size_t slot = (reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(pages.base)) / kAlignment;
        return (live[slot / 64] & (uint64_t{1} << (slot % 64))) != 0;
    }
    void SetLive(const void* p, bool value) noexcept
    {
        const size_t slot = (reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(pages.base)) / kAlignment;
        const auto mask = uint64_t{1} << (slot % 64);
        auto& word = live[slot / 64];
        word = value ? word | mask : word & ~mask;
    }
    Block* Find(const void* p) const noexcept
    {
        if (!live || !InRange(p, pages.base, used))
            return nullptr;
        const auto offset = reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(pages.base);
        if (offset < sizeof(Block) || offset % kAlignment || !Live(p))
            return nullptr;
        return reinterpret_cast<Block*>(pages.base + offset - sizeof(Block));
    }
    void Join(Block* first, Block* second, bool listed = true) noexcept
    {
        if (listed)
            Remove(second);
        first->capacityAndFree = Capacity(first) + sizeof(Block) + Capacity(second);
        if (second == tail)
            tail = first;
        else
            Next(first)->previous = first;
    }
    void Insert(Block* b) noexcept
    {
        const size_t bin = Bin(Capacity(b));
        b->capacityAndFree |= 1;
        auto* next = bins[bin];
        ::new (Payload(b)) Link{nullptr, next};
        if (next)
            Links(next).previous = b;
        bins[bin] = b;
        if (bin < kBins)
            occupied[bin / kWordBits] |= size_t{1} << (bin % kWordBits);
    }
    void Remove(Block* b) noexcept
    {
        const size_t bin = Bin(Capacity(b));
        const auto [previous, next] = Links(b);
        if (previous)
            Links(previous).next = next;
        else
            bins[bin] = next;
        if (next)
            Links(next).previous = previous;
        b->capacityAndFree &= ~size_t{1};
        if (!bins[bin] && bin < kBins)
            occupied[bin / kWordBits] &= ~(size_t{1} << (bin % kWordBits));
    }
    Block* TakeFit(size_t bytes) noexcept
    {
        const size_t first = Bin(bytes);
        for (size_t group = first / kWordBits; group < kBins / kWordBits; ++group)
        {
            const auto skip = group == first / kWordBits ? first % kWordBits : 0;
            const auto bits = occupied[group] & (~size_t{0} << skip);
            unsigned long bit = 0;
#if defined(_WIN64)
            if (_BitScanForward64(&bit, bits))
#else
            if (_BitScanForward(&bit, bits))
#endif
            {
                auto* block = bins[group * kWordBits + bit];
                Remove(block);
                return block;
            }
        }
        for (Block* b = bins[kBins]; b; b = Links(b).next)
        {
            if (Capacity(b) >= bytes)
            {
                Remove(b);
                return b;
            }
        }
        return nullptr;
    }

    const bool bumpOnly;
    Pages pages;
    size_t initial = 0, used = 0;
    Block* tail = nullptr;
    Block* bins[kBins + 1]{};
    size_t occupied[kBins / kWordBits]{};
    uint64_t* live = nullptr;
};
