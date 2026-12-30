#include "algorithms.h"

#include <cwctype>
#include <utility>
#include <sstream>

namespace {

bool IsSeparator(wchar_t ch) {
    return ch == L',' || ch == L'，' || std::iswspace(ch) != 0;
}

std::wstring JoinInt(int value) {
    return std::to_wstring(value);
}

std::wstring IndexText(int index) {
    return L"[" + std::to_wstring(index) + L"]";
}

VisualStep MakeSortStep(
    Action action,
    const std::vector<int>& values,
    const std::vector<int>& active,
    int sortedStart,
    std::wstring title,
    std::wstring detail,
    std::wstring log) {
    VisualStep step;
    step.phase = Phase::Sort;
    step.action = action;
    step.values = values;
    step.activeIndices = active;
    step.sortedStart = sortedStart;
    step.title = std::move(title);
    step.detail = std::move(detail);
    step.log = std::move(log);
    return step;
}

VisualStep MakeSearchStep(
    Action action,
    const std::vector<int>& values,
    const std::vector<int>& active,
    int low,
    int high,
    int mid,
    int target,
    std::wstring title,
    std::wstring detail,
    std::wstring log) {
    VisualStep step;
    step.phase = Phase::Search;
    step.action = action;
    step.values = values;
    step.activeIndices = active;
    step.low = low;
    step.high = high;
    step.mid = mid;
    step.target = target;
    step.title = std::move(title);
    step.detail = std::move(detail);
    step.log = std::move(log);
    return step;
}

} // namespace

bool ParseArrayInput(const std::wstring& input, std::vector<int>& values, std::wstring& error) {
    values.clear();
    error.clear();

    std::wstring token;
    bool tokenStarted = false;

    auto finishToken = [&]() -> bool {
        if (!tokenStarted) {
            return true;
        }
        if (token == L"-") {
            error = L"数字格式不完整，请检查负号。";
            return false;
        }

        try {
            const long long parsed = std::stoll(token);
            if (parsed < 1 || parsed > 999) {
                error = L"数组元素应为 1–999 的整数。";
                return false;
            }
            values.push_back(static_cast<int>(parsed));
        } catch (...) {
            error = L"存在无法识别的数字，请用逗号或空格分隔。";
            return false;
        }

        token.clear();
        tokenStarted = false;
        return true;
    };

    for (wchar_t ch : input) {
        if (ch >= L'0' && ch <= L'9') {
            token.push_back(ch);
            tokenStarted = true;
        } else if (ch == L'-' && !tokenStarted) {
            token.push_back(ch);
            tokenStarted = true;
        } else if (IsSeparator(ch)) {
            if (!finishToken()) {
                values.clear();
                return false;
            }
        } else {
            error = L"数组仅支持整数，并使用逗号、中文逗号或空格分隔。";
            values.clear();
            return false;
        }
    }

    if (!finishToken()) {
        values.clear();
        return false;
    }

    if (values.size() < 4 || values.size() > 12) {
        error = L"请输入 4 到 12 个数字，当前数量为 " + std::to_wstring(values.size()) + L" 个。";
        values.clear();
        return false;
    }

    return true;
}

bool ParseTargetInput(const std::wstring& input, int& target, std::wstring& error) {
    error.clear();

    // 只去掉首尾空白，不能把“4 2”误读为 42。
    const auto first = input.find_first_not_of(L" \t\r\n");
    const auto last = input.find_last_not_of(L" \t\r\n");
    const auto trimmed = first == std::wstring::npos ? L"" : input.substr(first, last - first + 1);

    if (trimmed.empty()) {
        error = L"请输入待查找数字。";
        return false;
    }

    for (wchar_t ch : trimmed) {
        if (ch < L'0' || ch > L'9') {
            error = L"待查找数字必须是 0 到 999 之间的整数。";
            return false;
        }
    }

    try {
        const long long parsed = std::stoll(trimmed);
        if (parsed < 0 || parsed > 999) {
            error = L"待查找数字需在 0 到 999 之间。";
            return false;
        }
        target = static_cast<int>(parsed);
        return true;
    } catch (...) {
        error = L"待查找数字格式不正确。";
        return false;
    }
}

