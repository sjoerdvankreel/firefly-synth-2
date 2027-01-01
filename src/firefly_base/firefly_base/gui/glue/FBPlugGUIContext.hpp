#pragma once

#include <firefly_base/base/shared/FBUtility.hpp>

class FBHostContext;
struct FBStaticGUIParam;

class FBPlugGUIContext
{
  double _systemScale = 1.0;
  bool _hostProvidedSystemScale = false;
  FBHostContext* const _hostContext;
  double CombinedScale() const;

protected:
  FB_NOCOPY_NOMOVE_NODEFCTOR(FBPlugGUIContext);
  FBPlugGUIContext(FBHostContext* const hostContext);
  virtual void RequestRescale(double combinedScale) = 0;
  bool SetFallbackSystemScale(double scale);

public:
  virtual void RequestRepaint() = 0;
  void SetSystemScale(double scale);
  void SetUserScaleByHostWidth(int width);
  std::pair<int, int> GetHostSize() const;
  int GetHeightForAspectRatio(int width) const;
  void ClampHostSizeForScale(int& width, int& height) const;
  FBHostContext* HostContext() { return _hostContext; }
  FBHostContext const* HostContext() const { return _hostContext; }

  virtual ~FBPlugGUIContext() {}
  virtual void RemoveFromDesktop() = 0;
  virtual void UpdateExchangeState() = 0;
  virtual void SetVisible(bool visible) = 0;
  // Returns true if the host size changed as a result.
  virtual bool AddToDesktop(void* parent) = 0;
  virtual void SetGUIParamNormalizedFromHost(int index, double normalized) = 0;
  virtual void SetAudioParamNormalizedFromHost(int index, double normalized) = 0;
};