#pragma once

#include <firefly_base/gui/controls/FBButton.hpp>
#include <firefly_base/gui/shared/FBAutoSize.hpp>
#include <firefly_base/gui/shared/FBPlugGUIListeners.hpp>
#include <firefly_base/gui/components/FBCardComponent.hpp>
#include <firefly_base/gui/components/FBGridComponent.hpp>
#include <firefly_base/gui/components/FBContentComponent.hpp>
#include <firefly_base/gui/components/FBThemingComponent.hpp>
#include <firefly_base/base/topo/runtime/FBTopoIndices.hpp>

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <vector>
#include <functional>

class FBPlugGUI;
struct FBTheme;
struct FBColorScheme;  
struct FBRuntimeGUIParam;

inline int constexpr FBTabBarDepth = 20;
inline int constexpr FBTabBarDepthBig = 22;

class FBModuleSelector
{
protected:
  FBPlugGUI* const _plugGUI;
  std::vector<FBTopoIndices> _moduleIndices = {};

  FBModuleSelector(FBPlugGUI* plugGUI);
  void SelectModuleGUI(int index);
  void ShowModulePopupMenuFor(int index, juce::Component* clicked);

public:
  virtual ~FBModuleSelector() {}
  juce::PopupMenu extendedMenu = {};
  std::function<void(FBPlugGUI* plugGUI, FBTopoIndices const&, int)> extendedMenuHandler = {};
};

class FBTabBarButton:
public juce::TabBarButton
{
public:
  bool large = false;
  bool centerText = false;

  FBTabBarButton(
    const juce::String& name, 
    juce::TabbedButtonBar& bar);

  virtual bool IsModuleTab() const { return false; }
  void clicked(const juce::ModifierKeys& modifiers) override;
};

class FBAutoSizeTabComponent:
public juce::TabbedComponent,
public IFBHorizontalAutoSize
{
protected:
  FBPlugGUI* const _tabPlugGUI;
  bool const _big;

public:
  FBAutoSizeTabComponent(FBPlugGUI* plugGUI);
  FBAutoSizeTabComponent(FBPlugGUI* plugGUI, bool big);

  bool Big() const { return _big; }
  int FixedWidth(int height) const override;
  void AddTab(std::string const& header, bool centerText, juce::Component* component);
  
  juce::TabBarButton* createTabButton(const juce::String& tabName, int tabIndex) override;
  void currentTabChanged(int newCurrentTabIndex, const juce::String& newCurrentTabName) override;
};

class FBSelectButton:
public FBAutoSizeButton
{
  bool const _isTop;
  bool const _isBottom;
  bool const _isLeft;
  bool const _isRight;
  std::string const _autoSizeText;
  bool const _centerText;

public:
  FBSelectButton(FBPlugGUI* plugGUI, std::string const& text, bool centerText, std::string const& autoSizeText, bool isTop, bool isBottom, bool isLeft, bool isRight);
  void mouseUp(const juce::MouseEvent& event) override;

  bool IsTop() const { return _isTop; }
  bool IsBottom() const { return _isBottom; }
  bool IsLeft() const { return _isLeft; }
  bool IsRight() const { return _isRight; }
  bool CenterText() const { return _centerText; }
  int FixedWidth(int height) const override;
};

class FBSelectLabel:
public FBAutoSizeLabel
{
  bool const _isTop;
  bool const _isBottom;
  bool const _isLeft;
  bool const _isRight;

public:
  FBSelectLabel(FBPlugGUI* plugGUI, std::string const& text, bool isTop, bool isBottom, bool isLeft, bool isRight);

  bool IsTop() const { return _isTop; }
  bool IsBottom() const { return _isBottom; }
  bool IsLeft() const { return _isLeft; }
  bool IsRight() const { return _isRight; }
  int FixedWidth(int height) const override;
};

class FBSelectComponent:
public juce::Component,
public FBModuleSelector,
public IFBGUIResetListener
{
  int const _rows;
  int const _cols;
  std::function<int()> _resetToIndex;
  std::unique_ptr<FBCardComponent> _card = {};
  std::unique_ptr<FBHeaderCardComponent> _header = {};
  std::unique_ptr<FBMarginComponent> _marginSelect = {};
  std::unique_ptr<FBMarginComponent> _marginContent = {};
  std::unique_ptr<FBGridComponent> _mainGrid = {};
  std::unique_ptr<FBGridComponent> _selectGrid = {};
  std::unique_ptr<FBContentComponent> _content = {};
  std::vector<juce::Component*> _components = {};
  std::vector<std::unique_ptr<FBSelectLabel>> _labels = {};
  std::vector<std::unique_ptr<FBSelectButton>> _buttons = {};

  void Select(int index);

public:
  ~FBSelectComponent();
  FBSelectComponent(
    FBPlugGUI* plugGUI,
    std::string const& header,
    int headerWidthRelative,
    int contentWidthRelative,
    std::vector<int> const& rows,
    std::vector<int> const& cols,
    std::function<int()> resetToIndex);

  void resized() override;
  void mouseUp(const juce::MouseEvent& event) override;
  void OnResetRequest() override;

  void AddLabel(int row, int col, std::string const& text);
  void AddSelector(int row, int col, FBTopoIndices const& moduleIndices, std::string const& text, bool centerText, std::string autoSizeText, juce::Component* component);
};