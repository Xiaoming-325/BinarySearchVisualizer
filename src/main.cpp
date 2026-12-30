#define WIN32_LEAN_AND_MEAN

#include <graphics.h>
#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>
#include <vector>

#include "algorithms.h"

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 760;
constexpr int kLeftX = 40;
constexpr int kLeftWidth = 300;
constexpr int kRightX = 360;
constexpr int kRightWidth = 880;
constexpr int kHeaderY = 118;
constexpr int kControlHeight = 350;
constexpr int kLogY = 484;
constexpr int kLogHeight = 224;
constexpr int kVisualHeight = 590;
constexpr int kSemiBold = 600;

constexpr COLORREF kBackground = RGB(244, 247, 251);
constexpr COLORREF kCard = RGB(255, 255, 255);
constexpr COLORREF kCardShadow = RGB(226, 232, 240);
constexpr COLORREF kBorder = RGB(226, 232, 240);
constexpr COLORREF kText = RGB(20, 35, 59);
constexpr COLORREF kMuted = RGB(74, 91, 116);
constexpr COLORREF kFaint = RGB(112, 126, 146);
constexpr COLORREF kBlue = RGB(61, 112, 239);
constexpr COLORREF kBlueSoft = RGB(232, 239, 255);
constexpr COLORREF kTeal = RGB(54, 165, 148);
constexpr COLORREF kTealSoft = RGB(226, 245, 241);
constexpr COLORREF kAmber = RGB(239, 158, 47);
constexpr COLORREF kAmberSoft = RGB(255, 242, 218);
constexpr COLORREF kCoral = RGB(236, 105, 116);
constexpr COLORREF kCoralSoft = RGB(255, 234, 237);
constexpr COLORREF kBarIdle = RGB(202, 216, 235);
constexpr COLORREF kBarInactive = RGB(229, 235, 244);
constexpr COLORREF kBarRange = RGB(105, 190, 175);
constexpr COLORREF kGrid = RGB(232, 237, 244);

struct Rect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    int Width() const {
        return right - left;
    }

    int Height() const {
        return bottom - top;
    }

    bool Contains(int x, int y) const {
        return x >= left && x < right && y >= top && y < bottom;
    }
};

void SetUiFont(int size, int weight = FW_NORMAL) {
    settextstyle(
        -size, // GDI 负字号按字形高度计量，避免小字号被行距压缩。
        0,
        L"Microsoft YaHei UI",
        0,
        0,
        weight,
        false,
        false,
        false,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE);
}

void DrawTextBlock(
    const std::wstring& text,
    Rect rect,
    int size,
    COLORREF color,
    UINT format,
    int weight = FW_NORMAL) {
    SetUiFont(size, weight);
    settextcolor(color);
    setbkmode(TRANSPARENT);

    RECT nativeRect{rect.left, rect.top, rect.right, rect.bottom};
    drawtext(text.c_str(), &nativeRect, format);
}

void DrawSingleLine(
    const std::wstring& text,
    Rect rect,
    int size,
    COLORREF color,
    UINT horizontal = DT_LEFT,
    int weight = FW_NORMAL) {
    DrawTextBlock(
        text,
        rect,
        size,
        color,
        horizontal | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
        weight);
}

void DrawCard(Rect rect, int radius = 18) {
    setlinestyle(PS_SOLID, 1);
    setfillcolor(kCardShadow);
    solidroundrect(
        rect.left + 2,
        rect.top + 4,
        rect.right + 2,
        rect.bottom + 4,
        radius,
        radius);

    setfillcolor(kCard);
    solidroundrect(rect.left, rect.top, rect.right, rect.bottom, radius, radius);

    setlinecolor(kBorder);
    setlinestyle(PS_SOLID, 1);
    roundrect(rect.left, rect.top, rect.right, rect.bottom, radius, radius);
}

void DrawPill(
    const std::wstring& text,
    Rect rect,
    COLORREF fill,
    COLORREF textColor,
    int fontSize = 13,
    int weight = kSemiBold) {
    setfillcolor(fill);
    solidroundrect(rect.left, rect.top, rect.right, rect.bottom, rect.Height(), rect.Height());
    DrawSingleLine(
        text,
        {rect.left + 10, rect.top, rect.right - 10, rect.bottom},
        fontSize,
        textColor,
        DT_CENTER,
        weight);
}

void DrawDot(int centerX, int centerY, int radius, COLORREF color) {
    setfillcolor(color);
    solidcircle(centerX, centerY, radius);
}

int AutoDelayMs(int speed) {
    const int clamped = std::clamp(speed, 0, 100);
    return 110 + (100 - clamped) * 8;
}