GeneratedRun BuildVisualization(const std::vector<int>& input, int target) {
    GeneratedRun run;
    if (input.empty()) {
        return run;
    }

    std::vector<int> values = input;
    const int count = static_cast<int>(values.size());

    // 一次中点探测只计一次比较，命中和未命中使用相同口径。
    auto record = [&](VisualStep step) {
        step.target = target;
        step.comparisons = run.comparisons;
        step.swaps = run.swaps;
        run.steps.push_back(std::move(step));
    };

    VisualStep initial;
    initial.phase = Phase::Sort;
    initial.action = Action::Initialize;
    initial.values = values;
    initial.sortedStart = count;
    initial.target = target;
    initial.title = L"准备排序";
    initial.detail = L"冒泡排序将从左到右比较相邻元素，较大值逐步移动到右侧。";
    initial.log = L"载入 " + std::to_wstring(count) + L" 个数据，开始冒泡排序";
    record(std::move(initial));

    for (int end = count - 1; end > 0; --end) {
        bool swappedInPass = false;

        for (int i = 0; i < end; ++i) {
            const bool needsSwap = values[i] > values[i + 1];
            ++run.comparisons;

            VisualStep compare = MakeSortStep(
                Action::Compare,
                values,
                {i, i + 1},
                end + 1,
                L"比较相邻元素",
                L"当前比较 " + IndexText(i) + L" = " + JoinInt(values[i]) +
                    L" 与 " + IndexText(i + 1) + L" = " + JoinInt(values[i + 1]) +
                    (needsSwap ? L"，左侧更大，需要交换。" : L"，顺序正确，继续向右。"),
                L"比较 " + JoinInt(values[i]) + L" 与 " + JoinInt(values[i + 1]));
            record(std::move(compare));

            if (needsSwap) {
                std::swap(values[i], values[i + 1]);
                ++run.swaps;
                swappedInPass = true;

                VisualStep swapStep = MakeSortStep(
                    Action::Swap,
                    values,
                    {i, i + 1},
                    end + 1,
                    L"交换元素",
                    L"交换 " + IndexText(i) + L" 和 " + IndexText(i + 1) +
                        L"，较大值向右侧移动。",
                    L"交换 " + IndexText(i) + L" 与 " + IndexText(i + 1));
                record(std::move(swapStep));
            }
        }

        if (!swappedInPass) {
            break;
        }
    }

    VisualStep sortComplete = MakeSortStep(
        Action::SortComplete,
        values,
        {},
        0,
        L"排序完成",
        L"数组已按升序排列。接下来使用有序数组执行二分查找。",
        L"排序：比较 " + std::to_wstring(run.comparisons) +
            L"，交换 " + std::to_wstring(run.swaps));
    record(std::move(sortComplete));

    int low = 0;
    int high = count - 1;
    int mid = -1;
    bool found = false;

    VisualStep searchStart = MakeSearchStep(
        Action::SearchStart,
        values,
        {},
        low,
        high,
        mid,
        target,
        L"开始二分查找",
        L"有序数组长度为 " + std::to_wstring(count) +
            L"，每次比较后排除一半区间。",
        L"区间 [0, " + std::to_wstring(high) + L"]，目标 " +
            std::to_wstring(target));
    record(std::move(searchStart));

    while (low <= high) {
        mid = low + (high - low) / 2;
        ++run.comparisons;

        if (values[mid] == target) {
            found = true;
            VisualStep foundStep = MakeSearchStep(
                Action::SearchFound,
                values,
                {mid},
                low,
                high,
                mid,
                target,
                L"查找成功",
                L"中间位置 " + IndexText(mid) + L" = " + JoinInt(values[mid]) +
                    L"，与目标值相等。",
                L"命中目标：arr[" + std::to_wstring(mid) + L"] = " +
                    std::to_wstring(target));
            record(std::move(foundStep));
            break;
        }

        const bool goRight = values[mid] < target;
        VisualStep compareStep = MakeSearchStep(
            Action::SearchCompare,
            values,
            {mid},
            low,
            high,
            mid,
            target,
            L"比较中间元素",
            L"中间位置 " + IndexText(mid) + L" = " + JoinInt(values[mid]) +
                (goRight ? L"，小于目标值，继续搜索右半区。"
                         : L"，大于目标值，继续搜索左半区。"),
            L"比较 arr[" + std::to_wstring(mid) + L"] = " + JoinInt(values[mid]) +
                (goRight ? L" < " : L" > ") + std::to_wstring(target));
        record(std::move(compareStep));

        if (goRight) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }

        // 旧中点已被排除，下一轮才计算新的 mid。
        VisualStep narrowStep = MakeSearchStep(
            Action::SearchNarrow,
            values,
            {},
            low,
            high,
            -1,
            target,
            L"缩小查找区间",
            (low <= high)
                ? L"新区间为 [" + std::to_wstring(low) + L", " +
                      std::to_wstring(high) + L"]，继续比较中间元素。"
                : L"新区间已经为空，数组中不存在目标值。",
            (low <= high)
                ? (goRight ? L"low = mid + 1 = " + std::to_wstring(low)
                           : L"high = mid - 1 = " + std::to_wstring(high))
                : L"空区间：low = " + std::to_wstring(low) + L", high = " + std::to_wstring(high));
        record(std::move(narrowStep));
    }

    if (!found) {
        VisualStep notFound = MakeSearchStep(
            Action::SearchNotFound,
            values,
            {},
            low,
            high,
            -1,
            target,
            L"查找结束",
            L"查找区间为空，目标值 " + std::to_wstring(target) +
                L" 不在数组中。",
            L"目标值 " + std::to_wstring(target) + L" 不存在");
        record(std::move(notFound));
    }

    return run;
}

std::wstring FormatArray(const std::vector<int>& values) {
    std::wostringstream output;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i != 0) {
            output << L", ";
        }
        output << values[i];
    }
    return output.str();
}
