#include <firefly_base/base/topo/static/FBStaticTopo.hpp>
#include <firefly_base/base/topo/runtime/FBTopoDetail.hpp>
#include <firefly_base/base/topo/runtime/FBRuntimeTopo.hpp>

#include <firefly_base/base/shared/FBHostContext.hpp>
#include <firefly_base/base/shared/FBLogging.hpp>
#include <firefly_base/base/state/main/FBGUIStateContainer.hpp>
#include <firefly_base/base/state/proc/FBProcStateContainer.hpp>
#include <firefly_base/base/state/main/FBScalarStateContainer.hpp>
#include <firefly_base/gui/shared/FBTheme.hpp>

#include <juce_core/juce_core.h>
#include <sstream>

using namespace juce;

static int const
FileFormatVersion = 2;
static std::string const
Magic = "{84A1EBED-4BE5-47F2-8E53-13B965628974}";

static std::map<FBTopoIndices, int>
MakeModuleTopoToRuntime(
  std::vector<FBRuntimeModule> const& modules)
{
  std::map<FBTopoIndices, int> result;
  for (int m = 0; m < modules.size(); m++)
    result[modules[m].topoIndices] = m;
  return result;
}

static std::vector<FBRuntimeModule>
MakeRuntimeModules(FBStaticTopo const& topo)
{
  int runtimeIndex = 0;
  int runtimeParamStart = 0;
  int runtimeGUIParamStart = 0;
  int runtimeCVOutputStart = 0;
  std::vector<FBRuntimeModule> result;
  for (int m = 0; m < topo.modules.size(); m++)
    for (int s = 0; s < topo.modules[m].slotCount; s++)
    {
      FBTopoIndices topoIndices;
      topoIndices.slot = s;
      topoIndices.index = m;
      auto module = FBRuntimeModule(topo, topo.modules[m], topoIndices, runtimeIndex++, runtimeParamStart, runtimeGUIParamStart, runtimeCVOutputStart);
      result.push_back(module);
      runtimeParamStart += static_cast<int>(module.params.size());
      runtimeGUIParamStart += static_cast<int>(module.guiParams.size());
      runtimeCVOutputStart += static_cast<int>(module.cvOutputs.size());
    }
  return result;
}

FBRuntimeTopo::
FBRuntimeTopo(std::unique_ptr<FBStaticTopo>&& topo_) :
  static_(std::move(topo_)),
  modules(MakeRuntimeModules(*static_)),
  audio(FBRuntimeParamsTopo<FBRuntimeParam>(modules)),
  gui(FBRuntimeParamsTopo<FBRuntimeGUIParam>(modules)),
  moduleTopoToRuntime(MakeModuleTopoToRuntime(modules))
{
#ifndef NDEBUG
  std::set<std::string> allIds = {};
  std::set<std::string> moduleNames = {};
  for (int m = 0; m < static_->modules.size(); m++)
  {
    auto const& module = static_->modules[m];
    FB_ASSERT(allIds.insert(module.id).second);
    FB_ASSERT(moduleNames.insert(module.name).second);
    for (int p = 0; p < module.params.size(); p++)
    {
      auto const& param = static_->modules[m].params[p];
      FB_ASSERT(allIds.insert(param.id).second);
      if (param.type == FBParamType::List)
      {
        std::set<std::string> allListIds = {};
        for (int i = 0; i < param.List().items.size(); i++)
          FB_ASSERT(allListIds.insert(param.List().items[i].id).second);
      }
    }
  }
  std::set<FBTopoIndices> allProcessorOrder = {};
  for (int m = 0; m < static_->modules.size(); m++)
    for (int s = 0; s < static_->modules[m].slotCount; s++)
      allProcessorOrder.insert({ m, s });
  std::set<FBTopoIndices> plugProcessorOrder = {};
  for (int o = 0; o < static_->moduleProcessOrder.size(); o++)
    FB_ASSERT(plugProcessorOrder.insert(static_->moduleProcessOrder[o]).second);
  FB_ASSERT(allProcessorOrder.size() == plugProcessorOrder.size());
  for (auto const& e : allProcessorOrder)
    FB_ASSERT(plugProcessorOrder.contains(e));
#endif
}

FBRuntimeModule const*
FBRuntimeTopo::ModuleAtTopo(
  FBTopoIndices const& topoIndices) const
{
  return &modules[moduleTopoToRuntime.at(topoIndices)];
}

std::string
FBRuntimeTopo::PrintParamList() const
{
  std::ostringstream result = {};
  for (int i = 0; i < audio.params.size(); i++)
  {
    auto const& param = audio.params[i];
    result << "Index: " << i << "\n";
    result << "\tTag: " << param.tag << "\n";
    result << "\tName: " << param.longName << "\n";
    result << "\tId: " << param.id << "\n";
  }
  return result.str();
}

FBColorScheme const*
FBRuntimeTopo::FindSchemeForComponent(FBTheme const& theme, int componentId) const
{
  auto componentIter = static_->themedComponents.find(componentId);
  if (componentIter != static_->themedComponents.end())
  {
    auto schemeIter = theme.global.componentColors.find(FBCleanTopoId(componentIter->second.id));
    if (schemeIter != theme.global.componentColors.end())
      return &theme.global.colorSchemes.at(schemeIter->second.colorScheme);
  }
  return nullptr;
}

FBColorScheme const* 
FBRuntimeTopo::FindSchemeForModule(FBTheme const& theme, int runtimeModuleIndex) const
{
  auto moduleIter = theme.moduleColors.find(runtimeModuleIndex);
  if (moduleIter != theme.moduleColors.end())
    return &theme.global.colorSchemes.at(moduleIter->second.colorScheme);
  return nullptr;
}

