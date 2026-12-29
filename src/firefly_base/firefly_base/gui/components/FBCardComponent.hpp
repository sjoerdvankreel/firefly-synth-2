#pragma once

#include <firefly_base/gui/shared/FBAutoSize.hpp>
#include <juce_gui_basics/juce_gui_basics.h>
#include <chrono>

class FBPlugGUI;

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
  std::string const _header;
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
};