COLORREF ActionColor(Action action) {
    switch (action) {
    case Action::Swap:
        return kCoral;
    case Action::Compare:
    case Action::SearchCompare:
        return kAmber;
    case Action::SearchFound:
    case Action::SearchStart:
    case Action::SearchNarrow:
        return kTeal;
    case Action::SearchNotFound:
        return kCoral;
    case Action::SortComplete:
        return kBlue;
    case Action::Initialize:
        return kBlue;
    }
    return kBlue;
}

bool ContainsIndex(const std::vector<int>& indices, int value) {
    return std::find(indices.begin(), indices.end(), value) != indices.end();
}

class VisualizerApp {
public:
    int Run(HWND windowHandle) {
        window_ = windowHandle;
        Reset();

#ifdef _DEBUG
        if (SaveDebugSnapshotIfRequested()) {
            return 0;
        }
#endif

        BeginBatchDraw();
        while (IsWindow(window_)) {
            ExMessage message;
            while (peekmessage(&message, EX_MOUSE | EX_KEY | EX_CHAR)) {
                HandleMessage(message);
            }

            UpdatePlayback();
            Render();
            FlushBatchDraw();
            Sleep(15);
        }
        EndBatchDraw();
        return 0;
    }

private:
    HWND window_ = nullptr;
    std::wstring arrayInput_;
    std::wstring targetInput_;
    std::wstring errorText_;
    std::vector<VisualStep> steps_;
    int cursor_ = -1;
    int speed_ = 68;
    int activeField_ = 0;
    int mouseX_ = 0;
    int mouseY_ = 0;
    bool autoPlaying_ = false;
    bool prepared_ = false;
    bool dirty_ = true;
    bool sliderDragging_ = false;
    ULONGLONG lastAdvanceTick_ = 0;

#ifdef _DEBUG
    bool SaveDebugSnapshotIfRequested() {
        const DWORD pathLength = GetEnvironmentVariableW(L"BINARY_SEARCH_CAPTURE_PATH", nullptr, 0);
        if (pathLength == 0) {
            return false;
        }

        std::vector<wchar_t> pathBuffer(pathLength);
        GetEnvironmentVariableW(
            L"BINARY_SEARCH_CAPTURE_PATH",
            pathBuffer.data(),
            static_cast<DWORD>(pathBuffer.size()));
        const std::wstring outputPath(pathBuffer.data());

        wchar_t inputBuffer[512]{};
        if (GetEnvironmentVariableW(
                L"BINARY_SEARCH_CAPTURE_INPUT",
                inputBuffer,
                static_cast<DWORD>(std::size(inputBuffer))) > 0) {
            arrayInput_ = inputBuffer;
            dirty_ = true;
        }

        wchar_t targetBuffer[32]{};
        if (GetEnvironmentVariableW(
                L"BINARY_SEARCH_CAPTURE_TARGET",
                targetBuffer,
                static_cast<DWORD>(std::size(targetBuffer))) > 0) {
            targetInput_ = targetBuffer;
            dirty_ = true;
        }

        wchar_t stepBuffer[32]{};
        const std::wstring requestedStep =
            GetEnvironmentVariableW(L"BINARY_SEARCH_CAPTURE_STEP", stepBuffer, 32) > 0
            ? std::wstring(stepBuffer)
            : std::wstring(L"0");

        int targetCursor = 0;
        try {
            targetCursor = std::max(0, std::stoi(requestedStep));
        } catch (...) {
            targetCursor = 0;
        }

        if (PrepareSteps() && !steps_.empty()) {
            cursor_ = std::min(targetCursor, static_cast<int>(steps_.size()) - 1);
        }

        Render();

        IMAGE snapshot(kWindowWidth, kWindowHeight);
        getimage(&snapshot, 0, 0, kWindowWidth, kWindowHeight);
        saveimage(outputPath.c_str(), &snapshot);
        return true;
    }
#endif

    Rect ArrayFieldRect() const {
        return {kLeftX + 16, 202, kLeftX + kLeftWidth - 16, 246};
    }

    Rect TargetFieldRect() const {
        return {kLeftX + 16, 280, kLeftX + kLeftWidth - 16, 324};
    }

    Rect StartButtonRect() const {
        return {kLeftX + 16, 356, kLeftX + 106, 396};
    }

    Rect StepButtonRect() const {
        return {kLeftX + 114, 356, kLeftX + 202, 396};
    }

    Rect ResetButtonRect() const {
        return {kLeftX + 210, 356, kLeftX + 284, 396};
    }

    Rect SliderRect() const {
        return {kLeftX + 24, 428, kLeftX + kLeftWidth - 24, 452};
    }