FBColorScheme const* 
FBRuntimeTopo::FindSchemeForGUI(FBTheme const& theme, int runtimeModuleIndex, int runtimeParamIndex) const
{
  auto moduleIter = theme.moduleColors.find(runtimeModuleIndex);
  if (moduleIter != theme.moduleColors.end())
  {
    auto paramIter = moduleIter->second.guiParamColorSchemes.find(runtimeParamIndex);
    if (paramIter == moduleIter->second.guiParamColorSchemes.end())
      return &theme.global.colorSchemes.at(moduleIter->second.colorScheme);
    return &theme.global.colorSchemes.at(paramIter->second);
  }
  return nullptr;
}

FBColorScheme const* 
FBRuntimeTopo::FindSchemeForAudio(FBTheme const& theme, int runtimeModuleIndex, int runtimeParamIndex) const
{
  auto moduleIter = theme.moduleColors.find(runtimeModuleIndex);
  if (moduleIter != theme.moduleColors.end())
  {
    auto paramIter = moduleIter->second.audioParamColorSchemes.find(runtimeParamIndex);
    if (paramIter == moduleIter->second.audioParamColorSchemes.end())
      return &theme.global.colorSchemes.at(moduleIter->second.colorScheme);
    return &theme.global.colorSchemes.at(paramIter->second);
  }
  return nullptr;
}

std::vector<std::uint8_t> 
FBRuntimeTopo::SaveStateToBytes(
  FBHostContext const& hostContext, 
  FBScalarStateContainer const& audioParams,
  bool patchOnly) const
{
  std::vector<std::uint8_t> result;
  result.insert(result.end(), (uint8_t*)Magic.data(), (uint8_t*)Magic.data() + Magic.length());
  result.insert(result.end(), (uint8_t*)&FileFormatVersion, (uint8_t*)&FileFormatVersion + sizeof(FileFormatVersion));

  juce::MemoryOutputStream os;
  juce::GZIPCompressorOutputStream zipOs(os);
  auto string = JSON::toString(SaveStateToVar(hostContext, audioParams, patchOnly));
  zipOs.writeString(string);
  zipOs.flush();
  result.insert(result.end(), (uint8_t*)os.getData(), (uint8_t*)os.getData() + os.getDataSize());
  return result;
}

bool 
FBRuntimeTopo::LoadVST3PreFormat2GUIFromBytes(
  std::vector<std::uint8_t> const& bytes,
  FBHostContext& hostContext) const
{
  FB_LOG_ENTRY_EXIT();

  // VST3 old format had everything in 2 streams: processor and controller
  // here we deal with the controller only
  // note: this is only for load not save. new format has 1 stream only

  juce::var oldJsonVar;
  std::string stext((char*)bytes.data(), (char*)bytes.data() + bytes.size());
  juce::String text(stext);
  if (!FBParseJson(text, oldJsonVar))
    return false;

  auto oldJson = oldJsonVar.getDynamicObject();

  // from here on it's really best-effort
  // hosts behave very differently when plug switched from processor/controller with kDistributable to SingleComponentEffect
  // i prefer to keep as much stuff intact as possible, but as long as all the audio params are ok (LoadVST3FromBytesWithPreFormat2Check), were good anyway

  if (oldJson->hasProperty("patchName"))
    hostContext.SetPatchName(oldJson->getProperty("patchName").toString().toStdString());
  if (oldJson->hasProperty("themeName"))
    hostContext.SetThemeName(oldJson->getProperty("themeName").toString().toStdString());
  if (oldJson->hasProperty("instanceName"))
    hostContext.SetInstanceName(oldJson->getProperty("instanceName").toString().toStdString());

  std::map<int, std::string> paramNameOverrides;
  var const& paramNameOverridesVar = oldJson->getProperty("paramNameOverrides");
  if (paramNameOverridesVar.isObject())
    if (LoadParamNameOverridesFromVar(paramNameOverridesVar, paramNameOverrides))
      hostContext.SetAudioParamNameOverrides(paramNameOverrides);

  // note: never return false from here -- we can live without this info
  // theres no need to repeat the magic/id/fileformat checks -- regular load will catch them
  // but, we do need to parse the version info for conversion to kick in

  if (oldJson->hasProperty("params"))
  {
    var const& oldGuiParams = oldJson->getProperty("params");
    auto* oldGuiParamsJson = oldGuiParams.getDynamicObject();
    if (!oldGuiParamsJson->hasProperty("major") || !oldGuiParamsJson->getProperty("major").isInt())
    {
      FB_LOG_ERROR("Old VST3 GUI json is missing major.");
      return true;
    }
    if (!oldGuiParamsJson->hasProperty("minor") || !oldGuiParamsJson->getProperty("minor").isInt())
    {
      FB_LOG_ERROR("Old VST3 GUI json is missing minor.");
      return true;
    }
    if (!oldGuiParamsJson->hasProperty("patch") || !oldGuiParamsJson->getProperty("patch").isInt())
    {
      FB_LOG_ERROR("Old VST3 GUI json is missing patch.");
      return true;
    }

    FBPlugVersion loadingVersion = {};
    loadingVersion.major = static_cast<int>(oldGuiParamsJson->getProperty("major"));
    loadingVersion.minor = static_cast<int>(oldGuiParamsJson->getProperty("minor"));
    loadingVersion.patch = static_cast<int>(oldGuiParamsJson->getProperty("patch"));
    
    if (oldGuiParamsJson->hasProperty("state"))
    {
      FBGUIStateContainer loadGuiParams(*this);
      if(LoadParamStateFromVar(oldGuiParamsJson->getProperty("state"), loadingVersion, true, loadGuiParams, this->gui, false))
        hostContext.GUIState()->CopyFrom(loadGuiParams);
    }
  }

  return true;
}

