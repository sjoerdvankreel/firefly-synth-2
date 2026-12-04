#include <firefly_synth/shared/FFPlugTopo.hpp>
#include <firefly_synth/shared/FFPlugState.hpp>
#include <firefly_synth/dsp/plug/FFPlugProcessor.hpp>

#include <firefly_base/dsp/shared/FBTuning.hpp>
#include <firefly_base_clap/FBCLAPPlugin.hpp>

#include <firefly_base/gui/shared/FBGUI.hpp>
#include <firefly_base/dsp/host/FBHostProcessor.hpp>
#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/base/shared/FBExchangeStateQueue.hpp>
#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>

#include <juce_gui_basics/juce_gui_basics.h>
#include <clap/clap.h>

#include <mutex>
#include <cstring>

#ifdef FF_IS_FX
#if FF_IS_FX
#define FF_PLUGIN_FEATURE CLAP_PLUGIN_FEATURE_AUDIO_EFFECT
auto constexpr FFPlugName = FFPlugNameFX;
auto constexpr FFPlugUniqueId = FFPlugUniqueIdFX;
#else
#define FF_PLUGIN_FEATURE CLAP_PLUGIN_FEATURE_INSTRUMENT
auto constexpr FFPlugName = FFPlugNameInst;
auto constexpr FFPlugUniqueId = FFPlugUniqueIdInst;
#endif
#else
#error
#endif

class FFCLAPPlugin:
public FBCLAPPlugin
{
public:
  std::string OnlineManualLocation() const override 
  { return FFPlugOnlineManualLocation; }
  std::unique_ptr<IFBPlugProcessor> MakePlugProcessor() override
  { return std::make_unique<FFPlugProcessor>(this); }

  FB_NOCOPY_NOMOVE_NODEFCTOR(FFCLAPPlugin);
  FFCLAPPlugin(std::unique_ptr<FFStaticTopo>&& topo, clap_plugin_descriptor const* desc, clap_host const* host):
  FBCLAPPlugin(std::move(topo), desc, host, FBTuningGetMTSClient(), std::make_unique<FBExchangeStateQueue<FBQueuedExchangeState<FFExchangeState>>>()) {}
};

// CLAP 1.2: init/deinit may be called multiple times, only act on the first/last one.
static int InitCount = 0;
static std::mutex InitMutex = {};

static void CLAP_ABI 
Deinit()
{
  std::lock_guard<std::mutex> lock(InitMutex);
  if (InitCount == 0 || --InitCount != 0)
    return;
  FBTuningTerminate();
  FBGUITerminate();
  FBUtilityTerminate();
  FBLogTerminate();
}

static bool CLAP_ABI 
Init(char const*) 
{ 
  std::lock_guard<std::mutex> lock(InitMutex);
  if (InitCount++ != 0)
    return true;
  auto meta = FFPlugMeta(FBPlugFormat::CLAP, FF_IS_FX != 0);
  FBLogInit(meta);
  FBUtilityInit(meta);
  FBGUIInit();
  FBTuningInit();
  return true;
}

static char const*
Features[] = { FF_PLUGIN_FEATURE, CLAP_PLUGIN_FEATURE_STEREO, nullptr };
static std::uint32_t CLAP_ABI
GetPluginCount(struct clap_plugin_factory const*) { return 1; }

static clap_plugin_descriptor_t const*
GetPluginDescriptor(
  clap_plugin_factory const*, std::uint32_t)
{
  FB_LOG_ENTRY_EXIT();
  static clap_plugin_descriptor_t result = {};
  result.features = Features;
  result.url = FFVendorURL;
  result.name = FFPlugName;
  result.id = FFPlugUniqueId;
  result.vendor = FFVendorName;
  result.version = FF_PLUG_VERSION;
  result.clap_version = CLAP_VERSION_INIT;
  return &result;
}; 

static clap_plugin_t const* CLAP_ABI
CreatePlugin(
  struct clap_plugin_factory const* /*factory*/,
  clap_host_t const* host, char const* pluginId)
{
  FB_LOG_ENTRY_EXIT();
  return FBWithLogException([host, pluginId]()
  {
    auto const* desc = GetPluginDescriptor(nullptr, 0);
    if (strcmp(desc->id, pluginId))
      return static_cast<clap_plugin_t const*>(nullptr);
    return (new FFCLAPPlugin(FFMakeTopo(FBPlugFormat::CLAP, FF_IS_FX != 0), desc, host))->clapPlugin();
  });
}

static void const*
GetFactory(char const* factoryId)
{
  FB_LOG_ENTRY_EXIT();
  if (strcmp(factoryId, CLAP_PLUGIN_FACTORY_ID)) 
    return nullptr;

  static clap_plugin_factory result;
  result.create_plugin = CreatePlugin;
  result.get_plugin_count = GetPluginCount;
  result.get_plugin_descriptor = GetPluginDescriptor;
  return &result;
}

extern "C" CLAP_EXPORT
clap_plugin_entry_t const clap_entry =
{
  .clap_version = CLAP_VERSION_INIT,
  .init = Init,
  .deinit = Deinit,
  .get_factory = GetFactory
};