    Rect VisualRect() const {
        return {kRightX, kHeaderY, kRightX + kRightWidth, kHeaderY + kVisualHeight};
    }

    void Reset() {
        arrayInput_ = L"42, 8, 79, 23, 15, 68, 31, 56";
        targetInput_ = L"42";
        errorText_.clear();
        steps_.clear();
        cursor_ = -1;
        activeField_ = 0;
        autoPlaying_ = false;
        prepared_ = false;
        dirty_ = true;
        sliderDragging_ = false;
        lastAdvanceTick_ = 0;
    }

    void MarkDirty() {
        errorText_.clear();
        steps_.clear();
        cursor_ = -1;
        autoPlaying_ = false;
        prepared_ = false;
        dirty_ = true;
    }

    bool PrepareSteps() {
        std::vector<int> values;
        int target = 0;
        std::wstring error;

        if (!ParseArrayInput(arrayInput_, values, error)) {
            errorText_ = error;
            steps_.clear();
            cursor_ = -1;
            prepared_ = false;
            autoPlaying_ = false;
            return false;
        }

        if (!ParseTargetInput(targetInput_, target, error)) {
            errorText_ = error;
            steps_.clear();
            cursor_ = -1;
            prepared_ = false;
            autoPlaying_ = false;
            return false;
        }

        errorText_.clear();
        GeneratedRun run = BuildVisualization(values, target);
        steps_ = std::move(run.steps);
        cursor_ = -1;
        prepared_ = !steps_.empty();
        dirty_ = false;
        autoPlaying_ = false;
        return prepared_;
    }

    void ToggleAutoPlay() {
        activeField_ = 0;
        if (autoPlaying_) {
            autoPlaying_ = false;
            return;
        }

        if (dirty_ || !prepared_) {
            if (!PrepareSteps()) {
                return;
            }
        }

        if (!steps_.empty() && cursor_ >= static_cast<int>(steps_.size()) - 1) {
            cursor_ = -1;
        }

        autoPlaying_ = true;
        lastAdvanceTick_ = GetTickCount64() - static_cast<ULONGLONG>(AutoDelayMs(speed_));
    }

    void SingleStep() {
        activeField_ = 0;
        autoPlaying_ = false;
        if (dirty_ || !prepared_) {
            if (!PrepareSteps()) {
                return;
            }
        }

        if (cursor_ >= static_cast<int>(steps_.size()) - 1) {
            cursor_ = -1;
        }
        AdvanceOne();
    }

    void AdvanceOne() {
        if (steps_.empty()) {
            return;
        }
        if (cursor_ < static_cast<int>(steps_.size()) - 1) {
            ++cursor_;
            lastAdvanceTick_ = GetTickCount64();
        }
        if (cursor_ >= static_cast<int>(steps_.size()) - 1) {
            autoPlaying_ = false;
        }
    }

    void UpdatePlayback() {
        if (!autoPlaying_ || steps_.empty() || cursor_ >= static_cast<int>(steps_.size()) - 1) {
            return;
        }
        const ULONGLONG now = GetTickCount64();
        if (now - lastAdvanceTick_ >= static_cast<ULONGLONG>(AutoDelayMs(speed_))) {
            AdvanceOne();
        }
    }

    const VisualStep* CurrentStep() const {
        if (cursor_ < 0 || cursor_ >= static_cast<int>(steps_.size())) {
            return nullptr;
        }
        return &steps_[cursor_];
    }

    std::vector<int> DisplayValues() const {
        if (const VisualStep* step = CurrentStep()) {
            return step->values;
        }

        std::vector<int> values;
        std::wstring ignored;
        if (!ParseArrayInput(arrayInput_, values, ignored) || DisplayTarget() < 0) {
            return {};
        }
        return values;
    }

    void HandleMessage(const ExMessage& message) {
        if (message.message == WM_MOUSEMOVE) {
            mouseX_ = message.x;
            mouseY_ = message.y;
            if (sliderDragging_) {
                UpdateSpeedFromMouse(message.x);
            }
        } else if (message.message == WM_LBUTTONDOWN) {
            mouseX_ = message.x;
            mouseY_ = message.y;
            HandleMouseDown(message.x, message.y);
        } else if (message.message == WM_LBUTTONUP) {
            mouseX_ = message.x;
            mouseY_ = message.y;
            sliderDragging_ = false;
        } else if (message.message == WM_KEYDOWN) {
            HandleKeyDown(message.vkcode);
        } else if (message.message == WM_CHAR) {
            HandleCharacter(message.ch);
        }
    }