bool
FBRuntimeTopo::LoadVST3FromBytesWithPreFormat2Check(
  std::vector<std::uint8_t> const& bytes,
  FBHostContext& hostContext,
  FBScalarStateContainer& audioParams) const
{
  FB_LOG_ENTRY_EXIT();

  if (LoadStateFromBytes(bytes, hostContext, audioParams, false))
    return true;

  // now we need to reconstruct the new format from the old
  // VST3 old format had everything in 2 streams: processor and controller
  // here we deal with the processor only

  juce::var oldJsonVar;
  std::string stext((char*)bytes.data(), (char*)bytes.data() + bytes.size());
  juce::String text(stext);
  if (!FBParseJson(text, oldJsonVar))
    return false;

  auto oldJson = oldJsonVar.getDynamicObject();
  auto newJson = std::make_unique<juce::DynamicObject>();
  if (!oldJson->hasProperty("magic") ||
    !oldJson->getProperty("magic").isString() ||
    oldJson->getProperty("magic").toString().toStdString() != Magic)
  {
    FB_LOG_ERROR("Old VST3 json has wrong magic.");
    return false;
  }

  if (!oldJson->hasProperty("id"))
  {
    FB_LOG_ERROR("Old VST3 json is missing id.");
    return false;
  }
  newJson->setProperty("pluginId", oldJson->getProperty("id"));

  if (!oldJson->hasProperty("major"))
  {
    FB_LOG_ERROR("Old VST3 json is missing major.");
    return false;
  }
  newJson->setProperty("pluginVersionMajor", oldJson->getProperty("major"));

  if (!oldJson->hasProperty("minor"))
  {
    FB_LOG_ERROR("Old VST3 json is missing minor.");
    return false;
  }
  newJson->setProperty("pluginVersionMinor", oldJson->getProperty("minor"));

  if (!oldJson->hasProperty("patch"))
  {
    FB_LOG_ERROR("Old VST3 json is missing patch.");
    return false;
  }
  newJson->setProperty("pluginVersionPatch", oldJson->getProperty("patch"));

  newJson->setProperty("guiAudioClips", var(new DynamicObject));
  newJson->setProperty("dspAudioClips", var(new DynamicObject));

  var emptyArray;
  emptyArray.resize(0);
  newJson->setProperty("patchName", "");
  newJson->setProperty("themeName", "");
  newJson->setProperty("instanceName", "");
  newJson->setProperty("paramNameOverrides", var(new DynamicObject));
  newJson->setProperty("guiParams", emptyArray);

  if (!oldJson->hasProperty("state"))
  {
    FB_LOG_ERROR("Old VST3 json is missing state.");
    return false;
  }
  newJson->setProperty("audioParams", oldJson->getProperty("state"));
  return LoadStateFromVar(var(newJson.release()), hostContext, audioParams, false);
}

bool 
FBRuntimeTopo::LoadCLAPFromBytesWithPreFormat2Check(
  std::vector<std::uint8_t> const& bytes,
  FBHostContext& hostContext,
  FBScalarStateContainer& audioParams) const
{
  FB_LOG_ENTRY_EXIT();

  if (LoadStateFromBytes(bytes, hostContext, audioParams, false))
    return true;

  // now we need to reconstruct the new format from the old
  // CLAP old format had everything in 1 stream, just juggled around a bit

  juce::var oldJsonVar;
  std::string stext((char*)bytes.data(), (char*)bytes.data() + bytes.size());
  juce::String text(stext);
  if (!FBParseJson(text, oldJsonVar))
    return false;

  auto oldJson = oldJsonVar.getDynamicObject();
  if (!oldJson->hasProperty("edit"))
  {
    FB_LOG_ERROR("Old CLAP json has no edit state.");
    return false;
  }
  var const& oldEditJsonVar = oldJson->getProperty("edit");
  auto* oldEditJson = oldEditJsonVar.getDynamicObject();

  auto newJson = std::make_unique<juce::DynamicObject>();
  if (!oldEditJson->hasProperty("magic") ||
    !oldEditJson->getProperty("magic").isString() ||
    oldEditJson->getProperty("magic").toString().toStdString() != Magic)
  {
    FB_LOG_ERROR("Old CLAP json has wrong magic.");
    return false;
  }

  if (!oldEditJson->hasProperty("id"))
  {
    FB_LOG_ERROR("Old CLAP json is missing id.");
    return false;
  }
  newJson->setProperty("pluginId", oldEditJson->getProperty("id"));

  if (!oldEditJson->hasProperty("major"))
  {
    FB_LOG_ERROR("Old CLAP json is missing major.");
    return false;
  }
  newJson->setProperty("pluginVersionMajor", oldEditJson->getProperty("major"));

  if (!oldEditJson->hasProperty("minor"))
  {
    FB_LOG_ERROR("Old CLAP json is missing minor.");
    return false;
  }
  newJson->setProperty("pluginVersionMinor", oldEditJson->getProperty("minor"));

  if (!oldEditJson->hasProperty("patch"))
  {
    FB_LOG_ERROR("Old CLAP json is missing patch.");
    return false;
  }
  newJson->setProperty("pluginVersionPatch", oldEditJson->getProperty("patch"));

  newJson->setProperty("guiAudioClips", var(new DynamicObject));
  newJson->setProperty("dspAudioClips", var(new DynamicObject));

  var emptyArray;
  emptyArray.resize(0);
  newJson->setProperty("patchName", "");
  newJson->setProperty("themeName", "");
  newJson->setProperty("instanceName", "");
  newJson->setProperty("paramNameOverrides", var(new DynamicObject));
  newJson->setProperty("guiParams", emptyArray);

  if (oldJson->hasProperty("gui"))
  {
    var const& oldGuiJsonVar = oldJson->getProperty("gui");
    auto* oldGuiJson = oldGuiJsonVar.getDynamicObject();
    if (oldGuiJson->hasProperty("patchName"))
      newJson->setProperty("patchName", oldGuiJson->getProperty("patchName"));
    if (oldGuiJson->hasProperty("themeName"))
      newJson->setProperty("themeName", oldGuiJson->getProperty("themeName"));
    if (oldGuiJson->hasProperty("instanceName"))
      newJson->setProperty("instanceName", oldGuiJson->getProperty("instanceName"));
    if (oldGuiJson->hasProperty("paramNameOverrides"))
      newJson->setProperty("paramNameOverrides", oldGuiJson->getProperty("paramNameOverrides"));
    if (oldGuiJson->hasProperty("params"))
    {
      var const& oldGuiParamsVar = oldGuiJson->getProperty("params");
      auto oldGuiParamsObj = oldGuiParamsVar.getDynamicObject();
      if(oldGuiParamsObj->hasProperty("state"))
        newJson->setProperty("guiParams", oldGuiParamsObj->getProperty("state"));
    }
  }
  
  if (!oldEditJson->hasProperty("state"))
  {
    FB_LOG_ERROR("Old CLAP json is missing state.");
    return false;
  }
  newJson->setProperty("audioParams", oldEditJson->getProperty("state"));
  return LoadStateFromVar(var(newJson.release()), hostContext, audioParams, false);
}

