#include "../src/algorithms.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

bool ContainsAction(const GeneratedRun& run, Action action) {
    return std::any_of(
        run.steps.begin(),
        run.steps.end(),
        [action](const VisualStep& step) { return step.action == action; });
}

void TestParsing() {
    std::vector<int> values;
    std::wstring error;

    Expect(ParseArrayInput(L"9, 2，7 4", values, error), "array with mixed separators should parse");
    Expect(values == std::vector<int>({9, 2, 7, 4}), "parsed array should preserve order");

    Expect(!ParseArrayInput(L"1, 2, 3", values, error), "three values should be rejected");
    Expect(!ParseArrayInput(L"1, 2, 3, 0", values, error), "zero should be rejected");
    Expect(!ParseArrayInput(L"1, 2, abc, 4", values, error), "letters should be rejected");
    Expect(!ParseArrayInput(L"1 2 0 4", values, error) && values.empty(), "no partial preview on error");
    Expect(!ParseArrayInput(L"1 2 3 4 5 6 7 8 9 10 11 12 13", values, error), "more than 12 elements");
    Expect(ParseArrayInput(L"999 11 10 9 8 7 6 5 4 3 2 1", values, error), "12 elements and upper bound");

    int target = 0;
    Expect(ParseTargetInput(L" 42 ", target, error), "target should allow surrounding spaces");
    Expect(target == 42, "target should parse to 42");
    Expect(!ParseTargetInput(L"4 2", target, error), "reject internal whitespace");
    Expect(!ParseTargetInput(L"", target, error), "empty target");
    Expect(!ParseTargetInput(L"-1", target, error), "negative target should be rejected");
    Expect(!ParseTargetInput(L"1000", target, error), "target above 999 should be rejected");
}

void TestSortAndFind() {
    const std::vector<int> input{42, 8, 79, 23, 15, 68, 31, 56};
    const GeneratedRun run = BuildVisualization(input, 42);

    Expect(!run.steps.empty(), "run should contain steps");
    Expect(ContainsAction(run, Action::Swap), "unsorted input should require swaps");
    Expect(ContainsAction(run, Action::SortComplete), "run should reach sort completion");
    Expect(ContainsAction(run, Action::SearchFound), "target 42 should be found");
    Expect(run.swaps == 12 && run.comparisons == 25, "default: 22 sort + 3 search comparisons and 12 swaps");
    for (const auto& step : run.steps) {
        if (step.action == Action::SortComplete) {
            Expect(step.comparisons == 22 && step.swaps == 12, "counts at end of sorting");
        }
    }

    const std::vector<int> sorted{8, 15, 23, 31, 42, 56, 68, 79};
    const VisualStep& finalStep = run.steps.back();
    Expect(finalStep.values == sorted, "visualized array should end in ascending order");
    Expect(finalStep.mid == 4 && finalStep.comparisons == 25, "last comparison included on screen");
}

void TestNotFound() {
    const std::vector<int> input{18, 3, 27, 9, 12};
    const GeneratedRun run = BuildVisualization(input, 20);

    Expect(ContainsAction(run, Action::SearchNotFound), "missing target should produce not-found step");
    Expect(!ContainsAction(run, Action::SearchFound), "missing target must not produce found step");
    Expect(run.steps.back().action == Action::SearchNotFound, "not-found should be the final state");
}

void TestTimeline() {
    // 覆盖首次命中、两端命中、空区间、重复值及最大长度逆序数组。
    const std::vector<std::vector<int>> cases{
        {1, 2, 3, 4}, {7, 7, 7, 7}, {9, 5, 3, 5, 1},
        {999, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1}
    };
    for (const auto& input : cases) {
        for (int target : {0, 1, 2, 4, 5, 7, 8, 999}) {
            const auto run = BuildVisualization(input, target);
            int comparisons = 0, swaps = 0;
            for (const auto& step : run.steps) {
                const bool probe = step.action == Action::SearchCompare || step.action == Action::SearchFound;
                if (probe || step.action == Action::Compare) ++comparisons;
                if (step.action == Action::Swap) ++swaps;
                Expect(step.comparisons == comparisons && step.swaps == swaps, "snapshot counters");
                if (step.phase != Phase::Search) continue;
                Expect(std::is_sorted(step.values.begin(), step.values.end()), "ordered search input");
                if (probe) {
                    Expect(step.low <= step.mid && step.mid <= step.high, "mid inside active interval");
                } else {
                    Expect(step.mid == -1 && step.activeIndices.empty(), "no stale highlight between probes");
                }
            }
            const auto& last = run.steps.back();
            const bool exists = std::find(input.begin(), input.end(), target) != input.end();
            if (exists) {
                Expect(last.action == Action::SearchFound && last.mid >= 0 &&
                    last.mid < static_cast<int>(last.values.size()) && last.values[last.mid] == target, "correct result");
            } else {
                Expect(last.action == Action::SearchNotFound && last.low > last.high, "empty interval on miss");
            }
        }
    }
}

} // namespace

int main() {
    TestParsing();
    TestSortAndFind();
    TestNotFound();
    TestTimeline();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All algorithm tests passed.\n";
    return 0;
}