    void HandleMouseDown(int x, int y) {
        if (ArrayFieldRect().Contains(x, y)) {
            activeField_ = 1;
            autoPlaying_ = false;
            return;
        }
        if (TargetFieldRect().Contains(x, y)) {
            activeField_ = 2;
            autoPlaying_ = false;
            return;
        }
        if (StartButtonRect().Contains(x, y)) {
            ToggleAutoPlay();
            return;
        }
        if (StepButtonRect().Contains(x, y)) {
            SingleStep();
            return;
        }
        if (ResetButtonRect().Contains(x, y)) {
            Reset();
            return;
        }
        if (SliderRect().Contains(x, y)) {
            activeField_ = 0;
            sliderDragging_ = true;
            UpdateSpeedFromMouse(x);
            return;
        }

        activeField_ = 0;
    }

    void UpdateSpeedFromMouse(int x) {
        const Rect slider = SliderRect();
        const int innerLeft = slider.left + 10;
        const int innerRight = slider.right - 10;
        const int clampedX = std::clamp(x, innerLeft, innerRight);
        speed_ = (clampedX - innerLeft) * 100 / (innerRight - innerLeft);
    }

    void HandleKeyDown(BYTE key) {
        if (key == VK_ESCAPE) {
            activeField_ = 0;
            autoPlaying_ = false;
            return;
        }

        if (key == VK_TAB) {
            if (activeField_ == 0) {
                activeField_ = 1;
            } else if (activeField_ == 1) {
                activeField_ = 2;
            } else {
                activeField_ = 1;
            }
            autoPlaying_ = false;
            return;
        }

        if (activeField_ != 0) {
            std::wstring& target = activeField_ == 1 ? arrayInput_ : targetInput_;
            if (key == VK_BACK && !target.empty()) {
                target.pop_back();
                MarkDirty();
            } else if (key == VK_DELETE) {
                target.clear();
                MarkDirty();
            } else if (key == VK_RETURN) {
                activeField_ = 0;
                ToggleAutoPlay();
            }
            return;
        }

        if (key == VK_SPACE || key == VK_RETURN) {
            ToggleAutoPlay();
        } else if (key == VK_RIGHT) {
            SingleStep();
        } else if (key == 'R') {
            Reset();
        }
    }

    void HandleCharacter(wchar_t character) {
        if (activeField_ == 0 || character < 32) {
            return;
        }

        std::wstring& target = activeField_ == 1 ? arrayInput_ : targetInput_;
        bool accepted = false;

        if (character >= L'0' && character <= L'9') {
            accepted = true;
        } else if (character == L'-' || character == L' ' ||
                   (activeField_ == 1 && (character == L',' || character == L'，'))) {
            accepted = true;
        }

        if (accepted && target.size() < 96) {
            target.push_back(character);
            MarkDirty();
        }
    }

    void Render() {
        setbkcolor(kBackground);
        cleardevice();
        setbkmode(TRANSPARENT);
        setlinestyle(PS_SOLID, 1);

        RenderHeader();
        RenderControlCard();
        RenderLogCard();
        RenderVisualizationCard();
    }

    void RenderHeader() const {
        DrawSingleLine(L"二分查找可视化", {kLeftX, 20, 600, 60}, 31, kText, DT_LEFT, FW_BOLD);
        DrawSingleLine(
            L"BINARY SEARCH VISUALIZER  ·  排序与查找分步演示",
            {kLeftX, 63, 700, 86},
            11,
            kMuted,
            DT_LEFT,
            kSemiBold);

        DrawPill(L"教学演示", {1144, 29, 1240, 63}, kBlueSoft, kBlue, 13);
    }