bool 
FBRuntimeTopo::LoadPatchFromBytesWithPreFormat2Check(
  std::vector<std::uint8_t> const& bytes,
  FBHostContext& hostContext,
  FBScalarStateContainer& audioParams) const
{
  FB_LOG_ENTRY_EXIT();

  if (LoadStateFromBytes(bytes, hostContext, audioParams, true))
    return true;

  // now we need to reconstruct the new format from the old
  // patch old format had everything in 1 stream, just juggled around a bit

  juce::var oldJsonVar;
  std::string stext((char*)bytes.data(), (char*)bytes.data() + bytes.size());
  juce::String text(stext);
  if (!FBParseJson(text, oldJsonVar))
    return false;
 
  var oldPatchState;
  var oldParamNameOverrides;
  bool haveOldParamNameOverrides = false;
  auto* oldEitherJson = oldJsonVar.getDynamicObject();
  if (oldEitherJson->hasProperty("patchState"))
  {
    oldPatchState = oldEitherJson->getProperty("patchState");
    if (oldEitherJson->hasProperty("paramNameOverrides"))
    {
      oldParamNameOverrides = oldEitherJson->getProperty("paramNameOverrides");
      haveOldParamNameOverrides = true;
    }
  }
  else
  {
    oldPatchState = oldJsonVar;
  }

  auto newJson = std::make_unique<juce::DynamicObject>();
  auto oldPatchJson = oldPatchState.getDynamicObject();

  if (!oldPatchJson->hasProperty("magic") || 
    !oldPatchJson->getProperty("magic").isString() || 
    oldPatchJson->getProperty("magic").toString().toStdString() != Magic)
  {
    FB_LOG_ERROR("Old patch json has wrong magic.");
    return false;
  }

  if (!oldPatchJson->hasProperty("id"))
  {
    FB_LOG_ERROR("Old patch json is missing id.");
    return false;
  }
  newJson->setProperty("pluginId", oldPatchJson->getProperty("id"));

  if (!oldPatchJson->hasProperty("major"))
  {
    FB_LOG_ERROR("Old patch json is missing major.");
    return false;
  }
  newJson->setProperty("pluginVersionMajor", oldPatchJson->getProperty("major"));

  if (!oldPatchJson->hasProperty("minor"))
  {
    FB_LOG_ERROR("Old patch json is missing minor.");
    return false;
  }
  newJson->setProperty("pluginVersionMinor", oldPatchJson->getProperty("minor"));

  if (!oldPatchJson->hasProperty("patch"))
  {
    FB_LOG_ERROR("Old patch json is missing patch.");
    return false;
  }
  newJson->setProperty("pluginVersionPatch", oldPatchJson->getProperty("patch"));

  newJson->setProperty("patchName", "");
  newJson->setProperty("guiAudioClips", var(new DynamicObject));
  newJson->setProperty("dspAudioClips", var(new DynamicObject));
  if (haveOldParamNameOverrides)
    newJson->setProperty("paramNameOverrides", oldParamNameOverrides);
  else
    newJson->setProperty("paramNameOverrides", var(new DynamicObject));

  if (!oldPatchJson->hasProperty("state"))
  {
    FB_LOG_ERROR("Old patch json is missing state.");
    return false;
  }
  newJson->setProperty("audioParams", oldPatchJson->getProperty("state"));
  return LoadStateFromVar(var(newJson.release()), hostContext, audioParams, true);
}

bool 
FBRuntimeTopo::LoadStateFromBytes(
  std::vector<std::uint8_t> const& bytes,
  FBHostContext& hostContext, 
  FBScalarStateContainer& audioParams, 
  bool patchOnly) const
{
  FB_LOG_ENTRY_EXIT();

  if (bytes.size() < sizeof(FileFormatVersion) + Magic.length())
  {
    FB_LOG_ERROR("Input data is too small.");
    return false;
  }

  std::string fileMagic((char*)bytes.data(), (char*)bytes.data() + Magic.length());
  if (fileMagic != Magic)
  {
    FB_LOG_ERROR("Unexpected file magic.");
    return false;
  }

  int formatVersion = 0;
  std::memcpy(&formatVersion, bytes.data() + Magic.length(), sizeof(formatVersion));
  if (formatVersion != FileFormatVersion)
  {
    FB_LOG_ERROR("Unexpected file format version.");
    return false;
  }

  var json;
  juce::MemoryInputStream is(bytes.data() + sizeof(FileFormatVersion) + Magic.length(), (int)bytes.size() - sizeof(FileFormatVersion) - (int)Magic.length(), false);
  juce::GZIPDecompressorInputStream zipIs(is);
  if (!FBParseJson(zipIs.readEntireStreamAsString(), json))
    return false;
  return LoadStateFromVar(json, hostContext, audioParams, patchOnly);
}

