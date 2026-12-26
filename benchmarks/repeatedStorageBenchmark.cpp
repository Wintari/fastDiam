#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace
{
constexpr std::uint32_t repeatedCode = 0xD001U;
constexpr std::uint32_t otherCode    = 0xD002U;

struct Record
{
    std::uint32_t code     = 0;
    std::uint32_t length   = 0;
    std::uint64_t payload0 = 0;
    std::uint64_t payload1 = 0;
};
static_assert(sizeof(Record) == 24);

struct Element
{
    std::uint64_t payload0;
    std::uint64_t payload1;
};

struct Node
{
    Element element;
    Node*   next;
};

class BumpAllocator
{
public:
    explicit BumpAllocator(std::span<std::byte> storage) noexcept : storage(storage) {}

    void reset() noexcept { used = 0; }

    template <class ValueT>
    [[nodiscard]] ValueT* allocate(std::size_t count) noexcept
    {
        const auto alignment = alignof(ValueT);
        const auto misalign  = used % alignment;
        const auto offset    = used + (misalign == 0 ? 0 : alignment - misalign);
        const auto bytes     = sizeof(ValueT) * count;
        if (offset > storage.size() or bytes > storage.size() - offset)
        {
            return nullptr;
        }
        used = offset + bytes;
        return reinterpret_cast<ValueT*>(storage.data() + offset);
    }

    [[nodiscard]] std::size_t usedBytes() const noexcept { return used; }

private:
    std::span<std::byte> storage;
    std::size_t          used = 0;
};

struct BuiltArray
{
    Element*    elements = nullptr;
    std::size_t count    = 0;
};

[[nodiscard]] std::size_t countMatches(std::span<const Record> records) noexcept
{
    std::size_t count = 0;
    for (const auto& record : records)
    {
        count += static_cast<std::size_t>(record.code == repeatedCode);
    }
    return count;
}

[[nodiscard]] BuiltArray buildArray(std::span<const Record> records, BumpAllocator& arena) noexcept
{
    const auto  count    = countMatches(records);
    Element*    elements = arena.allocate<Element>(count);
    std::size_t index    = 0;
    for (const auto& record : records)
    {
        if (record.code == repeatedCode)
        {
            std::construct_at(elements + index, Element {record.payload0, record.payload1});
            ++index;
        }
    }
    return {elements, count};
}

[[nodiscard]] std::uint64_t checksumArray(std::span<const Element> elements) noexcept
{
    std::uint64_t sum = 0;
    for (const auto& element : elements)
    {
        sum += element.payload0 ^ element.payload1;
    }
    return sum;
}

[[nodiscard]] Node* buildList(std::span<const Record> records, BumpAllocator& arena, std::size_t gapBytes) noexcept
{
    Node*  head     = nullptr;
    Node** nextSlot = &head;
    for (const auto& record : records)
    {
        if (record.code != repeatedCode)
        {
            continue;
        }
        auto* node = arena.allocate<Node>(1);
        std::construct_at(node,
                          Node {
                              Element {record.payload0, record.payload1},
                              nullptr
        });
        *nextSlot = node;
        nextSlot  = &node->next;
        if (gapBytes != 0)
        {
            static_cast<void>(arena.allocate<std::byte>(gapBytes));
        }
    }
    return head;
}

[[nodiscard]] std::uint64_t checksumList(const Node* head) noexcept
{
    std::uint64_t sum = 0;
    for (const auto* node = head; node != nullptr; node = node->next)
    {
        sum += node->element.payload0 ^ node->element.payload1;
    }
    return sum;
}

[[nodiscard]] std::uint64_t runArrayTotal(std::span<const Record> records, BumpAllocator& arena) noexcept
{
    arena.reset();
    const auto built = buildArray(records, arena);
    return checksumArray({built.elements, built.count});
}

[[nodiscard]] std::uint64_t runListTotal(std::span<const Record> records,
                                         BumpAllocator&          arena,
                                         std::size_t             gapBytes) noexcept
{
    arena.reset();
    const auto* head = buildList(records, arena, gapBytes);
    return checksumList(head);
}

volatile std::uint64_t sink = 0;

template <class ValueT>
inline void doNotOptimize(const ValueT& value) noexcept
{
    asm volatile("" : : "r"(value) : "memory");
}

template <class FunctionT>
[[nodiscard]] double measureNs(FunctionT&& function, std::size_t iterations)
{
    using Clock            = std::chrono::steady_clock;
    std::uint64_t observed = 0;
    const auto    start    = Clock::now();
    for (std::size_t index = 0; index < iterations; ++index)
    {
        const auto value = function();
        doNotOptimize(value);
        observed += value;
    }
    const auto finish  = Clock::now();
    sink               = sink + observed;
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count();
    return static_cast<double>(elapsed) / static_cast<double>(iterations);
}

[[nodiscard]] double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

enum class Layout
{
    Contiguous,
    Alternating,
    Blocks4,
    Sparse8,
};

[[nodiscard]] std::string_view layoutName(Layout layout) noexcept
{
    switch (layout)
    {
        case Layout::Contiguous:
            return "contiguous";
        case Layout::Alternating:
            return "alternating-1";
        case Layout::Blocks4:
            return "blocks-4";
        case Layout::Sparse8:
            return "interleaved-8";
    }
    return "unknown";
}

[[nodiscard]] Record makeRecord(std::uint32_t code, std::size_t index) noexcept
{
    return Record {code, 0, std::uint64_t {index} * 3U + 1U, std::uint64_t {index} * 7U + 2U};
}

[[nodiscard]] std::vector<Record> makeRecords(Layout layout, std::size_t matchCount)
{
    std::vector<Record> records;
    auto                addMatches = [&records](std::size_t count)
    {
        for (std::size_t index = 0; index < count; ++index)
        {
            records.push_back(makeRecord(repeatedCode, index));
        }
    };
    auto addOthers = [&records](std::size_t count)
    {
        for (std::size_t index = 0; index < count; ++index)
        {
            records.push_back(makeRecord(otherCode, index));
        }
    };
    if (layout == Layout::Contiguous)
    {
        addMatches(matchCount);
    }
    else if (layout == Layout::Alternating)
    {
        for (std::size_t index = 0; index < matchCount; ++index)
        {
            addMatches(1);
            if (index + 1 != matchCount)
            {
                addOthers(1);
            }
        }
    }
    else if (layout == Layout::Blocks4)
    {
        constexpr std::size_t block = 4;
        for (std::size_t start = 0; start < matchCount; start += block)
        {
            addMatches(std::min(block, matchCount - start));
            if (start + block < matchCount)
            {
                addOthers(block);
            }
        }
    }
    else
    {
        for (std::size_t index = 0; index < matchCount; ++index)
        {
            addMatches(1);
            if (index + 1 != matchCount)
            {
                addOthers(8);
            }
        }
    }
    return records;
}

void printMeasurements(Layout                  layout,
                       std::span<const Record> records,
                       std::span<std::byte>    storage,
                       std::size_t             gapBytes)
{
    constexpr int trials = 7;
    BumpAllocator arena(storage);
    const auto    iterations = std::max<std::size_t>(10'000, 10'000'000 / records.size());

    std::vector<double> arrayTotal;
    std::vector<double> listTotal;
    std::vector<double> countPass;
    std::vector<double> arrayTraverse;
    std::vector<double> listTraverse;

    const auto count = countMatches(records);
    arena.reset();
    const auto builtArray    = buildArray(records, arena);
    const auto arrayChecksum = checksumArray({builtArray.elements, builtArray.count});
    arena.reset();
    const auto* builtList    = buildList(records, arena, gapBytes);
    const auto  listChecksum = checksumList(builtList);
    if (arrayChecksum != listChecksum)
    {
        std::fputs("checksum mismatch\n", stderr);
        return;
    }

    for (int trial = 0; trial < trials; ++trial)
    {
        arrayTotal.push_back(measureNs([&] { return runArrayTotal(records, arena); }, iterations));
        listTotal.push_back(measureNs([&] { return runListTotal(records, arena, gapBytes); }, iterations));
        countPass.push_back(measureNs([&] { return countMatches(records); }, iterations));

        arena.reset();
        const auto array = buildArray(records, arena);
        arrayTraverse.push_back(measureNs([&] { return checksumArray({array.elements, array.count}); }, iterations));

        arena.reset();
        const auto* list = buildList(records, arena, gapBytes);
        listTraverse.push_back(measureNs([&] { return checksumList(list); }, iterations));
    }

    std::printf("%s,%zu,%zu,%zu,%.1f,%.1f,%.1f,%.1f,%.1f\n",
                std::string(layoutName(layout)).c_str(),
                gapBytes,
                count,
                records.size(),
                median(arrayTotal),
                median(listTotal),
                median(countPass),
                median(arrayTraverse),
                median(listTraverse));
}
}  // namespace

int main()
{
    std::vector<std::byte> storage(4U * 1024U * 1024U);
    constexpr std::size_t  matchCount = 512;
    const Layout           layouts[]  = {Layout::Contiguous, Layout::Alternating, Layout::Blocks4, Layout::Sparse8};

    std::puts("layout,gap_bytes,matches,records,array_total_ns,list_total_ns,count_pass_ns,array_traverse_ns,list_"
              "traverse_ns");
    for (const auto layout : layouts)
    {
        auto records = makeRecords(layout, matchCount);
        printMeasurements(layout, records, storage, 0);
    }

    auto records = makeRecords(Layout::Contiguous, matchCount);
    for (const std::size_t gapBytes : {std::size_t {24}, std::size_t {64}, std::size_t {128}})
    {
        printMeasurements(Layout::Contiguous, records, storage, gapBytes);
    }
    return 0;
}