    void RenderControlCard() const {
        const Rect card{kLeftX, kHeaderY, kLeftX + kLeftWidth, kHeaderY + kControlHeight};
        DrawCard(card);

        DrawSingleLine(L"输入与控制", {card.left + 18, card.top + 9, card.right - 18, card.top + 41}, 21, kText, DT_LEFT, FW_BOLD);
        DrawSingleLine(
            L"4–12 个整数 · 范围 1–999",
            {card.left + 18, card.top + 39, card.right - 18, card.top + 58},
            13,
            kMuted,
            DT_LEFT,
            kSemiBold);

        DrawSingleLine(L"输入数据", {card.left + 18, 177, card.right - 18, 201}, 13, kMuted, DT_LEFT, kSemiBold);
        DrawInputField(
            ArrayFieldRect(),
            arrayInput_,
            L"例如  8, 15, 23, 31, 42",
            activeField_ == 1);

        DrawSingleLine(L"待查找数字（0–999）", {card.left + 18, 255, card.right - 18, 279}, 13, kMuted, DT_LEFT, kSemiBold);
        DrawInputField(
            TargetFieldRect(),
            targetInput_,
            L"例如  42",
            activeField_ == 2);

        if (!errorText_.empty()) {
            DrawSingleLine(
                errorText_,
                {card.left + 18, 327, card.right - 18, 350},
                12,
                kCoral,
                DT_LEFT,
                kSemiBold);
        } else {
            DrawSingleLine(
                dirty_ ? L"输入完成后开始演示" : L"演示数据已就绪",
                {card.left + 18, 327, card.right - 18, 350},
                12,
                dirty_ ? kFaint : kTeal,
                DT_LEFT,
                kSemiBold);
        }

        DrawButton(
            StartButtonRect(),
            autoPlaying_ ? L"暂停" : L"开始",
            kBlue,
            WHITE,
            StartButtonRect().Contains(mouseX_, mouseY_));
        DrawButton(
            StepButtonRect(),
            L"单步",
            kBlueSoft,
            kBlue,
            StepButtonRect().Contains(mouseX_, mouseY_));
        DrawButton(
            ResetButtonRect(),
            L"重置",
            RGB(242, 245, 249),
            kMuted,
            ResetButtonRect().Contains(mouseX_, mouseY_));

        DrawSingleLine(L"播放速度", {card.left + 18, 404, card.left + 100, 426}, 12, kMuted, DT_LEFT, kSemiBold);
        DrawSingleLine(
            std::to_wstring(speed_) + L"%",
            {card.right - 76, 404, card.right - 18, 426},
            12,
            kBlue,
            DT_RIGHT,
            kSemiBold);
        RenderSlider();
    }

    void DrawInputField(Rect rect, const std::wstring& text, const std::wstring& placeholder, bool active) const {
        setfillcolor(active ? RGB(250, 252, 255) : RGB(247, 249, 252));
        solidroundrect(rect.left, rect.top, rect.right, rect.bottom, 12, 12);
        setlinecolor(active ? kBlue : kBorder);
        setlinestyle(PS_SOLID, active ? 2 : 1);
        roundrect(rect.left, rect.top, rect.right, rect.bottom, 12, 12);
        setlinestyle(PS_SOLID, 1);

        std::wstring display = text.empty() ? placeholder : text;
        const COLORREF color = text.empty() ? kFaint : kText;
        const int fontSize = text.empty() ? 13 : 16;
        const int weight = text.empty() ? FW_NORMAL : kSemiBold;
        int caretX = rect.left + 14;
        if (active && !text.empty()) {
            SetUiFont(fontSize, weight);
            // 输入只在末尾追加，过长时让最后输入的数字与光标一起可见。
            while (!display.empty() && textwidth(display.c_str()) > rect.Width() - 32) {
                display.erase(0, 1);
            }
            caretX += textwidth(display.c_str()) + 2;
        }
        const Rect inner{rect.left + 14, rect.top, rect.right - 14, rect.bottom};
        SetUiFont(fontSize, weight);
        if (!active && !text.empty() && textwidth(display.c_str()) > inner.Width()) {
            // 失去焦点后用两行展示规范化的长数组，保留首尾数值。
            std::vector<int> values;
            std::wstring ignored;
            if (ParseArrayInput(text, values, ignored)) {
                display = FormatArray(values);
            }
            DrawTextBlock(display, inner, 13, color, DT_WORDBREAK | DT_END_ELLIPSIS, FW_NORMAL);
        } else {
            DrawSingleLine(display, inner, fontSize, color, DT_LEFT, weight);
        }

        if (active && (GetTickCount64() / 480) % 2 == 0) {
            setlinecolor(kBlue);
            setlinestyle(PS_SOLID, 2);
            line(caretX, rect.top + 12, caretX, rect.bottom - 12);
            setlinestyle(PS_SOLID, 1);
        }
    }

    void DrawButton(Rect rect, const std::wstring& label, COLORREF fill, COLORREF textColor, bool hovered) const {
        setfillcolor(fill);
        solidroundrect(rect.left, rect.top, rect.right, rect.bottom, 11, 11);
        if (hovered) {
            setlinecolor(fill == kBlue ? RGB(39, 85, 205) : kBorder);
            setlinestyle(PS_SOLID, 1);
            roundrect(rect.left, rect.top, rect.right, rect.bottom, 11, 11);
        }
        DrawSingleLine(
            label,
            {rect.left, rect.top - 1, rect.right, rect.bottom},
            14,
            textColor,
            DT_CENTER,
            kSemiBold);
    }