juce::var 
FBRuntimeTopo::SaveStateToVar(
  FBHostContext const& hostContext,
  FBScalarStateContainer const& audioParams, 
  bool patchOnly) const
{
  auto result = new DynamicObject;
  result->setProperty("pluginId", String(static_->meta.id));
  result->setProperty("pluginVersionMajor", static_->meta.version.major);
  result->setProperty("pluginVersionMinor", static_->meta.version.minor);
  result->setProperty("pluginVersionPatch", static_->meta.version.patch);
  result->setProperty("patchName", String(hostContext.GUIState()->PatchName()));
  if (!patchOnly)
  {
    result->setProperty("themeName", String(hostContext.GUIState()->ThemeName()));
    result->setProperty("instanceName", String(hostContext.GUIState()->InstanceName()));
  }
  result->setProperty("guiAudioClips", SaveAudioClipsToVar(hostContext.GetGUIAudioClips()));
  result->setProperty("dspAudioClips", SaveAudioClipsToVar(hostContext.PullDSPAudioClipsToGUI()));
  result->setProperty("paramNameOverrides", SaveParamNameOverridesToVar(hostContext.GetAudioParamNameOverrides()));
  if (!patchOnly)
    result->setProperty("guiParams", SaveParamStateToVar(*hostContext.GUIState(), this->gui.params, patchOnly));
  result->setProperty("audioParams", SaveParamStateToVar(audioParams, this->audio.params, patchOnly));
  return var(result);
}

bool 
FBRuntimeTopo::LoadStateFromVar(
  juce::var const& json,
  FBHostContext& hostContext,
  FBScalarStateContainer& audioParams, bool patchOnly) const
{
  FB_LOG_ENTRY_EXIT();

  DynamicObject* obj = json.getDynamicObject();
  if (!obj->hasProperty("pluginId"))
  {
    FB_LOG_ERROR("Missing plugin id.");
    return false;
  }
  var pluginId = obj->getProperty("pluginId");
  if (!pluginId.isString())
  {
    FB_LOG_ERROR("Plugin id is not a string.");
    return false;
  }
  auto allowedIdIter = std::find(
    static_->meta.allowLoadFromIds.begin(),
    static_->meta.allowLoadFromIds.end(),
    pluginId.toString().toStdString());
  if (allowedIdIter == static_->meta.allowLoadFromIds.end())
  {
    FB_LOG_ERROR("Plugin id mismatch.");
    return false;
  }

  if (!obj->hasProperty("pluginVersionMajor"))
  {
    FB_LOG_ERROR("Missing plugin major version.");
    return false;
  }
  var pluginVersionMajor = obj->getProperty("pluginVersionMajor");
  if (!pluginVersionMajor.isInt())
  {
    FB_LOG_ERROR("Plugin major version is not an int.");
    return false;
  }

  if (!obj->hasProperty("pluginVersionMinor"))
  {
    FB_LOG_ERROR("Missing plugin minor version.");
    return false;
  }
  var pluginVersionMinor = obj->getProperty("pluginVersionMinor");
  if (!pluginVersionMinor.isInt())
  {
    FB_LOG_ERROR("Plugin minor version is not an int.");
    return false;
  }

  if (!obj->hasProperty("pluginVersionPatch"))
  {
    FB_LOG_ERROR("Missing plugin patch version.");
    return false;
  }
  var pluginVersionPatch = obj->getProperty("pluginVersionPatch");
  if (!pluginVersionPatch.isInt())
  {
    FB_LOG_ERROR("Plugin patch version is not an int.");
    return false;
  }

  FBPlugVersion loadingVersion = {};
  loadingVersion.major = static_cast<int>(pluginVersionMajor);
  loadingVersion.minor = static_cast<int>(pluginVersionMinor);
  loadingVersion.patch = static_cast<int>(pluginVersionPatch);

  if (static_->meta.version < loadingVersion)
  {
    FB_LOG_ERROR("Stored plugin version is newer than current plugin version.");
    return false;
  }

  if (!obj->hasProperty("patchName"))
  {
    FB_LOG_ERROR("Missing plugin patch name.");
    return false;
  }
  var patchNameVar = obj->getProperty("patchName");
  if (!patchNameVar.isString())
  {
    FB_LOG_ERROR("Plugin patch name is not a string.");
    return false;
  }
  std::string patchName = patchNameVar.toString().toStdString();

  std::string themeName;
  if (!patchOnly)
  {
    if (!obj->hasProperty("themeName"))
    {
      FB_LOG_ERROR("Missing plugin theme name.");
      return false;
    }
    var themeNameVar = obj->getProperty("themeName");
    if (!themeNameVar.isString())
    {
      FB_LOG_ERROR("Plugin theme name is not a string.");
      return false;
    }
    themeName = themeNameVar.toString().toStdString();
  }

  std::string instanceName;
  if (!patchOnly)
  {
    if (!obj->hasProperty("instanceName"))
    {
      FB_LOG_ERROR("Missing plugin instance name.");
      return false;
    }
    var instanceNameVar = obj->getProperty("instanceName");
    if (!instanceNameVar.isString())
    {
      FB_LOG_ERROR("Plugin instance name is not a string.");
      return false;
    }
    instanceName = instanceNameVar.toString().toStdString();
  }

  std::map<std::string, FBAudioClip> guiAudioClips;
  if (!obj->hasProperty("guiAudioClips"))
  {
    FB_LOG_ERROR("Missing plugin gui audio clips.");
    return false;
  }
  var const& guiAudioClipsVar = obj->getProperty("guiAudioClips");
  if (!guiAudioClipsVar.isObject())
  {
    FB_LOG_ERROR("Plugin gui audio clips is not an object.");
    return false;
  }
  if (!LoadAudioClipsFromVar(guiAudioClipsVar, guiAudioClips))
  {
    FB_LOG_ERROR("Failed to load plugin gui audio clips.");
    return false;
  }

  std::map<std::string, FBAudioClip> dspAudioClips;
  if (!obj->hasProperty("dspAudioClips"))
  {
    FB_LOG_ERROR("Missing plugin dsp audio clips.");
    return false;
  }
  var const& dspAudioClipsVar = obj->getProperty("dspAudioClips");
  if (!dspAudioClipsVar.isObject())
  {
    FB_LOG_ERROR("Plugin dsp audio clips is not an object.");
    return false;
  }
  if (!LoadAudioClipsFromVar(dspAudioClipsVar, dspAudioClips))
  {
    FB_LOG_ERROR("Failed to load plugin dsp audio clips.");
    return false;
  }

  std::map<int, std::string> paramNameOverrides;
  if (!obj->hasProperty("paramNameOverrides"))
  {
    FB_LOG_ERROR("Missing plugin param name overrides.");
    return false;
  }
  var const& paramNameOverridesVar = obj->getProperty("paramNameOverrides");
  if (!paramNameOverridesVar.isObject())
  {
    FB_LOG_ERROR("Plugin param name overrides is not an object.");
    return false;
  }
  if (!LoadParamNameOverridesFromVar(paramNameOverridesVar, paramNameOverrides))
  {
    FB_LOG_ERROR("Failed to load plugin param name overrides.");
    return false;
  }

  FBGUIStateContainer loadGuiParams(*this);
  if (!patchOnly)
  {
    if (!obj->hasProperty("guiParams"))
    {
      FB_LOG_ERROR("Missing plugin gui params.");
      return false;
    }
    var const& guiParamsVar = obj->getProperty("guiParams");
    if (!guiParamsVar.isArray())
    {
      FB_LOG_ERROR("Plugin gui params is not an array.");
      return false;
    }
    if (!LoadParamStateFromVar(guiParamsVar, loadingVersion, true, loadGuiParams, this->gui, false))
    {
      FB_LOG_ERROR("Failed to load plugin gui params.");
      return false;
    }
  }

  FBScalarStateContainer loadAudioParams(*this);
  if (!obj->hasProperty("audioParams"))
  {
    FB_LOG_ERROR("Missing plugin audio params.");
    return false;
  }
  var const& audioParamsVar = obj->getProperty("audioParams");
  if (!audioParamsVar.isArray())
  {
    FB_LOG_ERROR("Plugin audio params is not an array.");
    return false;
  }
  if (!LoadParamStateFromVar(audioParamsVar, loadingVersion, false, loadAudioParams, this->audio, patchOnly))
  {
    FB_LOG_ERROR("Failed to load plugin audio params.");
    return false;
  }

  hostContext.SetPatchName(patchName);
  if (!patchOnly)
  {
    hostContext.SetThemeName(themeName);
    hostContext.SetInstanceName(instanceName);
  }

  hostContext.SetGUIAudioClips(guiAudioClips);
  hostContext.PushDSPAudioClipsToDSP(dspAudioClips);
  hostContext.SetAudioParamNameOverrides(paramNameOverrides);

  if (!patchOnly)
    hostContext.GUIState()->CopyFrom(loadGuiParams);

  audioParams.CopyFrom(this, loadAudioParams, patchOnly);
  return true;
}

