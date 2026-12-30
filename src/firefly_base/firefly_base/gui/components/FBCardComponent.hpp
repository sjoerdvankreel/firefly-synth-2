#pragma once

#include <firefly_base/gui/shared/FBAutoSize.hpp>
#include <firefly_base/gui/shared/FBPlugGUIListeners.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <chrono>
#include <string>
#include <vector>
#include <functional>

class FBPlugGUI;
struct FBRuntimeParam;

class FBCardComponent :
public juce::Component,
public IFBHorizontalAutoSize,
public IFBVerticalAutoSize
{
  FBPlugGUI* const _plugGUI;
  juce::Component* const _content;
  bool const _margin;

public: 
  FBCardComponent(FBPlugGUI* plugGUI, juce::Component* content, bool margin = true);
  
  void resized() override;
  void paint(juce::Graphics& g) override;
  int FixedHeight() const override;
  int FixedWidth(int height) const override;
};

class FBHeaderCardComponent :
public juce::Component,
public IFBHorizontalAutoSize,
public IFBVerticalAutoSize
{
  FBPlugGUI* const _plugGUI;
  std::string _header;
  bool const _gradient;
  FBCardComponent* const _content;

public: 
  static inline int const HeaderHeight = 16;
  static void PaintHeader(
    juce::Graphics& g, FBPlugGUI* plugGUI, juce::Colour const& primary,
    juce::Rectangle<float> const& bounds, std::string const& text, bool gradient);

  FBHeaderCardComponent(FBPlugGUI* plugGUI, std::string const& header, bool gradient, FBCardComponent* content);
  
  void resized() override;
  void paint(juce::Graphics& g) override;
  int FixedHeight() const override;
  int FixedWidth(int height) const override;
  void SetHeader(std::string const& header);
};

// Header text is "NAME: TEXT", all caps, where text is updated when any of the params change.
class FBParamHeaderCardComponent final :
public FBHeaderCardComponent,
public IFBParamListener
{
  FBPlugGUI* const _plugGUI;
  std::string const _name;
  std::vector<FBRuntimeParam const*> const _params;
  std::function<std::string(std::vector<double> const&)> const _normalizedToText;

  void UpdateHeader();

public:
  ~FBParamHeaderCardComponent();
  FBParamHeaderCardComponent(
    FBPlugGUI* plugGUI, std::string const& name, bool gradient,
    FBRuntimeParam const* param, FBCardComponent* content);
  FBParamHeaderCardComponent(
    FBPlugGUI* plugGUI, std::string const& name, bool gradient,
    std::vector<FBRuntimeParam const*> const& params,
    std::function<std::string(std::vector<double> const&)> normalizedToText,
    FBCardComponent* content);

  void AudioParamChanged(int index, double normalized, bool changedFromUI) override;
};