    void RenderSlider() const {
        const Rect slider = SliderRect();
        const int centerY = (slider.top + slider.bottom) / 2;
        const int left = slider.left + 10;
        const int right = slider.right - 10;
        const int knobX = left + (right - left) * speed_ / 100;

        setlinestyle(PS_SOLID, 5);
        setlinecolor(RGB(220, 227, 238));
        line(left, centerY, right, centerY);
        setlinecolor(kBlue);
        line(left, centerY, knobX, centerY);

        setfillcolor(kCard);
        solidcircle(knobX, centerY, 8);
        setlinecolor(kBlue);
        setlinestyle(PS_SOLID, 3);
        circle(knobX, centerY, 8);
        setlinestyle(PS_SOLID, 1);

        DrawSingleLine(L"慢", {left - 2, centerY + 10, left + 28, centerY + 28}, 11, kMuted, DT_LEFT, kSemiBold);
        DrawSingleLine(L"快", {right - 28, centerY + 10, right + 2, centerY + 28}, 11, kMuted, DT_RIGHT, kSemiBold);
    }

    void RenderLogCard() const {
        const Rect card{kLeftX, kLogY, kLeftX + kLeftWidth, kLogY + kLogHeight};
        DrawCard(card);

        DrawSingleLine(L"运行日志", {card.left + 18, card.top + 12, card.right - 18, card.top + 44}, 20, kText, DT_LEFT, FW_BOLD);

        const VisualStep* step = CurrentStep();
        const int comparisons = step ? step->comparisons : 0;
        const int swaps = step ? step->swaps : 0;
        DrawSingleLine(
            L"比较 " + std::to_wstring(comparisons) + L"  ·  交换 " + std::to_wstring(swaps),
            {card.left + 18, card.top + 42, card.right - 18, card.top + 62},
            14,
            kMuted,
            DT_LEFT,
            kSemiBold);

        if (!step) {
            DrawDot(card.left + 26, card.top + 94, 4, kFaint);
            DrawSingleLine(
                L"点击“开始”或“单步”生成演示记录",
                {card.left + 38, card.top + 78, card.right - 18, card.top + 112},
                13,
                kMuted,
                DT_LEFT,
                kSemiBold);
            return;
        }

        const int first = std::max(0, cursor_ - 3);
        int row = 0;
        for (int i = first; i <= cursor_; ++i) {
            const int top = card.top + 72 + row * 36;
            if (top + 32 > card.bottom - 8) {
                break;
            }
            const COLORREF accent = ActionColor(steps_[i].action);
            DrawDot(card.left + 24, top + 15, 4, accent);

            DrawSingleLine(
                std::to_wstring(i + 1),
                {card.left + 34, top, card.left + 67, top + 31},
                13,
                kMuted,
                DT_LEFT,
                FW_BOLD);
            DrawSingleLine(
                steps_[i].log,
                {card.left + 68, top, card.right - 12, top + 31},
                14,
                kText,
                DT_LEFT,
                kSemiBold);

            if (row < 3) {
                setlinecolor(RGB(241, 244, 248));
                line(card.left + 18, top + 34, card.right - 18, top + 34);
            }
            ++row;
        }
    }

    void RenderVisualizationCard() const {
        const Rect card = VisualRect();
        DrawCard(card);

        const VisualStep* step = CurrentStep();
        const std::wstring title =
            (!step || step->phase == Phase::Sort) ? L"冒泡排序过程" : L"二分查找过程";
        const std::wstring subtitle =
            (!step || step->phase == Phase::Sort)
            ? L"比较相邻元素，较大值逐步向右移动"
            : L"low = " + std::to_wstring(step->low) + L"      mid = " +
                  (step->mid < 0 ? L"—" : std::to_wstring(step->mid)) +
                  L"      high = " + std::to_wstring(step->high) +
                  (step->low > step->high ? L"      区间为空" : L"");

        DrawSingleLine(
            title,
            {card.left + 28, card.top + 16, card.left + 360, card.top + 50},
            23,
            kText,
            DT_LEFT,
            FW_BOLD);
        DrawSingleLine(
            subtitle,
            {card.left + 28, card.top + 50, card.left + 500, card.top + 76},
            13,
            kMuted,
            DT_LEFT,
            kSemiBold);

        const int target = DisplayTarget();
        DrawPill(
            target < 0 ? L"目标值  —" : L"目标值  " + std::to_wstring(target),
            {card.right - 168, card.top + 17, card.right - 28, card.top + 53},
            kBlueSoft,
            kBlue,
            14);

        const int total = static_cast<int>(steps_.size());
        const std::wstring progress =
            total == 0 ? L"等待开始" : L"步骤 " + std::to_wstring(std::max(0, cursor_ + 1)) +
                                             L" / " + std::to_wstring(total);
        DrawSingleLine(
            progress,
            {card.right - 250, card.top + 57, card.right - 28, card.top + 78},
            11,
            kFaint,
            DT_RIGHT,
            kSemiBold);

        RenderChart(card, step);
        RenderInfoPanel(card, step);
    }