var
FBRuntimeTopo::SaveParamNameOverridesToVar(std::map<int, std::string> const& paramNameOverrides) const
{
  DynamicObject* result = new DynamicObject;
  for(auto const& kv: paramNameOverrides)
  {
    auto tag = String(std::to_string(audio.params[kv.first].tag));
    result->setProperty(tag, Base64::toBase64(String(kv.second)));
  }
  return var(result);
}

bool
FBRuntimeTopo::LoadParamNameOverridesFromVar(var const& json, std::map<int, std::string>& paramNameOverrides) const
{
  paramNameOverrides.clear();
  auto* obj = json.getDynamicObject();
  if (obj == nullptr)
    return false;

  for (auto const& prop : obj->getProperties())
  {
    char* unused = nullptr;
    auto tagString = prop.name.toString().toStdString();
    int tag = std::strtol(tagString.c_str(), &unused, 10);
    auto iter = audio.paramTagToIndex.find(tag);
    if (iter != audio.paramTagToIndex.end())
    {
      var const& encoded = obj->getProperty(prop.name);
      if (encoded.isString())
      {
        juce::MemoryOutputStream ostream;
        if (Base64::convertFromBase64(ostream, encoded.toString()))
          paramNameOverrides[iter->second] = ostream.toString().toStdString();
      }
    }
  }
  return true;
}

var
FBRuntimeTopo::SaveAudioClipsToVar(std::map<std::string, FBAudioClip> const& audioClips) const
{
  DynamicObject* result = new DynamicObject;
  for (auto const& kv : audioClips)
  {
    DynamicObject* clip = new DynamicObject;
    clip->setProperty("name", String(kv.second.name));
    clip->setProperty("channels", (int)kv.second.channels);
    clip->setProperty("sampleRate", (int)kv.second.sampleRate);
    clip->setProperty("originalSampleRate", (int)kv.second.originalSampleRate);
    clip->setProperty("data", Base64::toBase64(kv.second.data.data(), kv.second.data.size() * sizeof(kv.second.data[0])));
    result->setProperty(String(kv.first), var(clip));
  }
  return var(result);
}

