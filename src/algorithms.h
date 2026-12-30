#pragma once

#include <string>
#include <vector>

enum class Phase {
    Sort,
    Search,
    Complete
};

enum class Action {
    Initialize,
    Compare,
    Swap,
    SortComplete,
    SearchStart,
    SearchCompare,
    SearchNarrow,
    SearchFound,
    SearchNotFound
};

struct VisualStep {
    Phase phase = Phase::Sort;
    Action action = Action::Initialize;
    std::vector<int> values;
    std::vector<int> activeIndices;
    int low = -1;
    int high = -1;
    int mid = -1;
    int target = 0;
    int sortedStart = -1;
    // 截至当前步骤的累计次数，供单步和自动播放共用。
    int comparisons = 0;
    int swaps = 0;
    std::wstring title;
    std::wstring detail;
    std::wstring log;
};

struct GeneratedRun {
    std::vector<VisualStep> steps;
    int comparisons = 0;
    int swaps = 0;
};

bool ParseArrayInput(const std::wstring& input, std::vector<int>& values, std::wstring& error);
bool ParseTargetInput(const std::wstring& input, int& target, std::wstring& error);
GeneratedRun BuildVisualization(const std::vector<int>& input, int target);
std::wstring FormatArray(const std::vector<int>& values);