    int DisplayTarget() const {
        int target = 0;
        std::wstring ignored;
        return ParseTargetInput(targetInput_, target, ignored) ? target : -1;
    }

    void RenderChart(Rect card, const VisualStep* step) const {
        const std::vector<int> values = DisplayValues();
        if (values.empty()) {
            DrawSingleLine(errorText_.empty() ? L"请先输入有效数组和目标值" : errorText_,
                {card.left + 20, card.top + 210, card.right - 20, card.top + 300},
                18, kMuted, DT_CENTER);
            return;
        }

        const int count = static_cast<int>(values.size());
        const int chartLeft = card.left + 72;
        const int chartRight = card.right - 42;
        const int chartTop = card.top + 142;
        const int baseline = card.top + 398;
        const int chartWidth = chartRight - chartLeft;
        const int chartHeight = baseline - chartTop;

        const int maxValue = *std::max_element(values.begin(), values.end());
        const int scaleMax = std::max(20, ((maxValue + 19) / 20) * 20);

        for (int level = 0; level <= 4; ++level) {
            const int y = baseline - chartHeight * level / 4;
            setlinecolor(level == 0 ? RGB(201, 211, 224) : kGrid);
            setlinestyle(PS_SOLID, level == 0 ? 2 : 1);
            line(chartLeft, y, chartRight, y);

            DrawSingleLine(
                std::to_wstring(scaleMax * level / 4),
                {card.left + 22, y - 10, chartLeft - 12, y + 10},
                11,
                kFaint,
                DT_RIGHT);
        }
        setlinestyle(PS_SOLID, 1);

        const int gap = count <= 8 ? 18 : 12;
        const int barWidth = std::min(70, (chartWidth - gap * (count - 1)) / count);
        const int totalWidth = barWidth * count + gap * (count - 1);
        const int startX = chartLeft + (chartWidth - totalWidth) / 2;
        std::vector<int> centers(count);

        for (int i = 0; i < count; ++i) {
            const int x = startX + i * (barWidth + gap);
            centers[i] = x + barWidth / 2;
            const int barHeight = std::max(8, values[i] * chartHeight / scaleMax);
            const int top = baseline - barHeight;

            COLORREF fill = kBarIdle;
            COLORREF valueColor = kText;

            if (step != nullptr && step->phase == Phase::Sort) {
                if (step->sortedStart >= 0 && i >= step->sortedStart) {
                    fill = RGB(167, 218, 207);
                }
                if (ContainsIndex(step->activeIndices, i)) {
                    fill = step->action == Action::Swap ? kCoral : kAmber;
                }
            } else if (step != nullptr && step->phase == Phase::Search) {
                const bool inRange = i >= step->low && i <= step->high;
                fill = inRange ? kBarRange : kBarInactive;
                if (ContainsIndex(step->activeIndices, i)) {
                    fill = step->action == Action::SearchFound ? kBlue : kAmber;
                }
            }

            setfillcolor(fill);
            solidroundrect(x, top, x + barWidth, baseline, 10, 10);

            if (step != nullptr && step->phase == Phase::Search && step->action == Action::SearchFound &&
                step->mid == i) {
                setlinecolor(kBlue);
                setlinestyle(PS_SOLID, 2);
                roundrect(x - 3, top - 3, x + barWidth + 3, baseline + 3, 12, 12);
                setlinestyle(PS_SOLID, 1);
            }

            DrawSingleLine(
                std::to_wstring(values[i]),
                {x - 6, top - 25, x + barWidth + 6, top - 3},
                14,
                valueColor,
                DT_CENTER,
                FW_BOLD);
            DrawSingleLine(
                std::to_wstring(i),
                {x - 5, baseline + 9, x + barWidth + 5, baseline + 30},
                11,
                kMuted,
                DT_CENTER,
                kSemiBold);

            if (step != nullptr && step->phase == Phase::Search && step->mid == i) {
                const int pillTop = std::max(card.top + 82, top - 57);
                DrawPill(
                    L"mid",
                    {centers[i] - 27, pillTop, centers[i] + 27, pillTop + 26},
                    kAmber,
                    WHITE,
                    11);
            }
        }

        if (step != nullptr && step->phase == Phase::Search && step->low <= step->high) {
            if (step->low == step->high && step->low >= 0 && step->low < count) {
                DrawPill(
                    L"low = high",
                    {centers[step->low] - 43, baseline + 38, centers[step->low] + 43, baseline + 64},
                    kBlue,
                    WHITE,
                    10);
            } else {
                if (step->low >= 0 && step->low < count) {
                    DrawPill(
                        L"low",
                        {centers[step->low] - 27, baseline + 38, centers[step->low] + 27, baseline + 64},
                        kBlue,
                        WHITE,
                        11);
                }
                if (step->high >= 0 && step->high < count) {
                    DrawPill(
                        L"high",
                        {centers[step->high] - 29, baseline + 38, centers[step->high] + 29, baseline + 64},
                        kCoral,
                        WHITE,
                        11);
                }
            }
        }

        if (step != nullptr && step->phase == Phase::Search && step->low >= 0 && step->high >= step->low &&
            step->low < count && step->high < count) {
            const int rangeLeft = centers[step->low];
            const int rangeRight = centers[step->high];
            setlinecolor(kBlue);
            setlinestyle(PS_SOLID, 2);
            line(rangeLeft, baseline + 34, rangeRight, baseline + 34);
            setlinestyle(PS_SOLID, 1);
        }
    }