bool
FBRuntimeTopo::LoadAudioClipsFromVar(juce::var const& json, std::map<std::string, FBAudioClip>& audioClips) const
{
  audioClips.clear();
  auto* obj = json.getDynamicObject();
  if (obj == nullptr)
    return false;

  for (auto const& prop : obj->getProperties())
  {
    FBAudioClip clip;
    var const& clipJson = obj->getProperty(prop.name);
    if (!clipJson.hasProperty("name") || !clipJson["name"].isString())
      return false;
    clip.name = clipJson["name"].toString().toStdString();
    if (!clipJson.hasProperty("channels") || !clipJson["channels"].isInt())
      return false;
    clip.channels = (int)clipJson["channels"];
    if (!clipJson.hasProperty("sampleRate") || !clipJson["sampleRate"].isInt())
      return false;
    clip.sampleRate = (int)clipJson["sampleRate"];
    if (clip.sampleRate < 1)
      return false;
    if (!clipJson.hasProperty("originalSampleRate") || !clipJson["originalSampleRate"].isInt())
      return false;
    clip.originalSampleRate = (int)clipJson["originalSampleRate"];
    if (!clipJson.hasProperty("data") || !clipJson["data"].isString())
      return false;
    MemoryOutputStream stream;
    if (!Base64::convertFromBase64(stream, clipJson["data"].toString()))
      return false;
    if (clip.channels < 1)
      return false;
    if (stream.getDataSize() % (sizeof(float) * clip.channels) != 0)
      return false;
    clip.data = std::vector<float>((float*)stream.getData(), (float*)((char*)stream.getData() + stream.getDataSize()));
    audioClips[prop.name.toString().toStdString()] = FBAudioClip(clip);
  }
  return true;
}

template <class TContainer, class TParam>
var
FBRuntimeTopo::SaveParamStateToVar(
  TContainer const& container, std::vector<TParam> const& params, bool patchOnly) const
{
  var state;
  for (int p = 0; p < params.size(); p++)
  {
    if (params[p].static_.IsOutput())
      continue;
    if (params[p].static_.IsFakeParam())
      continue;
    if (!params[p].static_.StoreInPatch() && patchOnly)
      continue;

    auto param = new DynamicObject;
    param->setProperty("tag", params[p].tag);
    param->setProperty("id", String(params[p].id));
    param->setProperty("index", p);
    param->setProperty("paramId", String(params[p].Static().id));
    param->setProperty("moduleId", String(params[p].staticModuleId));
    param->setProperty("paramSlot", params[p].topoIndices.param.slot);
    param->setProperty("moduleSlot", params[p].topoIndices.module.slot);
    param->setProperty("val", String(params[p].NormalizedToText(true, *container.Params()[p])));

    // store the longname without funky chars
    // i dont want to deal with charsets in stored-to-disk
    // it's just meta anyway, maybe useful to aid conversion debugging
    std::string longNameClean = "";
    std::string longName = params[p].longName;
    for (int i = 0; i < longName.size(); i++)
    {
      char c = longName[i];
      if ('0' <= c && c <= '9' || 'a' <= c && c <= 'z' || 'A' <= c && c <= 'Z' || c == ' ' || c == '-' || c == '_')
        longNameClean.push_back(longName[i]);
      else
        longNameClean.push_back('?');
    }
    param->setProperty("name", String(longNameClean));
    state.append(var(param));
  }
  return state;
}

template <class TContainer, class TParamsTopo>
bool
FBRuntimeTopo::LoadParamStateFromVar(
  juce::var const& json, FBPlugVersion const& loadingVersion,
  bool isGuiState, TContainer& container, TParamsTopo& params, bool patchOnly) const
{
  FB_LOG_ENTRY_EXIT();
  for (int p = 0; p < container.Params().size(); p++)
  {
    double defaultNormalized = 0.0f;
    auto defaultText = params.params[p].GetDefaultText();
    if (defaultText.size())
      defaultNormalized = params.params[p].TextToNormalized(false, defaultText).value();

    if (!params.params[p].static_.IsOutput() &&
      !params.params[p].static_.IsFakeParam() &&
      (!patchOnly || params.params[p].static_.StoreInPatch()))
      *container.Params()[p] = static_cast<float>(defaultNormalized);
  }

  std::vector<FBOldParamInfo> oldParamInfos = {};
  auto converter = static_->deserializationConverterFactory(loadingVersion, this);
  for (int sp = 0; sp < json.size(); sp++)
  {
    DynamicObject* param = json[sp].getDynamicObject();

    if (!param->hasProperty("id"))
    {
      FB_LOG_ERROR("Plugin param state is missing id.");
      return false;
    }
    var const& id = param->getProperty("id");
    if (!id.isString())
    {
      FB_LOG_ERROR("Plugin param state id is not a string.");
      return false;
    }

    if (!param->hasProperty("val"))
    {
      FB_LOG_ERROR("Plugin param state is missing value.");
      return false;
    }
    var const& val = param->getProperty("val");
    if (!val.isString())
    {
      FB_LOG_ERROR("Plugin param state value is not a string.");
      return false;
    }

    if (!param->hasProperty("name"))
    {
      FB_LOG_ERROR("Plugin param state is missing name.");
      return false;
    }
    var const& name = param->getProperty("name");
    if (!name.isString())
    {
      FB_LOG_ERROR("Plugin param state name is not a string.");
      return false;
    }

    if (!param->hasProperty("moduleId"))
    {
      FB_LOG_ERROR("Plugin param state is missing module id.");
      return false;
    }
    var const& oldModuleId = param->getProperty("moduleId");
    if (!oldModuleId.isString())
    {
      FB_LOG_ERROR("Plugin param state module id is not a string.");
      return false;
    }

    if (!param->hasProperty("moduleSlot"))
    {
      FB_LOG_ERROR("Plugin param state is missing module slot.");
      return false;
    }
    var const& oldModuleSlot = param->getProperty("moduleSlot");
    if (!oldModuleSlot.isInt())
    {
      FB_LOG_ERROR("Plugin param state module slot is not an int.");
      return false;
    }

    if (!param->hasProperty("paramId"))
    {
      FB_LOG_ERROR("Plugin param state is missing param id.");
      return false;
    }
    var const& oldParamId = param->getProperty("paramId");
    if (!oldParamId.isString())
    {
      FB_LOG_ERROR("Plugin param state param id is not a string.");
      return false;
    }

    if (!param->hasProperty("paramSlot"))
    {
      FB_LOG_ERROR("Plugin param state is missing param slot.");
      return false;
    }
    var const& oldParamSlot = param->getProperty("paramSlot");
    if (!oldParamSlot.isInt())
    {
      FB_LOG_ERROR("Plugin param state param slot is not an int.");
      return false;
    }

    int oldTag = FBMakeStableHash(id.toString().toStdString());
    FBOldParamInfo oldParamInfo = {};
    oldParamInfo.index = sp;
    oldParamInfo.tag = oldTag;
    oldParamInfo.paramSlot = oldParamSlot;
    oldParamInfo.moduleSlot = oldModuleSlot;
    oldParamInfo.id = id.toString().toStdString();
    oldParamInfo.name = name.toString().toStdString();
    oldParamInfo.value = val.toString().toStdString();
    oldParamInfo.paramId = oldParamId.toString().toStdString();
    oldParamInfo.moduleId = oldModuleId.toString().toStdString();
    oldParamInfos.push_back(oldParamInfo);

    std::unordered_map<int, int>::const_iterator iter;
    if ((iter = params.paramTagToIndex.find(oldTag)) == params.paramTagToIndex.end())
    {
      FB_LOG_WARN("Unknown plugin parameter: '" + id.toString().toStdString() + "', trying to map old to new.");
      int newParamSlot = -1;
      int newModuleSlot = -1;
      std::string newParamId = {};
      std::string newModuleId = {};
      if (!converter->OnParamNotFound(
        isGuiState,
        oldModuleId.toString().toStdString(), static_cast<int>(oldModuleSlot),
        oldParamId.toString().toStdString(), static_cast<int>(oldParamSlot),
        newModuleId, newModuleSlot, newParamId, newParamSlot))
      {
        FB_LOG_ERROR("Failed to map old to new plugin parameter.");
        continue;
      }
      std::string newId = FBMakeRuntimeId(newModuleId, newModuleSlot, newParamId, newParamSlot);
      int newTag = FBMakeStableHash(newId);
      if ((iter = params.paramTagToIndex.find(newTag)) == params.paramTagToIndex.end())
      {
        FB_LOG_ERROR("Mapped old to new plugin parameter, but new id does not exist.");
        continue;
      }
      FB_LOG_INFO("Mapped old to new parameter: '" + newId + "'.");
    }

    auto const& topo = params.params[iter->second];
    auto normalized = topo.TextToNormalized(true, val.toString().toStdString());
    if (!normalized)
    {
      int paramSlot = topo.topoIndices.param.slot;
      int moduleSlot = topo.topoIndices.module.slot;
      std::string paramId = topo.Static().id;
      std::string moduleId = static_->modules[modules[topo.runtimeModuleIndex].topoIndices.index].id;

      FB_LOG_INFO(
        "Invalid param value found for " +
        moduleId + ", param " +
        paramId + ": " +
        val.toString().toStdString());

      if (topo.Static().type == FBParamType::List)
      {
        FB_LOG_INFO("Trying to map old to new list-valued parameter value.");
        std::string newParamValue = {};
        if (converter->OnParamListItemNotFound(isGuiState,
          moduleId, moduleSlot, paramId, paramSlot,
          val.toString().toStdString(), newParamValue))
        {
          normalized = topo.TextToNormalized(true, newParamValue);
          FB_LOG_INFO("Mapped old to new list-valued parameter value: " + val.toString().toStdString() + " to " + newParamValue + ".");
        }
        else
        {
          FB_LOG_WARN("Failed to map old to new list-valued parameter value.");
        }
      }

      if (!normalized)
      {
        FB_LOG_WARN("Failed to parse plugin parameter value.");
        normalized = topo.TextToNormalized(false, topo.GetDefaultText());
#ifndef NDEBUG
        if (!normalized)
        {
          auto defaultText = topo.GetDefaultText();
          topo.TextToNormalized(false, defaultText);
          FB_ASSERT(normalized);
        }
#endif
      }
    }

    if (!topo.static_.IsOutput() &&
      !topo.static_.IsFakeParam() &&
      (!patchOnly || topo.static_.StoreInPatch()))
      *container.Params()[iter->second] = static_cast<float>(normalized.value());
  }

  FB_LOG_INFO("Start deserialization post-processing.");
  converter->PostProcess(isGuiState, oldParamInfos, container.Params());
  FB_LOG_INFO("End deserialization post-processing.");

  bool found = false;
  FB_LOG_INFO("Checking parameter indices...");
  for (int i = 0; i < oldParamInfos.size() && i < params.params.size(); i++)
    if (oldParamInfos[i].tag != params.params[i].tag)
    {
      found = true;
      FB_LOG_WARN("PARAMETER INDICES HAVE CHANGED.");
      FB_LOG_WARN("If your host does not support this, you need to re-setup automation lanes.");
      break;
    }
  if (!found)
    FB_LOG_INFO("Parameter indices are stable.");

  return true;
}