    void RenderInfoPanel(Rect card, const VisualStep* step) const {
        const Rect panel{
            card.left + 26,
            card.top + 466,
            card.right - 26,
            card.top + 552};
        setfillcolor(RGB(247, 249, 252));
        solidroundrect(panel.left, panel.top, panel.right, panel.bottom, 16, 16);
        setlinecolor(RGB(236, 240, 246));
        setlinestyle(PS_SOLID, 1);
        roundrect(panel.left, panel.top, panel.right, panel.bottom, 16, 16);

        const std::wstring title = step ? step->title : L"输入提示";
        const std::wstring detail = step
            ? step->detail
            : L"输入无序数组与目标值，然后开始自动播放或逐步观察算法。";
        const COLORREF accent = step ? ActionColor(step->action) : kBlue;

        DrawDot(panel.left + 24, panel.top + 27, 5, accent);
        DrawSingleLine(
            title,
            {panel.left + 40, panel.top + 12, panel.right - 160, panel.top + 44},
            17,
            kText,
            DT_LEFT,
            kSemiBold);
        DrawSingleLine(
            detail,
            {panel.left + 24, panel.top + 43, panel.right - 170, panel.top + 75},
            13,
            kMuted,
            DT_LEFT,
            kSemiBold);

        COLORREF pillFill = kBlueSoft;
        COLORREF pillText = kBlue;
        std::wstring status = L"待开始";

        if (step) {
            switch (step->action) {
            case Action::Compare:
            case Action::Swap:
                pillFill = kAmberSoft;
                pillText = kAmber;
                status = L"排序进行中";
                break;
            case Action::SortComplete:
                pillFill = kBlueSoft;
                pillText = kBlue;
                status = L"排序完成";
                break;
            case Action::SearchStart:
            case Action::SearchCompare:
            case Action::SearchNarrow:
                pillFill = kTealSoft;
                pillText = kTeal;
                status = L"二分查找中";
                break;
            case Action::SearchFound:
                pillFill = kTealSoft;
                pillText = kTeal;
                status = L"查找成功";
                break;
            case Action::SearchNotFound:
                pillFill = kCoralSoft;
                pillText = kCoral;
                status = L"未找到";
                break;
            case Action::Initialize:
                status = L"准备排序";
                break;
            }
        }

        DrawPill(
            status,
            {panel.right - 160, panel.top + 17, panel.right - 18, panel.top + 51},
            pillFill,
            pillText,
            12);
    }
};

} // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    HWND window = initgraph(kWindowWidth, kWindowHeight);
    if (window == nullptr) {
        MessageBoxW(nullptr, L"无法创建 EasyX 窗口。", L"启动失败", MB_OK | MB_ICONERROR);
        return 1;
    }

    SetWindowTextW(window, L"二分查找可视化演示");

    RECT windowRect;
    if (GetWindowRect(window, &windowRect)) {
        const int windowWidth = windowRect.right - windowRect.left;
        const int windowHeight = windowRect.bottom - windowRect.top;
        const int screenWidth = GetSystemMetrics(SM_CXSCREEN);
        const int screenHeight = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(
            window,
            nullptr,
            std::max(0, (screenWidth - windowWidth) / 2),
            std::max(0, (screenHeight - windowHeight) / 2),
            0,
            0,
            SWP_NOSIZE | SWP_NOZORDER);
    }

    VisualizerApp app;
    const int result = app.Run(window);
    closegraph();
    return result;
}
